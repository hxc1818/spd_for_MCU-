// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// RitualExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/RitualExitRoom.java (53 lines) on RitualRoom.
//
// WHAT THIS IS: the exit flavour of the ritual room. RitualRoom asks
// placeloot() for the prize on the centre pedestal; this class overrides it to
// put the EXIT there and record the REGULAR_EXIT transition instead.
// canPlaceCharacter() also excludes the exit cell.
//
// CONSTRUCTOR: passes the deferred size-category tag so the
// {2,1,0}-style sizeCatProbs() override below is the table used for
// Java's single draw (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RitualRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class RitualExitRoom : public RitualRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"RitualExitRoom";

	// See the header's CONSTRUCTOR DEVIATION note.
	RitualExitRoom();

	// Java: @Override public float[] sizeCatProbs() (:33-36)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean isExit() (:38-41)
	bool isExit() const override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:49-52)
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: @Override protected void placeloot(Level level, Point p) (:43-47)
	void placeloot(Level& level,
	               const spd::game::com::watabou::utils::Point& p) override;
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
