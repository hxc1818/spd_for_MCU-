// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// StatueLineExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/StatueLineExitRoom.java (67 lines) on StatueLineRoom.
//
// WHAT THIS IS: the exit flavour of the statue-line room. After the base paint
// it keeps drawing a random inner cell until it holds no mob, drops the EXIT
// there and records the REGULAR_EXIT transition. canPlaceCharacter() also
// excludes the exit cell. decoTerrain() stays the base STATUE; the
// RegionDecoLineExitRoom subclass changes it to REGION_DECO.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StatueLineRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class StatueLineExitRoom : public StatueLineRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"StatueLineExitRoom";

	// Java: @Override public int minWidth()/minHeight() (:34-41)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public boolean isExit() (:43-46)
	bool isExit() const override;

	// Java: @Override public void paint(Level level) (:48-59)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:61-64)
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
