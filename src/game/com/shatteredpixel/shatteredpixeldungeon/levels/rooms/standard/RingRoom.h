// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RingRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/RingRoom.java (105 lines)
//
// WHAT THIS IS: a room with a wall ring inset by a passage width, and for
// rooms at least 10 wide/tall a decorated centre with a doorway punched
// through the ring toward the nearest wall. centerDecoTiles() and
// placeCenterDetail() are the protected seams subclasses use.
//
// KNOWN LOUD STUB: placeCenterDetail() calls Level::drop(), which is still a
// loud stub at this commit (Item/Heap placement is not finished). Painting a
// room with minDim >= 10 therefore aborts exactly where Java would drop the
// prize, instead of silently skipping it.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// StandardRoom's DeferSizeCat tag and calls setSizeCat() once (StandardRoom.h).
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

class RingRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RingRoom";

	RingRoom();

protected:
	// Forwards StandardRoom's deferred size-category tag so a subclass
	// that overrides sizeCatProbs() gets Java's single draw with its own
	// table instead of this class's.
	using DeferSizeCat = StandardRoom::DeferSizeCat;
	explicit RingRoom(DeferSizeCat tag) : StandardRoom(tag) {}

public:

	// Java: @Override public int minWidth()/minHeight() (:32-40)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:42-45)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public void paint(Level level) (:47-96)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: protected int centerDecoTiles() (:98-100)
	virtual int centerDecoTiles();
	// Java: protected void placeCenterDetail(Level level, int pos) (:102-104)
	virtual void placeCenterDetail(Level& level, int pos);
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
