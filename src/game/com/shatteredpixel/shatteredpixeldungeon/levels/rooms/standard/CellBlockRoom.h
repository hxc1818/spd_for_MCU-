// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CellBlockRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/CellBlockRoom.java (123 lines)
//
// WHAT THIS IS: a prison cell block. Inside a 3-tile wall margin an EmptyRoom
// rect is laid out as a grid of cells (rows x cols), each filled with EMPTY_SP
// or, occasionally, REGION_DECO. Doors are punched between cells and into the
// surrounding corridor, and the whole block gets a final door pass.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// StandardRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's
// virtual instance initialiser consumes exactly one draw (StandardRoom.h).
//
// LOCAL NAME DEVIATION: Java's inner-loop locals `left`/`top` shadow the Room
// fields of the same name; they are `cellLeft`/`cellTop` here.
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

class CellBlockRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"CellBlockRoom";

	CellBlockRoom();

protected:
	// Forwards StandardRoom's deferred size-category tag so a subclass
	// that overrides sizeCatProbs() gets Java's single draw with its own
	// table instead of this class's.
	using DeferSizeCat = StandardRoom::DeferSizeCat;
	explicit CellBlockRoom(DeferSizeCat tag) : StandardRoom(tag) {}

public:

	// Java: @Override public float[] sizeCatProbs() (:32-35)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public void paint(Level level) (:37-122)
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
