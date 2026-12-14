// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.ExitRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/ExitRoom.java (124 lines)
//
// WHAT THIS IS: the level's exit room. It is the pilot "special-purpose" room
// (docs/PORTING.md's one special room) and the only concrete Room in this
// batch. paint() walls the perimeter, empties the interior, sets every
// connected door to REGULAR, drops the EXIT tile at a random inner cell and
// records the REGULAR_EXIT transition; canPlaceCharacter() additionally
// excludes the exit cell.
//
// NOT PORTED: createExit()'s table of 20 concrete exit room variants. Every
// one is still an unported registry stub, so createExit() makes Java's weighted
// draw and returns the base ExitRoom (like EntranceRoom::createEntrance()). The
// variant classes are the next generation step (docs/PORTING.md: pilot, then
// generate).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class ExitRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"ExitRoom";

	ExitRoom() = default;
	~ExitRoom() override = default;

	// Java: @Override public int minWidth()/minHeight() (:39-47)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public boolean isExit() (:49-52)
	bool isExit() const override;

	// Java: public void paint(Level level) (:54-66)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:68-71)
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;

	// Java: public static StandardRoom createExit() (:121-123). Selects from
	// Java's full 20-entry table with the depth chance rows; every exit
	// variant is unported, so a selection falls back to the base ExitRoom.
	static StandardRoom* createExit();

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
