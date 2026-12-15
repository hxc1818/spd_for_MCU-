// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// OozeTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   OozeTrap.java (56 lines)
//
// PORTED:
//   * the instance initializer (:35-38): color = GREEN, shape = DOTS;
//   * activate()'s NEIGHBOURS9 walk (:43-54): the solid gate, the Char
//     lookup, the flying gate, Ooze.set(Ooze.DURATION) and the Mob-only
//     HazardAssistTracker prolong. Ooze and the tracker are ported buffs;
//   * name()/desc() through Trap's Messages lookup.
//
// SKIPPED (pure VFX, no headless state):
//   * Splash.at(pos + i, 0x000000, 5) (:45). The effects package is
//     unported; rendering only, skipped with a comment exactly like
//     CausticSlime's enemy.sprite.burst.
//
// `ch instanceof Mob` uses Char::asHero() == nullptr for the reason
// GrippingTrap.h documents: Hero and Mob are the only direct Char subclasses
// in the Java tree and Hero has none.
//
// Java indexes boolean[] solid[pos + i]; an out-of-range cell is
// ArrayIndexOutOfBoundsException there, and the port reproduces it explicitly
// (a std::vector index would be undefined behaviour instead).
//
// The class registers itself by hand in OozeTrap.cpp, so the generated save
// registry drops its stub.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

class OozeTrap : public Trap {
public:
	// Java's instance initializer (:35-38).
	OozeTrap();

	// Java: @Override public void activate() (:40-55).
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
