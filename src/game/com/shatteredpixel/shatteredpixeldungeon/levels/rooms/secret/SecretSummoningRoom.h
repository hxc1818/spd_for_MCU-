// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.
// SecretSummoningRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   secret/SecretSummoningRoom.java (74 lines)
//
// WHAT THIS IS: a hidden room whose whole floor is SECRET_TRAP cells with a
// skeleton heap in the middle. A trap-mechanism chance decides which cells
// are revealed summoning traps.
//
// PORTED
//   * maxWidth()/maxHeight() (8).
//   * paint(): the WALL ring, the SECRET_TRAP floor, the skeleton heap and the
//     HIDDEN entrance.
//
// REPRESENTATION DECISIONS / UNPORTED DEPENDENCIES (TODOs at their Java call
// sites)
//   * TrapMechanism.revealHiddenTrapChance() is not ported: the reveal
//     decision cannot be made. No RNG is consumed by it, so the loop over the
//     room's points keeps Java's shape.
//   * Level::setTrap() is not in the C++ Level API at this commit, so the
//     SummoningTrap instances cannot be placed either.
//
// Level::drop is a loud stub in this build (ShopRoom convention), so paint()
// aborts at the skeleton drop at runtime.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace secret {

class SecretSummoningRoom : public SecretRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
		"SecretSummoningRoom";

	SecretSummoningRoom() = default;
	~SecretSummoningRoom() override = default;

	// Java: @Override public int maxWidth() (:37-40) / maxHeight() (:42-45)
	int maxWidth() const override;
	int maxHeight() const override;

	// Java: @Override public void paint(Level level) (:47-72)
	void paint(Level& level) override;

	// -fno-rtti type test: true for SecretSummoningRoom and its bases.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
