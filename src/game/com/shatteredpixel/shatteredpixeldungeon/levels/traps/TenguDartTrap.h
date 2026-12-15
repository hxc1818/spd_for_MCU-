// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// TenguDartTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/traps/
//   TenguDartTrap.java (49 lines)
//
// TenguDartTrap extends PoisonDartTrap, exactly like Java.
//
// PORTED:
//   * the instance initializer (:31-34): canBeHidden = true and
//     canBeSearched = false (it overwrites the canBeHidden = false its
//     PoisonDartTrap super constructor set);
//   * poisonAmount() (:36-43): 16 under Challenges.STRONGER_BOSSES, else 9;
//   * canTarget(Char) (:45-48): every char EXCEPT a Tengu.
//
// TENGU WITHOUT ITS HEADER: `ch instanceof Tengu` is answered from the dotted
// Java class name (the -fno-rtti convention), so this file never includes
// Tengu.h. Tengu is not ported yet; when it is, its javaClassName() is exactly
// the name compared here and the check starts matching real instances.
//
// The class registers itself by hand in TenguDartTrap.cpp, so the generated
// save registry drops its stub.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/PoisonDartTrap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

class TenguDartTrap : public PoisonDartTrap {
public:
	// Java's instance initializer (:31-34).
	TenguDartTrap();

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java: @Override protected int poisonAmount() (:36-43)
	int poisonAmount() override;

	// Java: @Override protected boolean canTarget( Char ch ) (:45-48)
	bool canTarget(actors::Char& ch) override;
};

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
