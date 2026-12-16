// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.
// RingExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/exit/RingExitRoom.java (58 lines) on RingRoom.
//
// WHAT THIS IS: the exit flavour of the walled ring room. The ring's centre
// detail becomes the EXIT (with a REGULAR_EXIT transition) and the centre
// decoration tiles become EMPTY_SP. canPlaceCharacter() also excludes the exit
// cell.
//
// CONSTRUCTOR: passes the deferred size-category tag so the
// {2,1,0}-style sizeCatProbs() override below is the table used for
// Java's single draw (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RingRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

class RingExitRoom : public RingRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"RingExitRoom";

	// See the header's CONSTRUCTOR DEVIATION note.
	RingExitRoom();

	// Java: @Override public float[] sizeCatProbs() (:33-36)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean isExit() (:38-41)
	bool isExit() const override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:53-56)
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: @Override protected int centerDecoTiles() (:43-45)
	int centerDecoTiles() override;

	// Java: @Override protected void placeCenterDetail(Level level, int pos)
	// (:47-51)
	void placeCenterDetail(Level& level, int pos) override;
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
