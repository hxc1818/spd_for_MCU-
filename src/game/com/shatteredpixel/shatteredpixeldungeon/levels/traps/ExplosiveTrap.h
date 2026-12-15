// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// ExplosiveTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   ExplosiveTrap.java (54 lines)
//
// PORTED:
//   * the instance initializer (:34-37): color = ORANGE, shape = DIAMOND;
//   * activate()'s NEIGHBOURS9 scan (:42-46): every Mob on a neighbouring cell
//     (or the trap cell) gets Trap.HazardAssistTracker;
//   * `new Bomb().explode(pos)` (:48) through the live Bomb::explode (the
//     destructive blast, char damage and Dungeon.observe() tail all live in
//     Bomb.cpp now; the local copy of that body is gone);
//   * the class identity and Messages chain;
//   * SPD_REGISTER_CLASS for the registry.
//
// GUARDED (unported dependencies; the .cpp names the Java lines):
//   * `reclaimed && !Dungeon.hero.isAlive()` -> Badges.validateDeathFrom
//     FriendlyMagic() (:49-51);
//   * the explosion's hero-death tail -> Badges/GLog/Dungeon.fail (inside
//     Bomb::explode).
//
// The class registers itself by hand in ExplosiveTrap.cpp, so the generated
// save registry drops its stub.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

class ExplosiveTrap : public Trap {
public:
	// Java's instance initializer (:34-37).
	ExplosiveTrap();

	// Java: @Override public void activate() (:39-52).
	void activate() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
