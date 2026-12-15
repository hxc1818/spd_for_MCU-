// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.RaisedTerrainTilemap
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/tiles/
//   RaisedTerrainTilemap.java (64 lines)
//
// The raised grass/door layer above the base terrain: one 8-slot block per
// dungeon region, selected by Dungeon.depth. skipCells lets a caller suppress
// a cell; every constructor clears it, exactly like Java.
//
// PORT NOTES
//   * Java's constructor reads Assets.Environment.RAISED_TERRAIN. Assets is
//     unported, so the loaded texture is a constructor parameter, like
//     DungeonWallsTilemap.
//   * skipCells is Java's public static HashSet<Integer>, cleared by the
//     constructor.
//   * map[] reads go through mapAt(), which asserts and reads as -1 out of
//     range (Java indexes unchecked).
#pragma once

#include "compat/compat.h"
#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

class RaisedTerrainTilemap : public DungeonTilemap {
public:
	// Java: public static HashSet<Integer> skipCells = new HashSet<>(); (:38)
	// Clear it to re-enable a cell; the constructor clears it like Java.
	static spd::HashSet<int> skipCells;

	// Java: public RaisedTerrainTilemap() (:32-36) -- see the texture note.
	explicit RaisedTerrainTilemap(
	    const spd::Ref<spd::game::com::watabou::noosa::Texture>& tex);

protected:
	// Java: @Override protected int getTileVisual(int pos, int tile,
	//                                             boolean flat) (:40-69)
	int getTileVisual(int pos, int tile, bool flat) override;

private:
	// Java: private boolean wall(int cell) (:71-73)
	bool wall(int cell);

	// Bounds-checked map_ read; Java indexes the array unchecked.
	int mapAt(int pos) const;
};

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
