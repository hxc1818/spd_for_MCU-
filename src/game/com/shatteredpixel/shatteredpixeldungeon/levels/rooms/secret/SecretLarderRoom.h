// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretLarderRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   secret/SecretLarderRoom.java (81 lines)
//
// WHAT THIS IS: a hidden pantry. A water pool with a grass centre and a
// Blandfruit bush, filled with pasties and chargrilled meat scaled by depth.
//
// PORTED
//   * minHeight()/minWidth() (6).
//   * paint() completely: the WALL ring, the EMPTY_SP floor, the 3x3 WATER
//     pool with its GRASS centre, the Blandfruit bush plant, the food loop and
//     the HIDDEN entrance.
//
// REPRESENTATION DECISIONS
//   * Level::plant() is not in the C++ Level API at this commit; its
//     non-visual body is reproduced in the .cpp exactly like
//     SecretGardenRoom (the WandOfRegrowth::plantSeed convention).
//   * (int)(Hunger.STARVING - Hunger.HUNGRY) is spd::Math::toInt, Java's
//     saturating float->int cast.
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

class SecretLarderRoom : public SecretRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
		"SecretLarderRoom";

	SecretLarderRoom() = default;
	~SecretLarderRoom() override = default;

	// Java: @Override public int minHeight() (:37-40) / minWidth() (:42-45)
	int minHeight() const override;
	int minWidth() const override;

	// Java: @Override public void paint(Level level) (:47-78)
	void paint(Level& level) override;

	// -fno-rtti type test: true for SecretLarderRoom and its bases.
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
