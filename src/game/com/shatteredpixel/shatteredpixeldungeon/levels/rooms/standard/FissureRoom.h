// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.FissureRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/FissureRoom.java (82 lines)
//
// WHAT THIS IS: a room whose middle collapses into a diamond-ish chasm. Tiny
// rooms (square() <= 25) lose exactly one centre tile; larger ones carve a
// chasm where the distance to the nearest edge exceeds sqrt(smallestDim),
// with a probabilistic fringe so the rim is ragged.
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

class FissureRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"FissureRoom";

	FissureRoom();

	// Java: @Override public float[] sizeCatProbs() (:33-36)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public int minHeight()/minWidth() (:38-46)
	int minHeight() const override;
	int minWidth() const override;

	// Java: @Override public void paint(Level level) (:48-80)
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
