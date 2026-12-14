// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.tiles.DungeonTileSheet
// (SPN v4.0.3), LEVEL-GENERATION SUBSET.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.java
// for the two predicates level generation reads:
//
//   * floorTile(int) (:178-180)      -- used by CavesPainter.generateGold;
//   * wallStitcheable(int) (:249-254) -- used by CityPainter.decorate.
//
// WHAT THIS IS NOT: the visual half of DungeonTileSheet (raised/flat/overhang
// tile selection, stitching, alt-variant selection, water/chasm stitching) is
// rendering. It needs textures, GameScene and the whole visual layer, and no
// game logic reads it. Only the terrain constants those two predicates touch
// are declared here, with the exact Java values, and directVisual() is the
// final content of Java's directVisuals SparseArray for the entries that can
// affect `directVisuals.get(tile, CHASM) < CHASM`.
//
// VALUES ARE LOAD-BEARING: the ids come from Java's xy(x,y) = (x-1) + 16*(y-1)
// and the CHASM comparison in floorTile() is an accident of that layout (e.g.
// LOCKED_EXIT is a "floor" visual id above CHASM, so floorTile is false for it).
// They are copied exactly, not re-derived.
#pragma once

#include <cstdint>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

namespace detail {

// Java: private static int xy(int x, int y) (:38-41). Free constexpr so the
// class's own constants can use it (a member function is not usable in a
// constant expression inside the still-incomplete class).
constexpr int dsXy(int x, int y) { return (x - 1) + 16 * (y - 1); }

}  // namespace detail

class DungeonTileSheet {
public:
	// Java: private static final int WIDTH = 16; (:36)
	static constexpr int WIDTH = 16;
	// Java: public static final int NULL_TILE = -1; (:44)
	static constexpr int NULL_TILE = -1;

	// ---- Floor tiles (:52-79), the subset floorTile() can observe --------
	static constexpr int GROUND = detail::dsXy(1, 1);
	static constexpr int FLOOR = GROUND + 0;
	static constexpr int FLOOR_DECO = GROUND + 1;
	static constexpr int GRASS = GROUND + 2;
	static constexpr int EMBERS = GROUND + 3;
	static constexpr int FLOOR_SP = GROUND + 4;
	static constexpr int ENTRANCE = GROUND + 16;
	static constexpr int EXIT = GROUND + 17;
	static constexpr int WELL = GROUND + 18;
	static constexpr int EMPTY_WELL = GROUND + 19;
	static constexpr int PEDESTAL = GROUND + 20;
	static constexpr int ENTRANCE_SP = GROUND + 22;
	static constexpr int CHASM = detail::dsXy(9, 2);
	static constexpr int WATER = detail::dsXy(1, 3);

	// ---- Flat wall tiles (:187-201), for LOCKED_EXIT / UNLOCKED_EXIT ------
	static constexpr int FLAT_WALLS = detail::dsXy(1, 4);
	static constexpr int UNLOCKED_EXIT = FLAT_WALLS + 12;
	static constexpr int LOCKED_EXIT = FLAT_WALLS + 13;

	// Java: public static boolean floorTile(int tile) (:178-180)
	static bool floorTile(int tile);

	// Java: public static boolean wallStitcheable(int tile) (:249-254)
	static bool wallStitcheable(int tile);

private:
	// Java: directVisuals.get(tile, CHASM) -- the SparseArray lookup with the
	// CHASM default, reduced to the entries that matter (see the header note).
	static int directVisual(int tile);
};

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
