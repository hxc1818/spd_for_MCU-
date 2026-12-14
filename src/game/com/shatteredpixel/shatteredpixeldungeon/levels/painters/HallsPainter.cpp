// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.painters.HallsPainter
// (SPN v4.0.3). See HallsPainter.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/HallsPainter.h"

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace painters {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

// Java int arithmetic wraps; C++ signed overflow is UB.
int32_t wrapSub(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) -
	                            static_cast<uint32_t>(b));
}

// Java int[] access: out of range is ArrayIndexOutOfBoundsException, not UB.
int32_t& mapAt(std::vector<int32_t>& map, int32_t cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "HallsPainter: map cell %d, map %d", cell,
		                        static_cast<int>(map.size()));
	}
	return map[static_cast<size_t>(cell)];
}

// Java: Terrain.flags[terrain] -- int[256], so out of range throws.
int32_t terrainFlags(int32_t terrain) {
	if (terrain < 0 ||
	    static_cast<size_t>(terrain) >= Terrain::flags.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "HallsPainter: terrain %d outside "
		                        "Terrain.flags[256]",
		                        terrain);
	}
	return Terrain::flags[static_cast<size_t>(terrain)];
}

}  // namespace

// Java: @Override protected void decorate(Level level, ArrayList<Room> rooms)
// (:34-75)
void HallsPainter::decorate(Level& level, spd::ArrayList<Room*>& rooms) {
	std::vector<int32_t>& map = level.map;
	const int w = level.width();
	const int l = level.length();

	for (int i = w + 1; i < wrapSub(wrapSub(l, w), 1); i++) {
		if (mapAt(map, i) == Terrain::EMPTY) {
			int count = 0;
			for (const int n : PathFinder::NEIGHBOURS8) {
				if ((terrainFlags(mapAt(map, i + n)) & Terrain::PASSABLE) >
				    0) {
					count++;
				}
			}

			if (Random::Int(80) < count) {
				mapAt(map, i) = Terrain::EMPTY_DECO;
			}

		} else if (mapAt(map, i) == Terrain::WALL &&
		           mapAt(map, i - 1) != Terrain::WALL_DECO &&
		           mapAt(map, i - w) != Terrain::WALL_DECO &&
		           Random::Int(20) == 0) {
			mapAt(map, i) = Terrain::WALL_DECO;

		} else if (mapAt(map, i) == Terrain::REGION_DECO &&
		           Random::Int(2) == 0) {
			mapAt(map, i) = Terrain::REGION_DECO_ALT;
		}
	}

	for (Room* r : rooms) {
		for (Room* n : r->neigbours) {
			if (!r->connected.containsKey(n)) {
				mergeRooms(level, *r, *n, nullptr,
				           Random::Int(3) == 0 ? Terrain::REGION_DECO
				                              : Terrain::CHASM);
			}
		}
	}
}

}  // namespace painters
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
