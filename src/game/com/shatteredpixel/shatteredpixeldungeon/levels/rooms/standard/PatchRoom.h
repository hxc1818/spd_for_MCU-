// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.PatchRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/PatchRoom.java (139 lines)
//
// WHAT THIS IS: the abstract base of rooms whose interior is a random Patch
// (the same boolean-patch generator the water/grass painters use). It owns the
// patch array, the retry-until-connected loop (with the 1%-per-100-attempts
// fill decay), the diagonal-edge cleanup and the coordinate mapping; concrete
// rooms only supply fill(), clustering(), ensurePath() and cleanEdges(), then
// decide what terrain to paint the patch with.
//
// REPRESENTATION DECISIONS
//   * Java's `boolean[] patch` is spd::BoolArray (std::vector<uint8_t>), the
//     port-wide spelling of boolean[] (BArray.h).
//   * In setupPatch() Java has a local `float fill` that shadows the fill()
//     method; C++ forbids that (tools/check_shadowing.py), so the local is
//     fillRate. The arithmetic is unchanged.
//   * Patch::generate and PathFinder are ported, so the retry loop is real.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/watabou/utils/BArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class PatchRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.PatchRoom";

	PatchRoom() = default;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java's `{ setSizeCat(); }` instance initialiser runs after the base
	// constructor and dispatches sizeCatProbs() virtually. A C++ base
	// constructor cannot, so a subclass that overrides sizeCatProbs() passes
	// this tag and calls setSizeCat() once in its own body (StandardRoom.h).
	// PatchRoom is in the inheritance chain, so it forwards the tag.
	using DeferSizeCat = StandardRoom::DeferSizeCat;
	explicit PatchRoom(DeferSizeCat tag) : StandardRoom(tag) {}

	// Java: protected boolean[] patch; (:33)
	spd::game::com::watabou::utils::BoolArray patch;

	// Java: protected abstract float fill(); (:35)
	virtual float fill() const = 0;
	// Java: protected abstract int clustering(); (:36)
	virtual int clustering() const = 0;
	// Java: protected abstract boolean ensurePath(); (:37)
	virtual bool ensurePath() const = 0;
	// Java: protected abstract boolean cleanEdges(); (:38)
	virtual bool cleanEdges() const = 0;

	// Java: protected void setupPatch(Level level) (:40-92)
	void setupPatch(Level& level);

	// Java: protected void fillPatch(Level level, int terrain) (:94-104)
	void fillPatch(Level& level, int terrain);

	// Java: protected void cleanDiagonalEdges() (:106-134)
	void cleanDiagonalEdges();

	// Java: protected int xyToPatchCoords(int x, int y) (:136-138)
	int xyToPatchCoords(int x, int y);
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
