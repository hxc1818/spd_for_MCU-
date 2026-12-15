// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// WarpingTrap (SPN v4.0.3), implementation. WarpingTrap.h owns the scope and
// the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/WarpingTrap.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/BArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.WarpingTrap";

// Java dereferences Dungeon.level directly (distance, visited, mapped):
// a null level is its NullPointerException.
Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java's instance initializer (:30-33). Runs after TeleportationTrap's, so it
// overwrites the DOTS shape with STARS (the colour stays TEAL).
WarpingTrap::WarpingTrap() {
	color = TEAL;
	shape = STARS;
}

// Java: @Override public void activate() (:35-47)
void WarpingTrap::activate() {
	Level& level = requireLevel("WarpingTrap::activate");

	// Java: if (Dungeon.level.distance(Dungeon.hero.pos, pos) <= 1) (:37)
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WarpingTrap::activate: Dungeon.hero is null "
			"(WarpingTrap.java:37)");
	}
	if (level.distance(Dungeon::hero->pos, pos) <= 1) {
		// Java: BArray.setFalse(Dungeon.level.visited);
		//       BArray.setFalse(Dungeon.level.mapped); (:38-39)
		spd::game::com::watabou::utils::BArray::setFalse(level.visited);
		spd::game::com::watabou::utils::BArray::setFalse(level.mapped);
	}

	// Java: super.activate(); (:41)
	TeleportationTrap::activate();

	// Java: GameScene.updateFog(); (:44) -- rendering only, skipped.

	// Java: Dungeon.observe(); (:45) -- ported as a loud stub (with the test
	// hook documented in Dungeon.h); call it like Java does.
	Dungeon::observe();
}

const char* WarpingTrap::javaClassName() const {
	return kName;
}

bool WarpingTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TeleportationTrap::isInstanceOf(javaClassName);
}

const messages::MessageClass* WarpingTrap::messageClass() const {
	static const messages::MessageClass kChain{
		kName, TeleportationTrap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.WarpingTrap",
	WarpingTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
