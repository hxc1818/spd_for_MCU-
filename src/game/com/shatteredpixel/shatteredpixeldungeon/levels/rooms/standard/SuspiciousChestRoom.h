// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.
// SuspiciousChestRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/SuspiciousChestRoom.java (72 lines)
//
// WHAT THIS IS: an otherwise empty room with a pedestal in the middle holding
// a prize item (or random gold). With a 1/3 mimic chance (scaled by the
// MimicTooth trinket) the chest is a Mimic instead of a Heap.
//
// UNPORTED DEPENDENCIES:
//   * MimicTooth (items/trinkets) is not ported. Headless policy, same rule as
//     Mimic.h: with no hero, trinketLevel() is Java's -1 and
//     mimicChanceMultiplier(-1) is exactly 1f; with a hero installed the
//     multiplier would depend on the unported trinket, so paint() refuses
//     loudly instead of guessing.
//   * Level::drop is a loud stub, so the non-mimic branch aborts after its
//     RNG draws, exactly where Java would place the Heap.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class SuspiciousChestRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"SuspiciousChestRoom";

	SuspiciousChestRoom();

	// Java: @Override public int minWidth()/minHeight() (:37-44)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public void paint(Level level) (:47-71)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
