// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RitualRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/RitualRoom.java (114 lines)
//
// WHAT THIS IS: a PatchRoom shaped as a ritual site: REGION_DECO patch, a
// cleared 7x7 centre with eight statues around an EMBERS square, a PEDESTAL in
// the middle, and a prize or a random potion/scroll dropped on it.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// StandardRoom's DeferSizeCat tag and calls setSizeCat() once (StandardRoom.h).
//
// KNOWN LOUD STUB: placeloot() calls Level::drop(), which is still a loud stub
// at this commit (Item/Heap placement is not finished). Tests can subclass and
// override placeloot() to exercise the rest of paint().
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PatchRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class RitualRoom : public PatchRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"RitualRoom";

	RitualRoom();

protected:
	// Forwards StandardRoom's deferred size-category tag so a subclass
	// that overrides sizeCatProbs() gets Java's single draw with its own
	// table instead of this class's.
	using DeferSizeCat = PatchRoom::DeferSizeCat;
	explicit RitualRoom(DeferSizeCat tag) : PatchRoom(tag) {}

public:

	// Java: @Override public int minWidth()/minHeight() (:34-42)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:44-47)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public void paint(Level level) (:75-103)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: @Override protected float fill() (:49-58)
	float fill() const override;
	// Java: @Override protected int clustering() (:60-63)
	int clustering() const override;
	// Java: @Override protected boolean ensurePath() (:65-68)
	bool ensurePath() const override;
	// Java: @Override protected boolean cleanEdges() (:70-73)
	bool cleanEdges() const override;

	// Java: protected void placeloot(Level level, Point p) (:105-113)
	virtual void placeloot(Level& level,
	                       const spd::game::com::watabou::utils::Point& p);
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
