// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// HolyBomb (SPN v4.0.3), implementation. HolyBomb.h owns the port's scope,
// the dispatch note and the VFX omissions; the bodies cite the Java lines.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/HolyBomb.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bombs {

namespace {

namespace wutils = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.HolyBomb";
const char* const kHolyDamage =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.HolyBomb$"
	"HolyDamage";

// Java dereferences Dungeon.level directly (HolyBomb.java:61).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java's instance initializer (:41-43) only assigns the sprite image.
HolyBomb::HolyBomb() {
	image_ = sprites::ItemSpriteSheet::HOLY_BOMB;
}

// Java (:46).
int32_t HolyBomb::explosionRange() {
	return 2;
}

// Java (:51).
void HolyBomb::explode(int32_t cell) {
	// Java: super.explode(cell); (:52)
	Bomb::explode(cell);

	levels::Level& level = requireLevel("HolyBomb::explode");

	// Java: if (Dungeon.level.heroFOV[cell]) new Flare(10, 64).show(
	//           Dungeon.hero.sprite.parent,
	//           DungeonTilemap.tileCenterToWorld(cell), 2f); (:54-56)
	// -- pure VFX (Flare, CharSprite, tilemap) and skipped.

	// Java: PathFinder.buildDistanceMap( cell, BArray.not(
	//           Dungeon.level.solid, null ), explosionRange() ); (:60)
	wutils::BoolArray passable = wutils::BArray::not_(level.solid);
	wutils::PathFinder::buildDistanceMap(cell, passable, explosionRange());

	std::vector<actors::Char*> affected;
	const std::vector<int32_t>& distance = wutils::PathFinder::distance;
	for (int i = 0; i < static_cast<int>(distance.size()); i++) {
		if (distance[static_cast<size_t>(i)] >= spd::Integer::MAX_VALUE) {
			continue;
		}
		// Java: Char ch = Actor.findChar(i); if (ch != null) affected.add(ch);
		actors::Char* const ch = actors::Actor::findChar(i);
		if (ch != nullptr) {
			affected.push_back(ch);
		}
	}

	for (actors::Char* const ch : affected) {
		// Java: if (ch.properties().contains(Char.Property.UNDEAD) ||
		//           ch.properties().contains(Char.Property.DEMONIC))
		// (:72)
		// hasProp is the port's equivalent of properties().contains().
		if (!actors::Char::hasProp(ch, actors::Char::Property::UNDEAD) &&
		    !actors::Char::hasProp(ch, actors::Char::Property::DEMONIC)) {
			continue;
		}

		// Java: ch.sprite.emitter().start( ShadowParticle.UP, 0.05f, 10 );
		// (:73) -- sprite VFX, unported.

		// Java: int damage = Math.round(Random.NormalIntRange(
		//           Dungeon.scalingDepth()+4, 12 + 3*Dungeon.scalingDepth())
		//           * 0.5f);
		//       ch.damage(damage, new HolyDamage()); (:76-77)
		const int32_t rolled = wutils::Random::NormalIntRange(
			Dungeon::scalingDepth() + 4, 12 + 3 * Dungeon::scalingDepth());
		const int32_t damage =
			spd::Math::round(static_cast<float>(rolled) * 0.5f);
		ch->damage(damage, actors::Char::DamageSource(kHolyDamage));
	}

	// Java: Sample.INSTANCE.play( Assets.Sounds.READ ); (:81) -- audio only.
}

// Java (:87).
int HolyBomb::value() {
	// Java: quantity * (20 + 30) -- the prices of ingredients.
	return quantity() * (20 + 30);
}

const char* HolyBomb::javaClassName() const {
	return kName;
}

const messages::MessageClass* HolyBomb::staticMessageClass() {
	static const messages::MessageClass kHolyBombClass{
		kName, Bomb::staticMessageClass()};
	return &kHolyBombClass;
}

const messages::MessageClass* HolyBomb::messageClass() const {
	return staticMessageClass();
}

bool HolyBomb::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Bomb::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredHolyBomb = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.HolyBomb",
	HolyBomb);

}  // namespace

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
