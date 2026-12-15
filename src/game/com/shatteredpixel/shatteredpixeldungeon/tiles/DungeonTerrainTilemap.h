// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.DungeonTerrainTilemap
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/tiles/
//   DungeonTerrainTilemap.java
//
// DungeonTerrainTilemap is the base terrain layer. It draws the direct floor /
// decoration visuals, stitched water and chasm edges, and the raised versions
// of walls, doors and decorations. Its static `instance` is what the static
// tile() helper reads.
//
// PORT NOTES
//   * Java's constructor reads Dungeon.level.tilesTex() and lets Assets load
//     the texture. Assets/TextureCache are unported, so the loaded texture is a
//     constructor parameter, like DungeonWallsTilemap.
//   * `Dungeon.level instanceof MiningLevel` has no RTTI: the level's dotted
//     class name is compared instead (the Dungeon::interfloorTeleportAllowed
//     idiom). MiningLevel itself is not ported, but a level that names itself
//     that way still gets the mining floor deco.
//   * stitchWaterTile()/stitchChasmTile() are not exposed by the ported
//     DungeonTileSheet (outside this work's file set), so their Java tables and
//     stitching live verbatim in the .cpp.
//   * needsRender() hides Tilemap's non-virtual C++ method (Java overrides it).
//     The body is Java's, but the base draw()/image() cannot dispatch to it --
//     the same policy as DungeonWallsTilemap::overlapsPoint.
//   * Java indexes map[] unchecked and map_ is a std::vector: mapAt() asserts
//     and reads as -1 outside the range, like DungeonWallsTilemap.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

class DungeonTerrainTilemap : public DungeonTilemap {
public:
	// Java: static DungeonTerrainTilemap instance; (:32)
	// The most recently constructed terrain layer; tile() reads it. A raw
	// pointer, exactly like GameScene's static scene.
	inline static DungeonTerrainTilemap* instance = nullptr;

	// Java: public DungeonTerrainTilemap() -- see the texture note.
	explicit DungeonTerrainTilemap(
	    const spd::Ref<spd::game::com::watabou::noosa::Texture>& tex);

	// Java: public static Image tile(int pos, int tile) (:119-123)
	static spd::Ref<spd::game::com::watabou::noosa::Image> tile(int pos,
	                                                           int tile);

	// Java: @Override protected boolean needsRender(int pos) (:125-128).
	// Hides the inherited non-virtual method -- see the header note.
	bool needsRender(int pos);

protected:
	// Java: @Override protected int getTileVisual(int pos, int tile,
	//                                             boolean flat) (:42-117)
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
