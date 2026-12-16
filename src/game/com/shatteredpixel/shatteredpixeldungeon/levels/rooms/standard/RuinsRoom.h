// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RuinsRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/RuinsRoom.java (100 lines)
//
// WHAT THIS IS: a patch-generated ruin. The room paints its wall ring and
// floor, then grows a random boolean patch (Patch.generate) over the interior;
// each patch cell becomes WALL, or REGION_DECO when it is an isolated cell
// (few orthogonal neighbours, decided by a Random.Int(2) draw).
//
// SUPERCLASS DEVIATION, documented: Java's RuinsRoom extends PatchRoom, which
// is NOT ported at this commit (and is not in this worker's file set). Rather
// than include a missing header, the PatchRoom machinery RuinsRoom actually
// uses (setupPatch / cleanDiagonalEdges / xyToPatchCoords plus the fill,
// clustering, ensurePath and cleanEdges knobs) is reproduced faithfully as
// private helpers of this class, built on the already-ported Patch, BArray and
// PathFinder. The Java-visible behaviour is unchanged; if PatchRoom is ported
// later, these helpers should be replaced by the shared base.
#pragma once

#include <array>
#include <cstdint>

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

class RuinsRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"RuinsRoom";

	RuinsRoom();

protected:
	// Forwards StandardRoom's deferred size-category tag so a subclass
	// that overrides sizeCatProbs() gets Java's single draw with its own
	// table instead of this class's.
	using DeferSizeCat = StandardRoom::DeferSizeCat;
	explicit RuinsRoom(DeferSizeCat tag) : StandardRoom(tag) {}

public:

	// Java: @Override public float[] sizeCatProbs() (:33-36)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean canMerge(Level l, Room other, Point p,
	//                                          int mergeTerrain) (:38-41)
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	// Java: @Override public void paint(Level level) (:68-99)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

private:
	// The four PatchRoom knobs RuinsRoom overrides (:43-66).
	float fill() const;
	int clustering() const;
	bool ensurePath() const;
	bool cleanEdges() const;

	// PatchRoom.setupPatch (:40-92).
	void setupPatch(Level& level);
	// PatchRoom.cleanDiagonalEdges (:108-134).
	void cleanDiagonalEdges();
	// PatchRoom.xyToPatchCoords (:136-138).
	int xyToPatchCoords(int x, int y) const;

	// Bounds-checked access to patch_ (Java indexes its boolean[] unchecked;
	// C++ vector[] would be UB).
	bool patchAt(int index) const;
	void setPatch(int index, bool value);

	// Java: protected boolean[] patch; (:33) -- empty is Java's null.
	spd::game::com::watabou::utils::BoolArray patch_;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
