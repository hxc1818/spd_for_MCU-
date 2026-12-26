// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.TerrainFeaturesTilemap.
// See TerrainFeaturesTilemap.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/TerrainFeaturesTilemap.h"

#include <algorithm>
#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTileSheet.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/tweeners/ScaleTweener.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {

using levels::Terrain;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::utils::RectF;

namespace {

// Java: Assets.Environment.TERRAIN_FEATURES. The real 256x256 sheet loads
// through BitmapCache when the HAL asset loader is installed; without it
// (headless tests) a grey placeholder of exactly that size keeps every
// 16x16 film index valid.
const spd::Ref<Texture>& featureAtlas() {
	static spd::Ref<Texture> atlas =
	    Texture::get(Assets::Environment::TERRAIN_FEATURES);
	if (atlas != nullptr) return atlas;
	static spd::Ref<Texture> fallback = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(256, 256, 0xFF808080u));
	return fallback;
}

const char* const kLastShopLevelName =
    "com.shatteredpixel.shatteredpixeldungeon.levels.LastShopLevel";

// Java: private static Image frame( SparseArray<RectF> tileset, int visual ).
// The shared tail of getTrapVisual/getPlantVisual/tile: a null film entry is
// Java's null Image.
spd::Ref<Image> frameImage(
    const spd::Ref<Texture>& tex,
    const spd::game::com::watabou::noosa::TextureFilm& tileset, int visual) {
	const RectF* const uv = tileset.get(visual);
	if (uv == nullptr) return nullptr;
	spd::Ref<Image> img = spd::makeRef<Image>(tex);
	img->frame(*uv);
	return img;
}

// Java: new ScaleTweener( plant, new PointF(1, 1), 0.2f ) { onComplete ->
//   plant.killAndErase(); killAndErase(); updateMapCell(pos); } (:195-201).
class GrowPlantTweener
    : public spd::game::com::watabou::noosa::tweeners::ScaleTweener {
public:
	GrowPlantTweener(TerrainFeaturesTilemap* tilemap, const spd::Ref<Image>& plant,
	                 int pos)
	    : ScaleTweener(plant.get(), spd::game::com::watabou::utils::PointF(1, 1),
	                   0.2f),
	      tilemap_(tilemap),
	      plant_(plant),
	      pos_(pos) {}

protected:
	void onComplete() override {
		// Java: plant.killAndErase();
		plant_->killAndErase();
		// The group dropped its reference in killAndErase(); release Java's
		// captured field too, so the image is freed at the same point Java's
		// erased anonymous class makes it collectable.
		plant_ = nullptr;
		// Java: killAndErase(); -- omitted. Tweener::update() kills this right
		// after onComplete() returns, and erasing it here would drop the
		// group's last reference while its own update() is still on the stack
		// (the FallTweener rule in sprites/MobSprite.cpp).
		// Java: updateMapCell(pos);
		tilemap_->updateMapCell(pos_);
	}

private:
	// Non-owning, like Gizmo::parent: the terrain group owns both the tilemap
	// and this tweener, so the tilemap outlives the animation (Java's anonymous
	// class keeps its outer instance alive through the reference).
	TerrainFeaturesTilemap* tilemap_;
	// Java's captured `plant` (the anonymous class field): keeps the killed
	// image alive until the tweener itself is released.
	spd::Ref<Image> plant_;
	int pos_;
};

}  // namespace

// Java: private static TerrainFeaturesTilemap instance;
TerrainFeaturesTilemap* TerrainFeaturesTilemap::instance = nullptr;

// Java: public TerrainFeaturesTilemap( SparseArray<Plant> plants,
//                                     SparseArray<Trap> traps ) (:43-54)
TerrainFeaturesTilemap::TerrainFeaturesTilemap(PlantMap* plants, TrapMap* traps)
    : DungeonTilemap(featureAtlas()), plants_(plants), traps_(traps) {
	// Java: if (Dungeon.level != null) map(Dungeon.level.map, Dungeon.level.width());
	if (Dungeon::level != nullptr) {
		const std::vector<int> cells(Dungeon::level->map.begin(),
		                            Dungeon::level->map.end());
		map(cells, Dungeon::level->width());
	}

	// Java: instance = this;
	instance = this;
}

// Port addition, see the header.
TerrainFeaturesTilemap::~TerrainFeaturesTilemap() {
	if (instance == this) instance = nullptr;
}

// Java indexes map[] unchecked (AIOOBE at the map edge). The port's map_ is a
// std::vector, so mapAt() asserts and reads as -1 out of range.
int TerrainFeaturesTilemap::mapAt(int pos) const {
	SPD_ASSERT(pos >= 0 && static_cast<size_t>(pos) < map_.size(),
	           "TerrainFeaturesTilemap: map index out of range");
	if (pos < 0 || static_cast<size_t>(pos) >= map_.size()) return -1;
	return map_[static_cast<size_t>(pos)];
}

// Java: @Override protected int getTileVisual( int pos, int tile,
//                                              boolean flat ) (:56-148)
int TerrainFeaturesTilemap::getTileVisual(int pos, int tile, bool flat) {
	(void)flat;

	// Java: if (traps.get(pos) != null) { Trap trap = traps.get(pos); ... }
	// The arrays are null on the static-icon instance; Java would NPE.
	if (traps_ != nullptr) {
		const spd::Ref<levels::traps::Trap> trap = traps_->get(pos);
		if (trap != nullptr) {
			if (!trap->visible) {
				return -1;
			}
			return (trap->active ? trap->color : levels::traps::Trap::BLACK) +
			       trap->shape * 16;
		}
	}

	// Java: if (plants.get(pos) != null)
	//           return plants.get(pos).image + 7*16;
	if (plants_ != nullptr) {
		const spd::Ref<plants::Plant> plant = plants_->get(pos);
		if (plant != nullptr) return plant->image + 7 * 16;
	}

	// Java: int stage = (Dungeon.depth-1)/5;
	//       if (Dungeon.depth == 21 && Dungeon.level instanceof LastShopLevel) stage--;
	//       stage = Math.min(stage, 4);
	int stage = (Dungeon::depth - 1) / 5;
	if (Dungeon::depth == 21 && Dungeon::level != nullptr &&
	    std::strcmp(Dungeon::level->javaClassName(), kLastShopLevelName) == 0) {
		stage--;
	}
	stage = std::min<int32_t>(stage, 4);

	if (tile == Terrain::HIGH_GRASS) {
		if (DungeonTileSheet::getVisualWithAlts(
		        DungeonTileSheet::RAISED_HIGH_GRASS,
		        pos) == DungeonTileSheet::RAISED_HIGH_GRASS_ALT) {
			return 128 + 16 * stage + 1;
		}
		return 128 + 16 * stage;
	} else if (tile == Terrain::FURROWED_GRASS) {
		if (DungeonTileSheet::getVisualWithAlts(
		        DungeonTileSheet::RAISED_FURROWED_GRASS,
		        pos) == DungeonTileSheet::RAISED_FURROWED_ALT) {
			return 130 + 16 * stage + 1;
		}
		return 130 + 16 * stage;
	} else if (tile == Terrain::GRASS) {
		if (DungeonTileSheet::getVisualWithAlts(DungeonTileSheet::GRASS, pos) ==
		    DungeonTileSheet::GRASS_ALT) {
			return 132 + 16 * stage + 1;
		}
		return 132 + 16 * stage;
	} else if (tile == Terrain::BARRICADE) {
		return 134 + 16 * stage;
	} else if (tile == Terrain::ALCHEMY) {
		return 135 + 16 * stage;
	} else if (tile == Terrain::STATUE || tile == Terrain::STATUE_SP) {
		return 136 + 16 * stage;
	} else if (tile == Terrain::REGION_DECO) {
		return 137 + 16 * stage;
	} else if (tile == Terrain::REGION_DECO_ALT) {
		return 138 + 16 * stage;
	} else if (DungeonTileSheet::doorTile(tile) && wall(pos - 1) &&
	           wall(pos + 1)) {
		if (tile == Terrain::DOOR) {
			return 139 + 16 * stage;
		} else if (tile == Terrain::LOCKED_DOOR ||
		           tile == Terrain::HERO_LKD_DR) {
			return 140 + 16 * stage;
		} else if (tile == Terrain::CRYSTAL_DOOR) {
			return 141 + 16 * stage;
		} else {
			return -1;
		}
	} else if (tile == Terrain::EMBERS) {
		if (DungeonTileSheet::getVisualWithAlts(DungeonTileSheet::EMBERS,
		                                       pos) ==
		    DungeonTileSheet::EMBERS_ALT) {
			return 208 + 1;
		}
		return 208;
	} else if (tile == Terrain::MINE_CRYSTAL) {
		const int vis = DungeonTileSheet::getVisualWithAlts(
		    DungeonTileSheet::RAISED_MINE_CRYSTAL_BLUE_1, pos);
		if (vis == DungeonTileSheet::RAISED_MINE_CRYSTAL_RED_2) {
			return 210 + 5;
		} else if (vis == DungeonTileSheet::RAISED_MINE_CRYSTAL_RED_1) {
			return 210 + 4;
		} else if (vis == DungeonTileSheet::RAISED_MINE_CRYSTAL_GREEN_2) {
			return 210 + 3;
		} else if (vis == DungeonTileSheet::RAISED_MINE_CRYSTAL_GREEN_1) {
			return 210 + 2;
		} else if (vis == DungeonTileSheet::RAISED_MINE_CRYSTAL_BLUE_2) {
			return 210 + 1;
		} else {
			return 210 + 0;
		}
	} else if (tile == Terrain::MINE_BOULDER) {
		const int vis = DungeonTileSheet::getVisualWithAlts(
		    DungeonTileSheet::RAISED_MINE_BOULDER, pos);
		if (vis == DungeonTileSheet::RAISED_MINE_BOULDER_ALT_2) {
			return 216 + 2;
		} else if (vis == DungeonTileSheet::RAISED_MINE_BOULDER_ALT) {
			return 216 + 1;
		} else {
			return 216;
		}
	}

	return -1;
}

// Java: private boolean wall( int cell ) (:150-152)
bool TerrainFeaturesTilemap::wall(int cell) {
	return DungeonTileSheet::wallStitcheable(mapAt(cell));
}

// Java: public static Image getTrapVisual( Trap trap ) (:154-163)
spd::Ref<Image> TerrainFeaturesTilemap::getTrapVisual(
    levels::traps::Trap& trap) {
	if (instance == nullptr) instance = new TerrainFeaturesTilemap(nullptr, nullptr);

	return frameImage(
	    instance->texture, instance->tileset,
	    (trap.active ? trap.color : levels::traps::Trap::BLACK) +
	        trap.shape * 16);
}

// Java: public static Image getPlantVisual( Plant plant ) (:165-174)
spd::Ref<Image> TerrainFeaturesTilemap::getPlantVisual(plants::Plant& plant) {
	if (instance == nullptr) instance = new TerrainFeaturesTilemap(nullptr, nullptr);

	return frameImage(instance->texture, instance->tileset,
	                  plant.image + 7 * 16);
}

// Java: public static Image tile( int pos, int tile ) (:176-183)
spd::Ref<Image> TerrainFeaturesTilemap::tile(int pos, int tile) {
	// Java would NPE on a null instance; the port asserts and returns null.
	SPD_ASSERT(instance != nullptr, "TerrainFeaturesTilemap::tile: no instance");
	if (instance == nullptr) return nullptr;

	return frameImage(instance->texture, instance->tileset,
	                  instance->getTileVisual(pos, tile, true));
}

// Java: public void growPlant( final int pos ) (:185-202)
void TerrainFeaturesTilemap::growPlant(int pos) {
	const spd::Ref<Image> plant = tile(pos, mapAt(pos));
	if (plant == nullptr) return;

	// Java: plant.origin.set( 8, 12 ); plant.scale.set( 0 );
	plant->origin.set(8, 12);
	plant->scale.set(0);
	// Java: plant.point( DungeonTilemap.tileToWorld( pos ) );
	watabou::utils::PointF world = DungeonTilemap::tileToWorld(pos);
	plant->point(world);

	// Java adds to `parent` unconditionally and would NPE on null. Guard: with
	// no scene there is nowhere to animate, so the callback's lasting effect
	// (the map update) is applied directly.
	if (parent == nullptr) {
		if (mapWidth > 0) updateMapCell(pos);
		return;
	}

	// Java: parent.add( plant );
	parent->add(plant);
	// Java: parent.add( new ScaleTweener( plant, new PointF(1, 1), 0.2f ){
	//   onComplete(){ plant.killAndErase(); killAndErase(); updateMapCell(pos); }
	// } );
	parent->add(spd::makeRef<GrowPlantTweener>(this, plant, pos));
}

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
