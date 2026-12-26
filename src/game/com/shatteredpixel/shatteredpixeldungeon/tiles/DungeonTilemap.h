// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.tiles.DungeonTilemap
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.java
//
// DungeonTilemap is the bridge between the level grid and the Tilemap
// renderer: `map_` is Dungeon.level.map (terrain ids) while the inherited
// `data` holds the tile-sheet visual id each cell resolves to through the
// subclass's getTileVisual(). It also owns the screen <-> world <-> cell
// conversions the input code uses.
//
// PORT NOTES
//   * Java's `protected int[] map` is `std::vector<int> map_` (the name would
//     otherwise read like the inherited `map(...)` method). The array is
//     COPIED, unlike Java's reference: std::vector owns its storage. Callers
//     that mutate Dungeon.level.map afterwards must call map() again; every
//     ported caller maps a freshly built level.
//   * `Dungeon.level` is a spd::Ref, so the Java NPE cases become explicit
//     null guards. No exception is thrown; a missing level is a wiring bug and
//     the conversion helpers return a harmless fallback after an assert.
//   * The `discover()` fade needs noosa/tweeners (see the SEAM comment in the
//     .cpp): the tile is dropped, not faded.
//   * overlapsPoint()/overlapsScreenPoint() hide Visual's non-virtual C++
//     methods (Java overrides them). Same bodies, no dynamic dispatch through
//     a Visual* -- -fno-rtti has no virtual slot for them in the base.
#pragma once

#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/Tilemap.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

class DungeonTilemap : public spd::game::com::watabou::noosa::Tilemap {
public:
	// Java: public static final int SIZE = 16;
	static constexpr int SIZE = 16;

	explicit DungeonTilemap(const spd::Ref<
	                        spd::game::com::watabou::noosa::Texture>& tex);

	// Java: @Override public void map( int[] data, int cols )
	// Keeps the terrain array in map_ and gives Tilemap a zeroed visual array.
	using watabou::noosa::Tilemap::map;
	void map(const std::vector<int>& cells, int cols) override;

	// Port-only: re-copy Dungeon.level.map into map_. Java's map field IS
	// Dungeon.level.map (one array), so its updateMap()/updateMapCell() see
	// every later mutation for free; the port's map_ is a copy and must be
	// refreshed before an incremental update (GameScene::updateMap does it).
	void syncMapFromLevel();

	// Port-only: the visual id resolved for a cell by the last update
	// (Java's protected data[] read through a probe subclass in tests).
	int visualAt(int pos) const;

	// Java: @Override public synchronized void updateMap()
	void updateMap() override;

	// Java: @Override public synchronized void updateMapCell( int cell )
	void updateMapCell(int cell) override;

	int screenToTile(int screenX, int screenY);
	// Java: public int screenToTile( int x, int y, boolean wallAssist )
	int screenToTile(int screenX, int screenY, bool wallAssist);

	// Java: @Override public boolean overlapsPoint( float x, float y )
	bool overlapsPoint(float x, float y) const;
	// Java: @Override public boolean overlapsScreenPoint( int x, int y )
	bool overlapsScreenPoint(int x, int y);

	// Java: public void discover( int pos, int oldValue )
	void discover(int pos, int oldValue);

	// Java: public static PointF tileToWorld( int pos )
	static spd::game::com::watabou::utils::PointF tileToWorld(int pos);
	// Java: public static PointF tileCenterToWorld( int pos )
	static spd::game::com::watabou::utils::PointF tileCenterToWorld(int pos);
	// Java: public static PointF raisedTileCenterToWorld( int pos )
	static spd::game::com::watabou::utils::PointF raisedTileCenterToWorld(int pos);
	// Java: public static int worldToTile( float x, float y, int width )
	// NAME DEVIATION: `width` -> mapWidth, it would shadow Visual::width.
	static int worldToTile(float worldX, float worldY, int mapWidth);

protected:
	// Java: protected abstract int getTileVisual( int pos, int tile, boolean flat );
	virtual int getTileVisual(int pos, int tile, bool flat) = 0;

	// Java: protected int[] map;
	std::vector<int> map_;

private:
	// Java: private boolean isWallAssistable( int cell )
	bool isWallAssistable(int cell);
};

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
