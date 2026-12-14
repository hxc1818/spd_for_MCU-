// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.painters.SewerPainter
// (SPN v4.0.3). See SewerPainter.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/SewerPainter.h"

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace painters {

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
		                        "SewerPainter: map cell %d, map %d", cell,
		                        static_cast<int>(map.size()));
	}
	return map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: @Override protected void decorate(Level level, ArrayList<Room> rooms)
// (:33-73)
void SewerPainter::decorate(Level& level, spd::ArrayList<Room*>& rooms) {
	(void)rooms;

	std::vector<int32_t>& map = level.map;
	const int w = level.width();
	const int l = level.length();

	for (int i = 0; i < w; i++) {
		if (mapAt(map, i) == Terrain::WALL &&
		    mapAt(map, i + w) == Terrain::WATER && Random::Int(4) == 0) {
			mapAt(map, i) = Terrain::WALL_DECO;
		}
	}

	for (int i = w; i < wrapSub(l, w); i++) {
		if (mapAt(map, i) == Terrain::WALL &&
		    mapAt(map, i - w) == Terrain::WALL &&
		    mapAt(map, i + w) == Terrain::WATER && Random::Int(2) == 0) {
			mapAt(map, i) = Terrain::WALL_DECO;
		}
	}

	for (int i = w + 1; i < wrapSub(wrapSub(l, w), 1); i++) {
		if (mapAt(map, i) == Terrain::EMPTY) {
			const int count =
				(mapAt(map, i + 1) == Terrain::WALL ? 1 : 0) +
				(mapAt(map, i - 1) == Terrain::WALL ? 1 : 0) +
				(mapAt(map, i + w) == Terrain::WALL ? 1 : 0) +
				(mapAt(map, i - w) == Terrain::WALL ? 1 : 0);

			if (Random::Int(16) < count * count) {
				mapAt(map, i) = Terrain::EMPTY_DECO;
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
