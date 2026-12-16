// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.tiles.custom.Carpet (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/tiles/custom/
//   Carpet.java (152 lines)
//
// WHAT THIS IS: the saveable custom tilemap that paints the dwarven city's
// carpet, including the per-tile overrides that put statues, pedestals and the
// entrance on it. The override bookkeeping (all three overrideTile overloads),
// name()/desc() and the Bundlable keys are ported exactly.
//
// NOT PORTED: the `texture = Assets.Environment.CARPET` asset assignment.
// Assets has no C++ pipeline, so the texture stays null and create() refuses
// loudly before drawing anything -- it never fabricates a texture. The data
// computation in create() is Java's, but it cannot be observed without a
// Tilemap, so it runs only after the texture exists.
//
// SLOT INDICES: SKIP is -1 and the custom city tiles start at 80, Java's exact
// constants (the first 80 tiles are regular carpet and stitching).
#pragma once

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"
#include "game/com/watabou/utils/SparseArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace tiles {
namespace custom {

class Carpet : public CustomTilemap {
public:
	Carpet() = default;

	// Java (:66-68).
	static constexpr int SKIP = -1;
	// Java (:70-78): the first 80 tiles are regular carpet and stitching.
	static constexpr int CITY_STATUE = 80;
	static constexpr int CITY_PEDESTAL = 81;
	static constexpr int CITY_ENTRANCE = 82;
	static constexpr int CITY_STATUE_TR = 83;
	static constexpr int CITY_STATUE_BR = 84;
	static constexpr int CITY_STATUE_TL = 85;
	static constexpr int CITY_STATUE_BL = 86;
	static constexpr int CITY_PEDESTAL_TR = 87;
	static constexpr int CITY_PEDESTAL_TL = 88;

	// Java (:80-84): a tile in carpet coordinates (0,0 is top-left).
	void overrideTile(int x, int y, int override);
	// Java (:86-90): a tile in level coordinates.
	void overrideTile(levels::Level& level, int x, int y, int override);
	// Java (:92-97): a tile by level map index.
	void overrideTile(int tile, levels::Level& level, int override);

	// Java (:99-121). Refuses until the carpet texture exists (see the header
	// note); the tile data itself is Java's formula.
	spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

	// Java (:125-134). nullptr is Java's null for an overridden tile.
	const char* name(int x, int y) override;
	const char* desc(int x, int y) override;

	// Java (:136-151).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;

private:
	// Java (:138-139).
	static constexpr const char* OVERRIDES_KEYS = "overrides_keys";
	static constexpr const char* OVERRIDES_VALUES = "overrides_values";

	// Java (:57): protected SparseArray<Integer> tileOverrides.
	spd::game::com::watabou::utils::SparseArray<int> tileOverrides;

	// Messages.get(this, ...) returns a String; name()/desc() return Java's
	// null or a stable pointer, so the text is cached here.
	mutable spd::String nameText_;
	mutable spd::String descText_;
};

}  // namespace custom
}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
