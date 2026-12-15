// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.tiles.WallOcclusionTilemap
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/tiles/
//   WallOcclusionTilemap.java (113 lines)
//
// WallOcclusionTilemap draws the soft occlusion shadows around walls, doors and
// pits. Each cell's visual is a bit field: a base door/cleared id plus modifiers
// for a wall above and walls left/right (above, below or both).
//
// PORT NOTES
//   * Java's constructor reads Assets.Environment.OCCLUSION_SHADOWS. Assets is
//     unported, so the loaded texture is a constructor parameter, like
//     DungeonWallsTilemap.
//   * Java redeclares `public static final int SIZE = 16` (:30); it is
//     identical to the inherited DungeonTilemap::SIZE, so the port does not
//     redeclare it (that would shadow the base constant).
//   * Level.discoverable/pit are read with the FogOfWar bounds policy: an
//     out-of-range read (the lazily allocated array can be empty) is false
//     instead of Java's NPE/AIOOBE.
//   * map[] reads go through mapAt(), which asserts and reads as -1 out of
//     range (Java indexes unchecked).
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

class WallOcclusionTilemap : public DungeonTilemap {
public:
	// Java: public WallOcclusionTilemap() (:49-52) -- see the texture note.
	explicit WallOcclusionTilemap(
	    const spd::Ref<spd::game::com::watabou::noosa::Texture>& tex);

protected:
	// Java: protected int getTileVisual(int pos, int tile, boolean flat)
	// (:54-125). Java ignores `flat` here.
	int getTileVisual(int pos, int tile, bool flat) override;

private:
	// Java's private id constants (:33-47). Kept private exactly like Java;
	// the values are the shadow atlas layout and are load-bearing.
	// direct values
	static constexpr int CLEARED = 0;
	static constexpr int EMPTY = 0;
	static constexpr int DOOR_VERT = 6;   // per-region variants in each row down
	static constexpr int DOOR_HORIZ = 7;  // per-region variants in each row down

	// modifiers, added together to form tile
	static constexpr int WALL_ABOVE = 40;
	static constexpr int WALL_LEFT_BELOW = 1;
	static constexpr int WALL_LEFT = 2;
	static constexpr int WALL_LEFT_ABOVE = 3;
	static constexpr int WALL_LEFT_BOTH = 4;  // both above and below
	static constexpr int WALL_RIGHT_BELOW = 8;
	static constexpr int WALL_RIGHT = 16;
	static constexpr int WALL_RIGHT_ABOVE = 24;
	static constexpr int WALL_RIGHT_BOTH = 32;  // both above and below

	// Java: private boolean wall(int cell) (:127-129)
	bool wall(int cell);
	// Java: private boolean door(int cell) (:131-133). Unused in Java too
	// (getTileVisual tests the tile, not the neighbour); kept for a faithful
	// diff.
	[[maybe_unused]] bool door(int cell);

	// Bounds-checked map_ read; Java indexes the array unchecked.
	int mapAt(int pos) const;
	// Level.discoverable[pos] / Level.pit[pos] with the bounds policy above.
	bool discoverableAt(int pos) const;
	bool pitAt(int pos) const;
};

}  // namespace tiles
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
