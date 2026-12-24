// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// ShrapnelBomb (SPN v4.0.3), implementation. ShrapnelBomb.h owns the port's
// scope and the dispatch note; the bodies cite the Java lines.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/ShrapnelBomb.h"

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
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ShadowCaster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/Point.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ShrapnelBomb";

// Java dereferences Dungeon.level directly (ShrapnelBomb.java:61).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java: `ch == Dungeon.hero` (ShrapnelBomb.java:82).
bool isDungeonHero(actors::Char& ch) {
	actors::hero::Hero* const hero = ch.asHero();
	return hero != nullptr && Dungeon::hero.get() == hero;
}

}  // namespace

// Java's instance initializer (:38-40) only assigns the sprite image.
ShrapnelBomb::ShrapnelBomb() {
	image_ = sprites::ItemSpriteSheet::SHRAPNEL_BOMB;
}

// Java (:43).
bool ShrapnelBomb::explodesDestructively() {
	return false;
}

// Java (:48).
int32_t ShrapnelBomb::explosionRange() {
	return 8;
}

// Java (:53).
void ShrapnelBomb::explode(int32_t cell) {
	// Java: super.explode(cell); (:54) -- non-destructive, so it only snuffs
	// the fuse in the shared body.
	Bomb::explode(cell);

	levels::Level& level = requireLevel("ShrapnelBomb::explode");

	// Java: boolean[] FOV = new boolean[Dungeon.level.length()];
	//       Point c = Dungeon.level.cellToPoint(cell);
	//       ShadowCaster.castShadow(c.x, c.y, Dungeon.level.width(), FOV,
	//           Dungeon.level.losBlocking, explosionRange()); (:56-58)
	wutils::BoolArray fov(static_cast<size_t>(level.length()), 0);
	const wutils::Point c = level.cellToPoint(cell);
	mechanics::ShadowCaster::castShadow(c.x, c.y, level.width(), fov,
	                                   level.losBlocking, explosionRange());

	std::vector<actors::Char*> affected;
	for (int i = 0; i < static_cast<int>(fov.size()); i++) {
		if (fov[static_cast<size_t>(i)] == 0) {
			continue;
		}
		// Java: if (Dungeon.level.heroFOV[i] && !Dungeon.level.solid[i])
		//           CellEmitter.center(i).burst(BlastParticle.FACTORY, 5);
		// (:64-66) -- pure VFX, skipped.

		// Java: Char ch = Actor.findChar(i);
		//       if (ch != null) affected.add(ch); (:67-70)
		actors::Char* const ch = actors::Actor::findChar(i);
		if (ch != nullptr) {
			affected.push_back(ch);
		}
	}

	for (actors::Char* const ch : affected) {
		// Java: int damage = Random.NormalIntRange( 4 + Dungeon.scalingDepth(),
		//           12 + 3*Dungeon.scalingDepth() );
		//       damage -= ch.drRoll();
		//       ch.damage(damage, this); (:76-78)
		int32_t damage = wutils::Random::NormalIntRange(
			4 + Dungeon::scalingDepth(), 12 + 3 * Dungeon::scalingDepth());
		damage -= ch->drRoll();
		ch->damage(damage, actors::Char::DamageSource(javaClassName()));

		// Java: if (ch == Dungeon.hero && !ch.isAlive()) Dungeon.fail(this);
		// (:79-81)
		if (isDungeonHero(*ch) && !ch->isAlive()) {
			Dungeon::fail(spd::findClass(javaClassName()));
		}
	}
}

// Java (:86).
int ShrapnelBomb::value() {
	// Java: quantity * (20 + 50) -- the prices of ingredients.
	return quantity() * (20 + 50);
}

const char* ShrapnelBomb::javaClassName() const {
	return kName;
}

const messages::MessageClass* ShrapnelBomb::staticMessageClass() {
	static const messages::MessageClass kShrapnelBombClass{
		kName, Bomb::staticMessageClass()};
	return &kShrapnelBombClass;
}

const messages::MessageClass* ShrapnelBomb::messageClass() const {
	return staticMessageClass();
}

bool ShrapnelBomb::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Bomb::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredShrapnelBomb = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ShrapnelBomb",
	ShrapnelBomb);

}  // namespace

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
