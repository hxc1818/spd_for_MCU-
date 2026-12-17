// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.Patch
// (SPN v4.0.3). See Patch.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Patch.h"

#include <cstdint>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "compat/java_math.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::Random;

namespace {

// Java int arithmetic wraps; C++ signed overflow is UB.
int32_t wrapAdd(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) +
	                            static_cast<uint32_t>(b));
}
int32_t wrapMul(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) *
	                            static_cast<uint32_t>(b));
}

}  // namespace

// Java: public static boolean[] generate( int w, int h, float fill,
//                                         int clustering, boolean forceFillRate )
// (:42-143)
BoolArray Patch::generate(int w, int h, float fill, int clustering,
                          bool forceFillRate) {
	const int32_t length = wrapMul(w, h);

	BoolArray cur(static_cast<size_t>(length), 0);
	BoolArray off(static_cast<size_t>(length), 0);

	// Java: int fillDiff = -Math.round(length * fill);
	int32_t fillDiff = -spd::Math::round(static_cast<float>(length) * fill);

	if (forceFillRate && clustering > 0) {
		fill += (0.5f - fill) * 0.5f;
	}

	for (int32_t i = 0; i < length; i++) {
		off[static_cast<size_t>(i)] = Random::Float() < fill ? 1 : 0;
		if (off[static_cast<size_t>(i)]) fillDiff++;
	}

	for (int32_t i = 0; i < clustering; i++) {
		for (int32_t y = 0; y < h; y++) {
			for (int32_t x = 0; x < w; x++) {
				const int32_t pos = wrapAdd(x, wrapMul(y, w));
				int32_t count = 0;
				int32_t neighbours = 0;

				if (y > 0) {
					if (x > 0) {
						if (off[static_cast<size_t>(pos - w - 1)]) count++;
						neighbours++;
					}
					if (off[static_cast<size_t>(pos - w)]) count++;
					neighbours++;
					if (x < (w - 1)) {
						if (off[static_cast<size_t>(pos - w + 1)]) count++;
						neighbours++;
					}
				}

				if (x > 0) {
					if (off[static_cast<size_t>(pos - 1)]) count++;
					neighbours++;
				}
				if (off[static_cast<size_t>(pos)]) count++;
				neighbours++;
				if (x < (w - 1)) {
					if (off[static_cast<size_t>(pos + 1)]) count++;
					neighbours++;
				}

				if (y < (h - 1)) {
					if (x > 0) {
						if (off[static_cast<size_t>(pos + w - 1)]) count++;
						neighbours++;
					}
					if (off[static_cast<size_t>(pos + w)]) count++;
					neighbours++;
					if (x < (w - 1)) {
						if (off[static_cast<size_t>(pos + w + 1)]) count++;
						neighbours++;
					}
				}

				cur[static_cast<size_t>(pos)] =
					wrapAdd(count, count) >= neighbours ? 1 : 0;
				if (cur[static_cast<size_t>(pos)] !=
				    off[static_cast<size_t>(pos)]) {
					fillDiff += cur[static_cast<size_t>(pos)] ? +1 : -1;
				}
			}
		}

		// Java: boolean[] tmp = cur; cur = off; off = tmp;
		cur.swap(off);
	}

	// even if force fill rate is on, only do this if we have some kind of border
	if (forceFillRate && spd::Math::min(w, h) > 2) {
		// ORDER IS LOAD-BEARING: the loop below mutates off[] and stops once
		// fillDiff reaches 0, so the Java array order decides which
		// neighbours are still updated on the last pass.
		const int32_t neighbours[9] = {-w - 1, -w, -w + 1, -1, 0,
		                               +1,     +w - 1, +w, +w + 1};
		const bool growing = fillDiff < 0;

		while (fillDiff != 0) {
			int32_t cell;
			int32_t tries = 0;

			// random cell, not in the map's borders
			// try length/10 times to find a cell we can grow from, and not
			// start a new patch/hole
			do {
				// Java evaluates the operands left to right; C++ leaves the
				// order of `a + b` unspecified and gcc and clang consume the
				// two RNG draws in different orders. Sequence them.
				const int32_t rx = Random::Int(1, w - 1);
				const int32_t ry = Random::Int(1, h - 1);
				cell = wrapAdd(rx, wrapMul(ry, w));
				tries++;
			} while (off[static_cast<size_t>(cell)] != (growing ? 1 : 0) &&
			         wrapMul(tries, 10) < length);

			for (const int32_t i : neighbours) {
				const size_t at = static_cast<size_t>(wrapAdd(cell, i));
				if (fillDiff != 0 && off[at] != (growing ? 1 : 0)) {
					off[at] = growing ? 1 : 0;
					fillDiff += growing ? +1 : -1;
				}
			}
		}
	}

	return off;
}

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
