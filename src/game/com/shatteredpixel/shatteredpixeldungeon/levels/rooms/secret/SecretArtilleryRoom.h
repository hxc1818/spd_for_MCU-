// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.
// SecretArtilleryRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   secret/SecretArtilleryRoom.java (55 lines)
//
// WHAT THIS IS: a hidden room with a statue in the middle and three missile
// prizes around it, the first being a double bomb.
//
// PORTED
//   * paint() completely: the WALL ring, the EMPTY_SP floor, the STATUE_SP
//     centre, the three retry-until-free item cells and the HIDDEN entrance.
//     The item construction is the real Java call (Bomb::DoubleBomb,
//     Generator::randomMissile(true)); Level::drop is still a loud stub in
//     this build (the ShopRoom convention), so the first actual drop aborts.
//
// REPRESENTATION DECISIONS
//   * Java indexes level.map unchecked; the port's file-local mapAt() keeps
//     Java's ArrayIndexOutOfBoundsException instead of undefined behaviour.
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

class SecretArtilleryRoom : public SecretRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
		"SecretArtilleryRoom";

	SecretArtilleryRoom() = default;
	~SecretArtilleryRoom() override = default;

	// Java: @Override public void paint(Level level) (:33-54)
	void paint(Level& level) override;

	// -fno-rtti type test: true for SecretArtilleryRoom, SecretRoom,
	// SpecialRoom and Room.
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
