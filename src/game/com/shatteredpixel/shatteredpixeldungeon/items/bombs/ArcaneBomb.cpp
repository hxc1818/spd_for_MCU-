// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// ArcaneBomb (SPN v4.0.3), implementation. ArcaneBomb.h owns the port's
// scope, the shadow note and the VFX omissions; bodies cite the Java lines.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/ArcaneBomb.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ArcaneBomb";
const char* const kFuseName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ArcaneBomb$"
	"ArcaneBombFuse";

// Java dereferences Dungeon.level directly (ArcaneBomb.java:64).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java: `ch == Dungeon.hero` (ArcaneBomb.java:82).
bool isDungeonHero(actors::Char& ch) {
	actors::hero::Hero* const hero = ch.asHero();
	return hero != nullptr && Dungeon::hero.get() == hero;
}

}  // namespace

// Java's instance initializer (:42-44) only assigns the sprite image.
ArcaneBomb::ArcaneBomb() = default;

// Java (:47).
bool ArcaneBomb::explodesDestructively() {
	return false;
}

// Java (:52).
int32_t ArcaneBomb::explosionRange() {
	return 2;
}

// Java (:57).
spd::Ref<Bomb::Fuse> ArcaneBomb::createFuse() {
	return spd::makeRef<ArcaneBombFuse>();
}

// Java (:62).
void ArcaneBomb::explode(int32_t cell) {
	// Java: super.explode(cell); (:63) -- non-destructive, so the shared body
	// only snuffs the fuse.
	Bomb::explode(cell);

	levels::Level& level = requireLevel("ArcaneBomb::explode");

	// Java: PathFinder.buildDistanceMap( cell, BArray.not(
	//           Dungeon.level.solid, null ), explosionRange() ); (:67)
	wutils::BoolArray passable = wutils::BArray::not_(level.solid);
	wutils::PathFinder::buildDistanceMap(cell, passable, explosionRange());

	std::vector<actors::Char*> affected;
	const std::vector<int32_t>& distance = wutils::PathFinder::distance;
	for (int i = 0; i < static_cast<int>(distance.size()); i++) {
		if (distance[static_cast<size_t>(i)] >= spd::Integer::MAX_VALUE) {
			continue;
		}
		// Java: CellEmitter.get(i).burst(ElmoParticle.FACTORY, 10); -- VFX.
		// Java: Char ch = Actor.findChar(i);
		//       if (ch != null) affected.add(ch); (:69-75)
		actors::Char* const ch = actors::Actor::findChar(i);
		if (ch != nullptr) {
			affected.push_back(ch);
		}
	}

	for (actors::Char* const ch : affected) {
		// Java: int damage = Math.round(Random.NormalIntRange(
		//           4 + Dungeon.scalingDepth(),
		//           12 + 3*Dungeon.scalingDepth() ));
		//       ch.damage(damage, this); (:80-81)
		// NormalIntRange already returns an int, so Java's Math.round is the
		// identity; the hit is NOT reduced by drRoll (armor is pierced).
		const int32_t damage = wutils::Random::NormalIntRange(
			4 + Dungeon::scalingDepth(), 12 + 3 * Dungeon::scalingDepth());
		ch->damage(damage, actors::Char::DamageSource(javaClassName()));

		// Java: if (ch == Dungeon.hero && !ch.isAlive()) {
		//           Badges.validateDeathFromFriendlyMagic();
		//           Dungeon.fail(this); } (:82-85)
		if (isDungeonHero(*ch) && !ch->isAlive()) {
			unportedMethod("ArcaneBomb::explode(hero death)",
			               "Badges and Dungeon::fail");
		}
	}
}

// Java (:90).
int ArcaneBomb::value() {
	// Java: quantity * (20 + 30) -- the prices of ingredients.
	return quantity() * (20 + 30);
}

const char* ArcaneBomb::javaClassName() const {
	return kName;
}

const messages::MessageClass* ArcaneBomb::staticMessageClass() {
	static const messages::MessageClass kArcaneBombClass{
		kName, Bomb::staticMessageClass()};
	return &kArcaneBombClass;
}

const messages::MessageClass* ArcaneBomb::messageClass() const {
	return staticMessageClass();
}

bool ArcaneBomb::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Bomb::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// ArcaneBomb::ArcaneBombFuse (Java :96-141)
// ---------------------------------------------------------------------------

// Java's ignite() (:102) and snuff() (:134) only pour and stop particle
// emitters (GooSprite.GooParticle); the effects layer is unported, so the fuse
// keeps the base ignite/snuff behavior and only its save identity differs.

const char* ArcaneBomb::ArcaneBombFuse::javaClassName() const {
	return kFuseName;
}

namespace {

const bool kRegisteredArcaneBomb = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ArcaneBomb",
	ArcaneBomb);
const bool kRegisteredArcaneBombFuse = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ArcaneBomb$"
	"ArcaneBombFuse",
	ArcaneBomb::ArcaneBombFuse);

}  // namespace

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
