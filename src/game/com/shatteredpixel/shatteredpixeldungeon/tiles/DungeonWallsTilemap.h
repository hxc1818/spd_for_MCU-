// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.tiles.DungeonWallsTilemap
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/tiles/
//   DungeonWallsTilemap.java (132 lines)
//
// DungeonWallsTilemap is the raised wall layer: for every cell it decides
// whether the cell is an internal wall top (stitched with its four diagonal
// neighbours), a wall overhang above a wall, a sideways door face, or an
// overhang above a door / statue / region deco / grass. Everything it needs
// from the tile sheet lives in DungeonTileSheet.
//
// PORT NOTES
//   * Java's constructor reads Dungeon.level.tilesTex() and lets Assets load
//     the texture. Assets/TextureCache are unported, so the loaded texture is
//     a constructor parameter, like DungeonTilemap's own port.
//   * `skipCells` is Java's public static HashSet<Integer>. It is cleared by
//     every constructor, exactly like Java.
//   * Java indexes map[] unchecked. map_ is a std::vector here, so an
//     out-of-range read is undefined; mapAt() asserts and reads as -1
//     ("nothing there"), the same value the map-edge code already passes.
//   * overlapsPoint()/overlapsScreenPoint() hide Visual's non-virtual C++
//     methods (Java overrides them). Same bodies, no dynamic dispatch through
//     a Visual* -- -fno-rtti has no virtual slot for them in the base.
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

class DungeonWallsTilemap : public DungeonTilemap {
public:
	// Java: public static HashSet<Integer> skipCells = new HashSet<>(); (:31)
	// Clear it to re-enable a cell; the constructor clears it like Java.
	static spd::HashSet<int> skipCells;

	// Java: public DungeonWallsTilemap() (:33-37) -- see the texture note.
	explicit DungeonWallsTilemap(
	    const spd::Ref<spd::game::com::watabou::noosa::Texture>& tex);

	// Java: @Override public boolean overlapsPoint( float x, float y )
	// (:123-125). Always true, same as the base.
	bool overlapsPoint(float x, float y) const;
	// Java: @Override public boolean overlapsScreenPoint( int x, int y )
	// (:128-130). Always true, same as the base.
	bool overlapsScreenPoint(int x, int y);

protected:
	// Java: @Override protected int getTileVisual(int pos, int tile, boolean flat)
	// (:39-120)
	int getTileVisual(int pos, int tile, bool flat) override;

private:
	// Bounds-checked map_ read; Java indexes the array unchecked.
	int mapAt(int pos) const;
};

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
