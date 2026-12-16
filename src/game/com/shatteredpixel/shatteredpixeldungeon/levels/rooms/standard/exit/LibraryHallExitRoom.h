// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// LibraryHallExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/LibraryHallExitRoom.java (61 lines) on LibraryHallRoom.
//
// WHAT THIS IS: the exit flavour of the library hall. It keeps drawing a
// random inner point until it lands on the REGION_DECO pedestal the base paint
// placed, turns that cell into the EXIT and records the REGULAR_EXIT
// transition. canPlaceCharacter() also excludes the exit cell.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/LibraryHallRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class LibraryHallExitRoom : public LibraryHallRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"LibraryHallExitRoom";

	// Java: @Override public boolean isExit() (:33-36)
	bool isExit() const override;

	// Java: @Override public void paint(Level level) (:38-54)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:56-59)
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
