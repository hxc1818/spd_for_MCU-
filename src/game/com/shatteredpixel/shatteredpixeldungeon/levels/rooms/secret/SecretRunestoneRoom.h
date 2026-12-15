// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.
// SecretRunestoneRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   secret/SecretRunestoneRoom.java (100 lines)
//
// WHAT THIS IS: a hidden study split in half by a bookshelf wall on the axis
// opposite the entrance; the half away from the door is the EMPTY_SP floor.
// It holds a liquid-flame potion, two random stones and a stone of
// enchantment.
//
// PORTED
//   * paint() completely: the WALL ring, the EMPTY floor, the bookshelf
//     divider, the EMPTY_SP half, the potion queued on the level, the three
//     retry-until-free stone drops and the HIDDEN entrance.
//   * canPlaceWater()/canPlaceGrass() (false) and canPlaceCharacter() (no
//     characters on the EMPTY_SP half).
//
// REPRESENTATION DECISIONS
//   * Java indexes level.map unchecked; mapAt() keeps Java's
//     ArrayIndexOutOfBoundsException instead of undefined behaviour.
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

class SecretRunestoneRoom : public SecretRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
		"SecretRunestoneRoom";

	SecretRunestoneRoom() = default;
	~SecretRunestoneRoom() override = default;

	// Java: @Override public void paint(Level level) (:34-84)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceWater(Point p) (:86-89) /
	// canPlaceGrass(Point p) (:91-94)
	bool canPlaceWater(
		const spd::game::com::watabou::utils::Point& p) const override;
	bool canPlaceGrass(
		const spd::game::com::watabou::utils::Point& p) const override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:96-99)
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;

	// -fno-rtti type test: true for SecretRunestoneRoom and its bases.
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
