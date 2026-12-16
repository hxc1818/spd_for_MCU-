// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CircleWallRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/CircleWallRoom.java (52 lines)
//
// WHAT THIS IS: a circular arena -- a wall ring, an ellipse of floor, every
// door cut inward to the centre, then a smaller ellipse of wall in the middle.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// StandardRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's
// virtual instance initialiser consumes exactly one draw (StandardRoom.h).
//
// DUPLICATION AT 552dd2c: generated_standard_rooms.generated.{h,cpp} also
// declares/defines CircleWallRoom and EmptyRoom. This standalone file is the
// hand-owned port; integration must retire the generated copies. This file
// never includes the generated header.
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

class CircleWallRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"CircleWallRoom";

	CircleWallRoom();

protected:
	// Forwards StandardRoom's deferred size-category tag so a subclass
	// that overrides sizeCatProbs() gets Java's single draw with its own
	// table instead of this class's.
	using DeferSizeCat = StandardRoom::DeferSizeCat;
	explicit CircleWallRoom(DeferSizeCat tag) : StandardRoom(tag) {}

public:

	// Java: @Override public float[] sizeCatProbs() (:31-33)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public void paint(Level level) (:36-51)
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
