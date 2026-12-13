// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.mechanics.
// ShadowCaster (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/mechanics/
//   ShadowCaster.java (165 lines)
//
// WHAT THIS IS: the recursive-shadowcasting field of view. castShadow()
// clears the output, marks the source cell, then scans the eight octants
// (clockwise, with x/y/x=y mirroring). scanOctant() walks rows outward,
// narrowing the slope window whenever a blocking cell starts or ends a run,
// and recurses one row deeper at each new blocking run. All of it is
// integer/double arithmetic with Java's exact rounding (Math.round is
// floor(x+0.5), see compat/java_math.h); do not "simplify" the slopes.
//
// REPRESENTATION
//   * Java boolean[] -> BoolArray, the port-wide choice (BArray.h).
//   * Java's `public static int[][] rounding` becomes rounding(distance):
//     one row at a time, same values. It is computed once, lazily, with the
//     Java static-initialiser formula verbatim:
//         rounding[i][j] = (int)Math.min(j,
//             Math.round(i * Math.cos(Math.asin(j / (i + 0.5)))));
//
// DIVERGENCE (documented, same policy as PathFinder.h's distAt): Java wraps
// the eight octant scans in try/catch(Exception), reports the exception and
// clears the field of view. C++ has no exceptions here, so an out-of-range
// cell sets a failure flag instead; the scans keep running but the flag makes
// castShadow clear the output at the end, exactly like the Java catch. No
// observable state other than the returned array exists, so the final result
// matches. An out-of-range SOURCE cell is outside Java's try and throws in
// both languages (Java: ArrayIndexOutOfBoundsException; port: fatal refusal).
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/watabou/utils/BArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace mechanics {

class ShadowCaster {
public:
	// Java: public static final int MAX_DISTANCE = 20; (:30)
	static constexpr int MAX_DISTANCE = 20;

	// Java: public static int[][] rounding (:34-46). One row per distance;
	// row[0] is unused (0), row[j] for j >= 1 is the Java value.
	static const std::vector<int32_t>& rounding(int distance);

	// Java: public static void castShadow(int x, int y, int w,
	//     boolean[] fieldOfView, boolean[] blocking, int distance) (:48-74)
	static void castShadow(int x, int y, int w,
	                       spd::game::com::watabou::utils::BoolArray& fieldOfView,
	                       const spd::game::com::watabou::utils::BoolArray& blocking,
	                       int distance);

private:
	// Java: private static void scanOctant(int distance, boolean[] fov,
	//     boolean[] blocking, int row, int x, int y, int w, double lSlope,
	//     double rSlope, int mX, int mY, boolean mXY) (:78-164)
	static void scanOctant(int distance,
	                       spd::game::com::watabou::utils::BoolArray& fov,
	                       const spd::game::com::watabou::utils::BoolArray& blocking,
	                       int row, int x, int y, int w, double lSlope,
	                       double rSlope, int mX, int mY, bool mXY,
	                       bool& failed);
};

}  // namespace mechanics
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
