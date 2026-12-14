// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.Patch
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/Patch.java
//   (144 lines)
//
// WHAT THIS IS: the random boolean-patch generator used by the level painters
// (RegularPainter.paintWater/paintGrass). It seeds a boolean array at a given
// fill rate, runs `clustering` 3x3 majority-filter passes, and optionally
// forces the final true-count back to the requested rate by growing/shrinking
// patches from random interior cells.
//
// DETERMINISM: the number and order of Random draws is part of level
// generation -- every seeded cell is one Float() draw, and the force-fill loop
// draws two Int()s per attempt. The loops are copied exactly (including the
// do/while that can leave `cell` on a non-matching cell after length/10 tries).
//
// Java boolean[] -> BoolArray (std::vector<uint8_t>), the port-wide choice.
#pragma once

#include <cstdint>

#include "game/com/watabou/utils/BArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

class Patch {
public:
	// Java: public static boolean[] generate(int w, int h, float fill,
	//                                        int clustering, boolean forceFillRate)
	// (:42-143)
	static spd::game::com::watabou::utils::BoolArray generate(
		int w, int h, float fill, int clustering, bool forceFillRate);
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
