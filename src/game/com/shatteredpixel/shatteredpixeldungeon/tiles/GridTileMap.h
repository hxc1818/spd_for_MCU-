// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.GridTileMap
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/tiles/
//   GridTileMap.java (64 lines)
//
// GridTileMap draws the optional visual grid over the level: a checkerboard of
// tinted cells whose visual id is selected by SPDSettings.visualGrid(). Floors
// (including high/furrowed grass) get the plain grid visual; doors get one of
// three door variants depending on the cell above.
//
// PORT NOTES
//   * Java's constructor reads Assets.Environment.VISUAL_GRID. Assets is
//     unported, so the loaded texture is a constructor parameter, like
//     DungeonTerrainTilemap/DungeonWallsTilemap.
//   * Java indexes map[pos - mapWidth] unchecked. map_ is a std::vector, so an
//     out-of-range read would be undefined behaviour; mapAt() asserts and
//     returns -1 ("nothing there"), the DungeonTerrainTilemap policy.
//   * The checkerboard parity test uses Java's non-negative `%`, which is the
//     same as C++'s for the non-negative pos/mapWidth values involved.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

class GridTileMap : public DungeonTilemap {
public:
	// Java: public GridTileMap() -- see the texture note.
	explicit GridTileMap(
	    const spd::Ref<spd::game::com::watabou::noosa::Texture>& tex);

	// Java: @Override public synchronized void updateMap() (:39-43)
	void updateMap() override;

protected:
	// Java: @Override protected int getTileVisual(int pos, int tile,
	//                                             boolean flat) (:45-62)
	int getTileVisual(int pos, int tile, bool flat) override;

private:
	// Java: private int gridSetting = -1; (:37)
	int gridSetting = -1;

	// Bounds-checked map_ read; Java indexes the array unchecked.
	int mapAt(int pos) const;
};

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
