// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.FogOfWar. See the header for
// the Pixmap/Bitmap, TextureCache and SPDSettings seams.
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/FogOfWar.h"

#include <algorithm>
#include <map>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::Rect;

namespace {

// Java: private static final int VISIBLE = 0x00000000;
//       private static final int INVISIBLE = 0xFF000000;
constexpr int VISIBLE = 0x00000000;
constexpr int INVISIBLE = 0xFF000000;

// Java: private static int VISITED = 0x99000000;
//       private static int MAPPED = 0x99193366;
// Mutable statics, adjusted per updateTexture() from the brightness level.
int VISITED = 0x99000000;
int MAPPED = 0x99193366;

// Java: private static final int FOG_COLORS[][] -- first index visibility,
// second brightness. The v4.0.3 code declares it but the update path uses the
// VISITED/MAPPED fields above; kept for parity, marked so it costs no warning.
[[maybe_unused]] constexpr uint32_t FOG_COLORS[4][3] = {
    // visible
    {0x00000000u, 0x00000000u, 0x00000000u},
    // visited
    {0x99000000u, 0x77000000u, 0x55000000u},
    // mapped
    {0x99193366u, 0x77193366u, 0x55193366u},
    // invisible
    {0xFF000000u, 0xFF000000u, 0xFF000000u},
};

// SEAM: TextureCache.create(key, w, h) / TextureCache.remove(key). Java's cache
// is process-wide; a function-local static keeps the same lifetime without a
// static-initialisation-order dependency.
std::map<std::string, spd::Ref<Texture>>& textureCache() {
	static std::map<std::string, spd::Ref<Texture>> cache;
	return cache;
}

spd::Ref<Texture> createCachedTexture(const std::string& key, int w, int h) {
	std::map<std::string, spd::Ref<Texture>>& cache = textureCache();
	const auto it = cache.find(key);
	if (it != cache.end()) return it->second;

	// Java TextureCache.create allocates an empty Pixmap; the FogOfWar
	// constructor fills it black afterwards. create() filters LINEAR and
	// clamps (TextureCache.java:94), so the fog mask is stretched bilinearly.
	auto tex = spd::makeRef<Texture>(spd::makeRef<Bitmap>(w, h));
	tex->filter(Texture::Filter::LINEAR);
	cache[key] = tex;
	return tex;
}

void removeCachedTexture(const std::string& key) {
	textureCache().erase(key);
}

}  // namespace

FogOfWar::BrightnessProvider FogOfWar::brightnessProvider = nullptr;

FogOfWar::FogOfWar(int mapWidth, int mapHeight) : Image() {
	mapWidth_ = mapWidth;
	mapHeight_ = mapHeight;
	mapLength_ = mapHeight * mapWidth;

	pWidth_ = mapWidth * PIX_PER_TILE;
	pHeight_ = mapHeight * PIX_PER_TILE;

	width2_ = 1;
	while (width2_ < pWidth_) {
		width2_ <<= 1;
	}

	height2_ = 1;
	while (height2_ < pHeight_) {
		height2_ <<= 1;
	}

	const float size = static_cast<float>(DungeonTilemap::SIZE) /
	                   static_cast<float>(PIX_PER_TILE);
	width = static_cast<float>(width2_) * size;
	height = static_cast<float>(height2_) * size;

	cacheKey_ = "FogOfWar" + std::to_string(width2_) + "x" +
	            std::to_string(height2_);
	setTexture(createCachedTexture(cacheKey_, width2_, height2_));

	// Java: texture.bitmap.setColor( 0x000000FF ); texture.bitmap.fill();
	// Pixmap stores RGBA; Bitmap is ARGB, so opaque black is 0xFF000000.
	texture->bitmap().fill(0xFF000000);

	// Java: scale.set( size, size );
	scale.set(size, size);

	toUpdate_.push_back(Rect(0, 0, mapWidth_, mapHeight_));
}

void FogOfWar::updateFog() {
	toUpdate_.clear();
	toUpdate_.push_back(Rect(0, 0, mapWidth_, mapHeight_));
}

void FogOfWar::updateFog(const Rect& update) {
	// Java iterates a snapshot of toUpdate; merging into the first intersecting
	// rect and returning keeps the queue coalesced.
	for (size_t i = 0; i < toUpdate_.size(); i++) {
		const Rect r = toUpdate_[i];
		if (!r.intersect(update).isEmpty()) {
			toUpdate_.erase(toUpdate_.begin() + static_cast<long>(i));
			toUpdate_.push_back(r.unionWith(update));
			return;
		}
	}
	toUpdate_.push_back(update);
}

void FogOfWar::updateFog(int cell, int radius) {
	// Java:
	//   Rect update = new Rect( (cell % mapWidth) - radius, ... );
	//   update.left = Math.max(0, update.left); ...
	const int col = mapWidth_ != 0 ? cell % mapWidth_ : 0;
	const int row = mapWidth_ != 0 ? cell / mapWidth_ : 0;

	Rect update(col - radius, row - radius,
	            col - radius + 1 + 2 * radius,
	            row - radius + 1 + 2 * radius);
	update.left = std::max<int32_t>(0, update.left);
	update.top = std::max<int32_t>(0, update.top);
	update.right = std::min<int32_t>(mapWidth_, update.right);
	update.bottom = std::min<int32_t>(mapHeight_, update.bottom);

	if (update.isEmpty()) return;
	updateFog(update);
}

void FogOfWar::updateFogArea(int areaX, int areaY, int areaW, int areaH) {
	updateFog(Rect(areaX, areaY, areaX + areaW, areaY + areaH));
}

void FogOfWar::moveToUpdating() {
	updating_ = toUpdate_;
	toUpdate_.clear();
}

void FogOfWar::updateTexture(const BoolArray& visibleCells,
                             const BoolArray& visitedCells,
                             const BoolArray& mappedCells) {
	visibleCells_ = &visibleCells;
	visitedCells_ = &visitedCells;
	mappedCells_ = &mappedCells;

	moveToUpdating();

	// Java: int brightness = SPDSettings.brightness();
	// SEAM: the provider is nullptr by default, which is Java's default 0
	// (SPDSettings.java:93). Renamed from `brightness` because Visual already
	// has a brightness(float) method.
	const int brightnessLevel =
	    brightnessProvider != nullptr ? brightnessProvider() : 0;
	if (brightnessLevel <= 0) {
		VISITED = 0x99000000;
		MAPPED = 0x99193366;
	} else if (brightnessLevel >= 1) {
		// fog of war is lightening if brightness is increased, to improve
		// visibility
		VISITED = 0x77000000;
		MAPPED = 0x77193388;
	}

	bool fullUpdate = false;
	if (updating_.size() == 1) {
		const Rect& update = updating_[0];
		if (update.height() == mapHeight_ && update.width() == mapWidth_) {
			fullUpdate = true;
		}
	}

	// Java: Pixmap fog = texture.bitmap; fog.setBlending(None).
	// Bitmap::set/fillRect are plain overwrites, which is Pixmap's None mode.
	Bitmap& fog = texture->bitmap();

	for (const Rect& update : updating_) {
		for (int i = update.top; i < update.bottom; i++) {
			int cell = mapWidth_ * i + update.left;
			for (int j = update.left; j < update.right; j++) {
				if (Dungeon::level == nullptr ||
				    cell >= Dungeon::level->length()) {
					// Java: if (cell >= Dungeon.level.length()) continue;
					// NOTE: Java does NOT increment cell on this path (the
					// `cell++` sits after the skip); the outer loop still
					// advances j, so it terminates. Copied literally.
					continue;
				}

				const size_t idx = static_cast<size_t>(cell);
				const bool discoverable =
				    idx < Dungeon::level->discoverable.size() &&
				    Dungeon::level->discoverable[idx] != 0;
				const bool isVisible =
				    idx < visibleCells.size() && visibleCells[idx] != 0;
				const bool isVisited =
				    idx < visitedCells.size() && visitedCells[idx] != 0;
				const bool isMapped =
				    idx < mappedCells.size() && mappedCells[idx] != 0;

				if (!discoverable ||
				    (!isVisible && !isVisited && !isMapped)) {
					// we skip filling cells here if it isn't a full update
					// because they must already be dark
					if (fullUpdate) fillCell(fog, j, i, INVISIBLE);
					cell++;
					continue;
				}

				// wall tiles
				if (wall(cell)) {
					// always dark if nothing is beneath them
					if (cell + mapWidth_ >= mapLength_) {
						fillCell(fog, j, i, INVISIBLE);

						// internal wall tiles, need to check both the left and
						// right side, to account for only one half of them
						// being seen
					} else if (wall(cell + mapWidth_)) {
						// left side
						if (cell % mapWidth_ != 0) {
							// picks the darkest fog between current tile, left,
							// and below-left (if left is a wall).
							if (wall(cell - 1)) {
								// if below-left is also a wall, then we should
								// be dark no matter what.
								if (wall(cell + mapWidth_ - 1)) {
									fillLeft(fog, j, i, INVISIBLE);
								} else {
									fillLeft(fog, j, i,
									         getCellFog({cell, cell + mapWidth_ - 1, cell - 1}));
								}
							} else {
								fillLeft(fog, j, i, getCellFog({cell, cell - 1}));
							}
						} else {
							fillLeft(fog, j, i, INVISIBLE);
						}

						// right side
						if ((cell + 1) % mapWidth_ != 0) {
							// picks the darkest fog between current tile,
							// right, and below-right (if right is a wall).
							if (wall(cell + 1)) {
								// if below-right is also a wall, then we should
								// be dark no matter what.
								if (wall(cell + mapWidth_ + 1)) {
									fillRight(fog, j, i, INVISIBLE);
								} else {
									fillRight(fog, j, i,
									          getCellFog({cell, cell + mapWidth_ + 1, cell + 1}));
								}
							} else {
								fillRight(fog, j, i, getCellFog({cell, cell + 1}));
							}
						} else {
							fillRight(fog, j, i, INVISIBLE);
						}

						// camera-facing wall tiles
						// darkest between themselves and the tile below them
					} else {
						fillCell(fog, j, i, getCellFog({cell, cell + mapWidth_}));
					}

					// other tiles, just their direct value
				} else {
					fillCell(fog, j, i, getCellFog(cell));
				}

				cell++;
			}
		}
	}
}

bool FogOfWar::wall(int cell) {
	// Java: return DungeonTileSheet.wallStitcheable( Dungeon.level.map[cell] );
	// The bounds check is the port's no-exceptions policy; a valid level map
	// always has the cell.
	if (Dungeon::level == nullptr) return false;
	const std::vector<int32_t>& levelMap = Dungeon::level->map;
	if (cell < 0 || static_cast<size_t>(cell) >= levelMap.size()) return false;
	return DungeonTileSheet::wallStitcheable(levelMap[static_cast<size_t>(cell)]);
}

int FogOfWar::getCellFog(int cell) {
	// Java reads the arrays unchecked. The port keeps an out-of-range read as
	// "invisible" instead of undefined behaviour.
	if (visibleCells_ == nullptr || visitedCells_ == nullptr ||
	    mappedCells_ == nullptr || cell < 0) {
		return INVISIBLE;
	}
	const size_t idx = static_cast<size_t>(cell);

	if (idx < visibleCells_->size() && (*visibleCells_)[idx] != 0) {
		return VISIBLE;
	} else if (idx < visitedCells_->size() && (*visitedCells_)[idx] != 0) {
		return VISITED;
	} else if (idx < mappedCells_->size() && (*mappedCells_)[idx] != 0) {
		return MAPPED;
	} else {
		return INVISIBLE;
	}
}

int FogOfWar::getCellFog(std::initializer_list<int> cells) {
	// Java varargs: if multiple cells are referenced, pick the darkest value.
	int result = VISIBLE;
	for (const int cell : cells) {
		const int value = getCellFog(cell);
		if (value == INVISIBLE) return INVISIBLE;  // just return it right away
		if (value == MAPPED) {
			result = MAPPED;
		} else if (value == VISITED && result == VISIBLE) {
			result = VISITED;
		}
	}
	return result;
}

void FogOfWar::fillLeft(Bitmap& fog, int cellX, int cellY, int color) {
	// Java rotates ARGB to Pixmap's RGBA before setColor; Bitmap is ARGB, so
	// the constant is already in the right order here (see the header note).
	fog.fillRect(cellX * PIX_PER_TILE, cellY * PIX_PER_TILE, PIX_PER_TILE / 2,
	             PIX_PER_TILE, static_cast<uint32_t>(color));
}

void FogOfWar::fillRight(Bitmap& fog, int cellX, int cellY, int color) {
	fog.fillRect(cellX * PIX_PER_TILE + PIX_PER_TILE / 2,
	             cellY * PIX_PER_TILE, PIX_PER_TILE / 2, PIX_PER_TILE,
	             static_cast<uint32_t>(color));
}

void FogOfWar::fillCell(Bitmap& fog, int cellX, int cellY, int color) {
	fog.fillRect(cellX * PIX_PER_TILE, cellY * PIX_PER_TILE, PIX_PER_TILE,
	             PIX_PER_TILE, static_cast<uint32_t>(color));
}

void FogOfWar::draw() {
	// Java: if (!toUpdate.isEmpty()) updateTexture( Dungeon.level.heroFOV,
	//     Dungeon.level.visited, Dungeon.level.mapped );
	if (!toUpdate_.empty() && Dungeon::level != nullptr) {
		updateTexture(Dungeon::level->heroFOV, Dungeon::level->visited,
		              Dungeon::level->mapped);
	}

	Image::draw();
}

void FogOfWar::destroy() {
	Image::destroy();
	// Java: TextureCache.remove( FogOfWar.class );
	if (texture != nullptr) removeCachedTexture(cacheKey_);
}

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
