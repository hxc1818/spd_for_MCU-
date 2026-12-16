// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// HallwayExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/HallwayExitRoom.java (58 lines) on HallwayRoom.
//
// WHAT THIS IS: the exit flavour of the hallway room. HallwayRoom::paint
// already stamps the EXIT marker into the central connection space; this class
// then finds that cell by scanning every point of the room and records the
// REGULAR_EXIT transition for it (exit keeps Java's -1 default if no EXIT tile
// is found). canPlaceCharacter() also excludes the exit cell.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/HallwayRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class HallwayExitRoom : public HallwayRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"HallwayExitRoom";

	// Java: @Override public boolean isExit() (:33-36)
	bool isExit() const override;

	// Java: @Override public void paint(Level level) (:38-51)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:53-56)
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
