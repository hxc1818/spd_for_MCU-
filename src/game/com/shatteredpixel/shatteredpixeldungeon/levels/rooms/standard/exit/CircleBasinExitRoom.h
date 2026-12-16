// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// CircleBasinExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/CircleBasinExitRoom.java (58 lines) on CircleBasinRoom.
//
// WHAT THIS IS: the exit flavour of the circular water basin. After the base
// paint it drops the EXIT on the centre plinth and records the REGULAR_EXIT
// transition. canPlaceCharacter() also excludes the exit cell.
//
// CONSTRUCTOR: passes the deferred size-category tag so the
// {2,1,0}-style sizeCatProbs() override below is the table used for
// Java's single draw (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CircleBasinRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class CircleBasinExitRoom : public CircleBasinRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"CircleBasinExitRoom";

	// See the header's CONSTRUCTOR DEVIATION note.
	CircleBasinExitRoom();

	// Java: @Override public float[] sizeCatProbs() (:33-36)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean isExit() (:38-41)
	bool isExit() const override;

	// Java: @Override public void paint(Level level) (:43-51)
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
