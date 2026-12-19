// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.DungeonTilemap. See the header.
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"

#include <cmath>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

using spd::game::com::watabou::noosa::Camera;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::PointF;

DungeonTilemap::DungeonTilemap(const spd::Ref<Texture>& tex)
    : Tilemap(tex, spd::game::com::watabou::noosa::TextureFilm(tex, SIZE, SIZE)) {}

void DungeonTilemap::map(const std::vector<int>& cells, int cols) {
	// Java: map = data; super.map( new int[data.length], cols );
	map_ = cells;
	Tilemap::map(std::vector<int>(cells.size(), 0), cols);
}

// Port-only, see the header: Java's map field is the level's array.
void DungeonTilemap::syncMapFromLevel() {
	if (Dungeon::level == nullptr) return;
	map_.assign(Dungeon::level->map.begin(), Dungeon::level->map.end());
}

// Port-only, see the header.
int DungeonTilemap::visualAt(int pos) const {
	if (pos < 0 || static_cast<size_t>(pos) >= data.size()) return -1;
	return data[static_cast<size_t>(pos)];
}

void DungeonTilemap::updateMap() {
	// Java: for (int i = 0; i < data.length; i++)
	//         data[i] = getTileVisual( i, map[i], false );
	SPD_ASSERT(map_.size() == data.size(),
	           "DungeonTilemap::updateMap: map and data lengths differ");
	const int count = static_cast<int>(data.size() < map_.size() ? data.size()
	                                                            : map_.size());
	for (int i = 0; i < count; i++) {
		data[static_cast<size_t>(i)] = getTileVisual(i, map_[static_cast<size_t>(i)], false);
	}
	Tilemap::updateMap();
}

void DungeonTilemap::updateMapCell(int cell) {
	// Java: if (Dungeon.level.insideMap(cell)) { ... 3x3 neighbours ... }
	//       else { the one tile }
	// insideMap() excludes the level border, so the 3x3 writes are in range
	// there; the explicit bounds checks below cover the else branch where
	// Java would throw.
	if (Dungeon::level != nullptr && Dungeon::level->insideMap(cell)) {
		for (const int i : PathFinder::NEIGHBOURS9) {
			const int pos = cell + i;
			if (pos < 0 || pos >= static_cast<int>(data.size()) ||
			    pos >= static_cast<int>(map_.size())) {
				continue;
			}
			data[static_cast<size_t>(pos)] =
			    getTileVisual(pos, map_[static_cast<size_t>(pos)], false);
		}
		Tilemap::updateMapCell(cell - mapWidth - 1);
		Tilemap::updateMapCell(cell + mapWidth + 1);

		// unless we're at the level's edge, then just do the one tile.
	} else {
		if (cell >= 0 && cell < static_cast<int>(data.size()) &&
		    cell < static_cast<int>(map_.size())) {
			data[static_cast<size_t>(cell)] =
			    getTileVisual(cell, map_[static_cast<size_t>(cell)], false);
		}
		Tilemap::updateMapCell(cell);
	}
}

int DungeonTilemap::screenToTile(int screenX, int screenY) {
	return screenToTile(screenX, screenY, false);
}

int DungeonTilemap::screenToTile(int screenX, int screenY, bool wallAssist) {
	Camera* cam = camera();
	SPD_ASSERT(cam != nullptr, "DungeonTilemap::screenToTile: no camera");
	SPD_ASSERT(Dungeon::level != nullptr,
	           "DungeonTilemap::screenToTile: no Dungeon.level");
	if (cam == nullptr || Dungeon::level == nullptr) return -1;

	// Java:
	//   PointF p = camera().screenToCamera( x, y ).
	//       offset( this.point().negate() ).
	//       invScale( SIZE );
	PointF p = cam->screenToCamera(screenX, screenY);
	PointF origin = point();
	origin.negate();
	p.offset(origin);
	// Java's tilemaps are never scaled, so it divides by SIZE. The port keeps
	// the division by the drawn cell size (SIZE * scale) so a rescaled world
	// still lands pointer selection on the cell under the cursor; at the
	// current world scale (GameScene::TILE_PX == SIZE) scale is 1.
	const float cellSize =
	    static_cast<float>(SIZE) * (scale.x > 0.0f ? scale.x : 1.0f);
	p.invScale(cellSize);

	// snap to the edges of the tilemap
	p.x = GameMath::gate(0, p.x,
	                     static_cast<float>(Dungeon::level->width()) - 0.001f);
	p.y = GameMath::gate(0, p.y,
	                     static_cast<float>(Dungeon::level->height()) - 0.001f);

	const int cell = static_cast<int>(p.x) +
	                 static_cast<int>(p.y) * Dungeon::level->width();

	// wall assist is used to make raised perspective tapping a bit easier.
	// If the pressed tile is a wall tile, the tap can be 'bumped' down into a
	// none-wall tile. currently this happens if the bottom 1/4 of the wall
	// tile is pressed.
	if (wallAssist && !map_.empty() && isWallAssistable(cell)) {
		// Java: p.y % 1 >= 0.75f -- fmod, since C++ % is integer-only.
		if (cell + mapWidth < size && std::fmod(p.y, 1.0f) >= 0.75f &&
		    !isWallAssistable(cell + mapWidth)) {
			return cell + mapWidth;
		}
	}

	return cell;
}

bool DungeonTilemap::isWallAssistable(int cell) {
	// Java: if (map == null || cell >= size) return false;
	if (map_.empty() || cell >= size ||
	    cell >= static_cast<int>(map_.size())) {
		return false;
	}

	if (DungeonTileSheet::wallStitcheable(map_[static_cast<size_t>(cell)])) {
		return true;
	}

	// caves region deco is very wall-like, so it counts
	if (Dungeon::depth >= 10 && Dungeon::depth <= 15 &&
	    (map_[static_cast<size_t>(cell)] == levels::Terrain::REGION_DECO ||
	     map_[static_cast<size_t>(cell)] == levels::Terrain::REGION_DECO_ALT)) {
		return true;
	}

	return false;
}

void DungeonTilemap::discover(int pos, int oldValue) {
	const int visual = getTileVisual(pos, oldValue, false);
	if (visual < 0) return;

	// SEAM: AlphaTweener removal fade not ported (noosa/tweeners is a later
	// UI-HAL wave).
	//
	// Java creates an Image of the old tile at tileToWorld(pos), adds it to
	// `parent`, and fades it out with an AlphaTweener that kills both on
	// completion. Without tweeners there is no fade to represent; dropping the
	// tile keeps the level state consistent (the reveal itself already
	// happened in `data`/Dungeon.level.map).
}

bool DungeonTilemap::overlapsPoint(float x, float y) const {
	(void)x;
	(void)y;
	// Java: return true; -- the tilemap is always hit-tested through its grid.
	return true;
}

bool DungeonTilemap::overlapsScreenPoint(int x, int y) {
	(void)x;
	(void)y;
	// Java: return true;
	return true;
}

PointF DungeonTilemap::tileToWorld(int pos) {
	SPD_ASSERT(Dungeon::level != nullptr,
	           "DungeonTilemap::tileToWorld: no Dungeon.level");
	if (Dungeon::level == nullptr) return PointF(0, 0);
	const int w = Dungeon::level->width();
	PointF p(static_cast<float>(pos % w), static_cast<float>(pos / w));
	p.scale(static_cast<float>(SIZE));
	return p;
}

PointF DungeonTilemap::tileCenterToWorld(int pos) {
	SPD_ASSERT(Dungeon::level != nullptr,
	           "DungeonTilemap::tileCenterToWorld: no Dungeon.level");
	if (Dungeon::level == nullptr) return PointF(0, 0);
	const int w = Dungeon::level->width();
	return PointF((static_cast<float>(pos % w) + 0.5f) * SIZE,
	              (static_cast<float>(pos / w) + 0.5f) * SIZE);
}

PointF DungeonTilemap::raisedTileCenterToWorld(int pos) {
	SPD_ASSERT(Dungeon::level != nullptr,
	           "DungeonTilemap::raisedTileCenterToWorld: no Dungeon.level");
	if (Dungeon::level == nullptr) return PointF(0, 0);
	const int w = Dungeon::level->width();
	return PointF((static_cast<float>(pos % w) + 0.5f) * SIZE,
	              (static_cast<float>(pos / w) + 0.1f) * SIZE);
}

int DungeonTilemap::worldToTile(float worldX, float worldY, int mapWidth) {
	// Java: return (int)(x / SIZE) + ((int)(y / SIZE) * width);
	// The cast truncates toward zero, which differs from floor() for
	// negative coordinates -- copied literally.
	return static_cast<int>(worldX / static_cast<float>(SIZE)) +
	       static_cast<int>(worldY / static_cast<float>(SIZE)) * mapWidth;
}

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
