// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretGardenRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   secret/SecretGardenRoom.java (84 lines)
//
// WHAT THIS IS: a hidden overgrown garden. A Patch turns the grass floor into
// high grass, four seeds (Starflower, Seedpod, Dewcatcher, then one random of
// the two wand seeds) are planted, and a Foliage blob lights the room.
//
// PORTED
//   * paint() completely: the WALL ring, the GRASS floor, the Patch-based
//     HIGH_GRASS overlay, the HIDDEN entrance, the four plants and the
//     Foliage blob seeding.
//   * plantPos() and xyToPatchCoords().
//
// REPRESENTATION DECISIONS
//   * Level::plant() is not in the C++ Level API at this commit. Its
//     non-visual body is reproduced in the .cpp from the ported pieces, the
//     same convention WandOfRegrowth::plantSeed() uses (wither an existing
//     plant, grass rewrite, NO_HERBALISM early return, Seed::couch into
//     level.plants, the in-range Lotus trigger). GameScene.plantSeed() is
//     rendering only and omitted.
//   * level.blobs is keyed by the registry entry (spd::Class*), so the
//     Foliage class is resolved with spd::findClass exactly like Level.cpp
//     does for Web.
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

class SecretGardenRoom : public SecretRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
		"SecretGardenRoom";

	SecretGardenRoom() = default;
	~SecretGardenRoom() override = default;

	// Java: public void paint(Level level) (:35-71)
	void paint(Level& level) override;

	// -fno-rtti type test: true for SecretGardenRoom and its bases.
	bool isInstanceOf(const char* javaClassName) const override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: protected int xyToPatchCoords(int x, int y) (:81-83)
	int xyToPatchCoords(int x, int y);

private:
	// Java: private int plantPos(Level level) (:73-79)
	int plantPos(Level& level);
};

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
