// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.TerrainFeaturesTilemap
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/tiles/
//   TerrainFeaturesTilemap.java
//
// TerrainFeaturesTilemap is the feature layer above the terrain: traps (their
// colour/shape frame), plants (their image frame), and the raised decor of
// grass, barricades, statues, doors, embers and mining crystals. Its static
// `instance` is what the static tile()/getTrapVisual()/getPlantVisual()
// helpers read (the DungeonTerrainTilemap pattern).
//
// PORT NOTES
//   * Java's constructor reads Assets.Environment.TERRAIN_FEATURES. The port
//     resolves it through Texture::get; without the HAL asset loader a cached
//     256x256 placeholder Bitmap stands in (the real sheet is exactly
//     256x256), so every 16x16 film index stays Java-exact.
//   * Java's `instanceof LastShopLevel` has no RTTI: the level's dotted class
//     name is compared instead (the Dungeon::interfloorTeleportAllowed idiom).
//   * `plants`/`traps` are borrowed from the level and may be null (Java's
//     static-icon path passes null); Java would NPE on a null array but the
//     port skips it, like the DungeonTilemap level null-guards.
//   * Java indexes map[] unchecked and map_ is a std::vector: mapAt() asserts
//     and reads as -1 outside the range, like RaisedTerrainTilemap.
//   * growPlant() runs Java's ScaleTweener grow animation when the tilemap
//     has a parent; with no scene/parent (Java would NPE at parent.add) it
//     applies the map update directly, its documented guard.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/SparseArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace plants {
class Plant;
}
namespace levels {
namespace traps {
class Trap;
}
}

namespace tiles {

class TerrainFeaturesTilemap : public DungeonTilemap {
public:
	// Java: SparseArray<Plant> / SparseArray<Trap>; Level owns the arrays.
	using PlantMap =
	    spd::game::com::watabou::utils::SparseArray<spd::Ref<plants::Plant>>;
	using TrapMap =
	    spd::game::com::watabou::utils::SparseArray<spd::Ref<levels::traps::Trap>>;

	// Java: public TerrainFeaturesTilemap( SparseArray<Plant> plants,
	//                                     SparseArray<Trap> traps )
	TerrainFeaturesTilemap(PlantMap* plants, TrapMap* traps);

	// Port addition: Java has no destructor, but `instance` is a raw pointer
	// and a destroyed tilemap must not leave it dangling.
	~TerrainFeaturesTilemap() override;

	// Java: public static Image getTrapVisual( Trap trap ) (:154-163)
	static spd::Ref<spd::game::com::watabou::noosa::Image> getTrapVisual(
	    levels::traps::Trap& trap);

	// Java: public static Image getPlantVisual( Plant plant ) (:165-174)
	static spd::Ref<spd::game::com::watabou::noosa::Image> getPlantVisual(
	    plants::Plant& plant);

	// Java: public static Image tile( int pos, int tile ) (:176-183)
	static spd::Ref<spd::game::com::watabou::noosa::Image> tile(int pos,
	                                                           int tile);

	// Java: public void growPlant( final int pos ) (:185-202)
	void growPlant(int pos);

protected:
	// Java: @Override protected int getTileVisual( int pos, int tile,
	//                                              boolean flat ) (:56-148)
	int getTileVisual(int pos, int tile, bool flat) override;

private:
	// Java: private boolean wall( int cell ) (:150-152)
	bool wall(int cell);
	// Bounds-checked map_ read; Java indexes the array unchecked.
	int mapAt(int pos) const;

	// Java: private static TerrainFeaturesTilemap instance;
	static TerrainFeaturesTilemap* instance;

	// Java: private SparseArray<Plant> plants; private SparseArray<Trap> traps;
	// Borrowed, like Level's containers (see the header note).
	PlantMap* plants_ = nullptr;
	TrapMap* traps_ = nullptr;
};

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
