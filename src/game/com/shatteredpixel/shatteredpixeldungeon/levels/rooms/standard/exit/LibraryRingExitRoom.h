// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// LibraryRingExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/LibraryRingExitRoom.java (91 lines) on LibraryRingRoom.
//
// WHAT THIS IS: the exit flavour of the library ring. After the base paint it
// floods the centre with special floor, puts the EXIT at the centre and
// records the REGULAR_EXIT transition, then extends the special floor from the
// centre along a random axis until it meets real floor. canPlaceCharacter()
// also excludes the exit cell.
//
// CARPET DEPENDENCY: Java also registers a Carpet CustomTilemap over the inner
// square. tiles/custom/Carpet is not ported, and it is purely visual (it
// consumes no RNG), so that block is omitted with a comment at the site.
//
// CONSTRUCTOR: passes the deferred size-category tag so the
// {2,1,0}-style sizeCatProbs() override below is the table used for
// Java's single draw (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/LibraryRingRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class LibraryRingExitRoom : public LibraryRingRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"LibraryRingExitRoom";

	// See the header's CONSTRUCTOR DEVIATION note.
	LibraryRingExitRoom();

	// Java: @Override public int minWidth()/minHeight() (:36-43)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:46-48)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean isExit() (:51-53)
	bool isExit() const override;

	// Java: @Override public void paint(Level level) (:56-84)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:87-89)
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
