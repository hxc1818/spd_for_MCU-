// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretHoardRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   secret/SecretHoardRoom.java (83 lines)
//
// WHAT THIS IS: a hidden treasure room. Half of its inner cells are filled
// with depth-scaled gold (roughly eight stacks' worth in total) and half of
// the remaining floor cells may carry a trap chosen by depth.
//
// PORTED
//   * paint() completely: the WALL ring, the EMPTY floor, the trap choice
//     (Random.Int(2), then depth >= 10), the gold loop, the trap loop and the
//     HIDDEN entrance.
//   * canPlaceTrap() (false).
//
// REPRESENTATION DECISIONS
//   * Java's Class<? extends Trap> becomes the dotted class name; the trap is
//     built through the registry (spd::newInstance) exactly like Java's
//     Reflection.
//   * Level::setTrap() is not in the C++ Level API at this commit. Its
//     non-visual body (Level.java:1100-1109) is reproduced from the ported
//     pieces, the same convention PrisonBossLevel.cpp uses.
//   * Math.round(gold.quantity() * goldRatio) is spd::Math::round(float),
//     Java's floor(x + 0.5).
//
// UNPORTED DEPENDENCIES: none of the classes named by paint() is missing.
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

class SecretHoardRoom : public SecretRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
		"SecretHoardRoom";

	SecretHoardRoom() = default;
	~SecretHoardRoom() override = default;

	// Java: @Override public void paint(Level level) (:40-77)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceTrap(Point p) (:79-82)
	bool canPlaceTrap(
		const spd::game::com::watabou::utils::Point& p) const override;

	// -fno-rtti type test: true for SecretHoardRoom and its bases.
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
