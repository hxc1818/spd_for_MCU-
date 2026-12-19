// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.WallBlockingTilemap
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/tiles/
//   WallBlockingTilemap.java (240 lines)
//
// WallBlockingTilemap draws the wall shadows the fog of war cannot express:
// each cell resolves to CLEARED (draw nothing), BLOCK_NONE, or a bit field of
// blocked sides (left/right/both/below) that darkens the wall overhangs around
// the hero's field of view.
//
// PORT NOTES
//   * Java's constructor reads Assets.Environment.WALL_BLOCKING. Assets is
//     unported, so the loaded texture is a constructor parameter, like
//     DungeonWallsTilemap.
//   * `Dungeon.level instanceof HallsBossLevel` / `instanceof MiningLevel`
//     have no RTTI: the level's dotted class name is compared instead (the
//     Dungeon::interfloorTeleportAllowed idiom).
//   * Dungeon.level arrays are read with the FogOfWar bounds policy: an
//     out-of-range read (map edge, lazily allocated array) is false instead of
//     Java's AIOOBE/NPE.
//   * Java's `data` starts as `new int[level.length()]` (all zeros, which is
//     BLOCK_RIGHT) until updateMap() runs; the constructor's map() call runs
//     the updateMap() override exactly like Java's virtual call.
//   * NAME DEVIATION: updateArea's x/y/w/h parameters are areaX/areaY/areaW/
//     areaH, x/y would shadow Visual::x/y.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/Tilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

class WallBlockingTilemap : public spd::game::com::watabou::noosa::Tilemap {
public:
	// Java: public static final int SIZE = 16;
	static constexpr int SIZE = 16;

	// Java: public WallBlockingTilemap() (:44-47) -- see the texture note.
	explicit WallBlockingTilemap(
	    const spd::Ref<spd::game::com::watabou::noosa::Texture>& tex);

	// Java: @Override public synchronized void updateMap() (:50-63)
	void updateMap() override;
	// Java: @Override public synchronized void updateMapCell( int cell )
	// (:67-192)
	void updateMapCell(int cell) override;

	// Java: public synchronized void updateArea( int cell, int radius )
	// (:216-227)
	void updateArea(int cell, int radius);
	// Java: public synchronized void updateArea( int x, int y, int w, int h )
	// (:229-238)
	void updateArea(int areaX, int areaY, int areaW, int areaH);

	// Port-only: the visual id resolved for a cell by the last update (Java's
	// protected data[], read through a probe subclass in tests).
	int visualAt(int pos) const;

private:
	// Java's private id constants (:37-42). Load-bearing: the values are the
	// wall_blocking.png atlas layout.
	static constexpr int CLEARED = -2;
	static constexpr int BLOCK_NONE = -1;
	static constexpr int BLOCK_RIGHT = 0;
	static constexpr int BLOCK_LEFT = 1;
	static constexpr int BLOCK_ALL = 2;
	static constexpr int BLOCK_BELOW = 3;

	// Java: private int curr; (:65) -- scratch shared by the update branches.
	int curr = 0;

	// Java: private boolean fogHidden( int cell ) (:194-202)
	bool fogHidden(int cell);
	// Java: private boolean wall( int cell ) (:204-206)
	bool wall(int cell);
	// Java: private boolean shelf( int cell ) (:208-210)
	bool shelf(int cell);
	// Java: private boolean door( int cell ) (:212-214). Unused in Java too
	// (updateMapCell tests the terrain, not the neighbour); kept for a
	// faithful diff.
	[[maybe_unused]] bool door(int cell);

	// Bounds-checked reads of Dungeon.level (see the header note).
	int mapAt(int cell) const;
	bool discoverableAt(int cell) const;
	bool visitedAt(int cell) const;
	bool mappedAt(int cell) const;
};

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
