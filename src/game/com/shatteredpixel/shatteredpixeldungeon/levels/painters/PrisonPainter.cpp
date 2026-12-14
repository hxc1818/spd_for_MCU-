// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.painters.PrisonPainter
// (SPN v4.0.3). See PrisonPainter.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/PrisonPainter.h"

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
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
		                        "PrisonPainter: map cell %d, map %d", cell,
		                        static_cast<int>(map.size()));
	}
	return map[static_cast<size_t>(cell)];
}

// Java class names for the -fno-rtti instanceof chain (Room.h).
constexpr const char* kSpecialRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.SpecialRoom";
constexpr const char* kFissureRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.FissureRoom";
constexpr const char* kChasmBridgeRoom =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"ChasmBridgeRoom";

}  // namespace

// Java: @Override protected void decorate(Level level, ArrayList<Room> rooms)
// (:36-109)
void PrisonPainter::decorate(Level& level, spd::ArrayList<Room*>& rooms) {
	const int w = level.width();
	const int l = level.length();
	std::vector<int32_t>& map = level.map;

	for (int i = w + 1; i < wrapSub(wrapSub(l, w), 1); i++) {
		if (mapAt(map, i) == Terrain::EMPTY) {
			float c = 0.05f;
			if (mapAt(map, i + 1) == Terrain::WALL &&
			    mapAt(map, i + w) == Terrain::WALL) {
				c += 0.2f;
			}
			if (mapAt(map, i - 1) == Terrain::WALL &&
			    mapAt(map, i + w) == Terrain::WALL) {
				c += 0.2f;
			}
			if (mapAt(map, i + 1) == Terrain::WALL &&
			    mapAt(map, i - w) == Terrain::WALL) {
				c += 0.2f;
			}
			if (mapAt(map, i - 1) == Terrain::WALL &&
			    mapAt(map, i - w) == Terrain::WALL) {
				c += 0.2f;
			}

			if (Random::Float() < c) {
				mapAt(map, i) = Terrain::EMPTY_DECO;
			}
		}
	}

	for (Room* r : rooms) {
		if (r->isInstanceOf(kSpecialRoom)) {
			continue;
		}
		int chance = 15;  // 1/15 by default, some rooms can be more common
		if (r->isInstanceOf(kFissureRoom)) {
			chance = 3;
		} else if (r->isInstanceOf(kChasmBridgeRoom)) {
			chance = 5;
		}

		for (int y = r->bottom - 1; y > r->top; y--) {
			int cell = r->left + 1 + level.width() * y;
			for (int x = r->left + 1; x < r->right; x++) {
				if (mapAt(map, cell) == Terrain::CHASM &&
				    mapAt(map, wrapSub(cell, level.width())) ==
				        Terrain::CHASM) {
					if (Random::Int(chance) == 0) {
						mapAt(map, cell) = Terrain::REGION_DECO_ALT;
					}
				}
				cell++;
			}
		}
	}

	for (int i = 0; i < w; i++) {
		if (mapAt(map, i) == Terrain::WALL &&
		    (mapAt(map, i + w) == Terrain::EMPTY ||
		     mapAt(map, i + w) == Terrain::EMPTY_SP) &&
		    Random::Int(6) == 0) {
			mapAt(map, i) = Terrain::WALL_DECO;
		}
	}

	for (int i = w; i < wrapSub(l, w); i++) {
		if (mapAt(map, i) == Terrain::WALL &&
		    mapAt(map, i - w) == Terrain::WALL &&
		    (mapAt(map, i + w) == Terrain::EMPTY ||
		     mapAt(map, i + w) == Terrain::EMPTY_SP) &&
		    Random::Int(3) == 0) {
			mapAt(map, i) = Terrain::WALL_DECO;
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
