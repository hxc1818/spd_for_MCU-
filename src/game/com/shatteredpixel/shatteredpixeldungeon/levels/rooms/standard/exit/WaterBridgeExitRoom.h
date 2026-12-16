// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// WaterBridgeExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/WaterBridgeExitRoom.java (72 lines) on WaterBridgeRoom.
//
// WHAT THIS IS: the exit flavour of the water bridge room. After the base
// paint it picks a random inner cell that is NOT inside the bridge's water
// strip and holds no mob, clears that cell's 8 neighbours to EMPTY, drops the
// EXIT and records the REGULAR_EXIT transition. canPlaceCharacter() also
// excludes the exit cell.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/WaterBridgeRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class WaterBridgeExitRoom : public WaterBridgeRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"WaterBridgeExitRoom";

	// Java: @Override public int minWidth()/minHeight() (:35-42)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public boolean isExit() (:45-47)
	bool isExit() const override;

	// Java: @Override public void paint(Level level) (:50-65)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:68-70)
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace exit
}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
