// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CirclePitRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/CirclePitRoom.java (106 lines)
//
// WHAT THIS IS: the hand-ported exception next to the generated standard
// rooms (docs/PORTING.md rule 5). It starts like CircleWallRoom -- wall ring,
// ellipse floor, doors cut inward -- then drops a chasm ellipse and, for
// larger size categories, carves one random line from the centre to an edge.
// tools/gen_rooms.py refuses it: the paint body has locals, a switch and the
// centre/edge loop, which are unique control flow, not the shared door-loop
// shape. It is written by hand, completely, and pinned by the same Java
// golden as the generated rooms.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// StandardRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's
// virtual instance initialiser consumes exactly one draw (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class CirclePitRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"CirclePitRoom";

	CirclePitRoom();

	// Java: @Override public int minWidth()/minHeight() (:33-40)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:43-45)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public void paint(Level level) (:48-105)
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
