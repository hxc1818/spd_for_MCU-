// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CaveRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/CaveRoom.java (81 lines) on PatchRoom.
//
// WHAT THIS IS: a cave patch room. The wall patch scales with the room area
// (~30% at 4x4 up to ~60% at 18x18), clusters in 3x3 blobs, guarantees a path
// only when the room has doors, and cleans diagonal edges. PatchRoom owns the
// patch generation and the paint loop is Java's setupPatch + fillPatch(WALL).
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// PatchRoom's forwarded DeferSizeCat tag and calls setSizeCat() once --
// Java's virtual instance initialiser consumes exactly one draw
// (StandardRoom.h).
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

class CaveRoom : public PatchRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"CaveRoom";

	CaveRoom();

protected:
	// Forwards StandardRoom's deferred size-category tag so a subclass
	// that overrides sizeCatProbs() gets Java's single draw with its own
	// table instead of this class's.
	using DeferSizeCat = PatchRoom::DeferSizeCat;
	explicit CaveRoom(DeferSizeCat tag) : PatchRoom(tag) {}

public:

	// Java: @Override public float[] sizeCatProbs() (:30-33)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public int minHeight()/minWidth() (:35-43)
	int minHeight() const override;
	int minWidth() const override;

	// Java: @Override public void paint(Level level) (:70-80)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java's PatchRoom template hooks (:45-68).
	float fill() const override;
	int clustering() const override;
	bool ensurePath() const override;
	bool cleanEdges() const override;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
