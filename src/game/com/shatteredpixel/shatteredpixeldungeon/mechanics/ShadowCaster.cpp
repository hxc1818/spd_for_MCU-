// SPD-MCU -- port of ...mechanics.ShadowCaster. See ShadowCaster.h for the
// scope, representation decisions and the one documented divergence.
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ShadowCaster.h"

#include <array>

#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace mechanics {

using spd::game::com::watabou::utils::BArray;
using spd::game::com::watabou::utils::BoolArray;

namespace {

// Java's static initialiser (:35-46), verbatim. Doubles throughout: the
// slopes are double in Java and rounding must match bit for bit.
std::array<std::vector<int32_t>, ShadowCaster::MAX_DISTANCE + 1>
buildRounding() {
	std::array<std::vector<int32_t>, ShadowCaster::MAX_DISTANCE + 1> r;
	for (int i = 1; i <= ShadowCaster::MAX_DISTANCE; i++) {
		r[static_cast<size_t>(i)].assign(static_cast<size_t>(i) + 1, 0);
		for (int j = 1; j <= i; j++) {
			// testing the middle of a cell, so we use i + 0.5
			const double v =
				static_cast<double>(i) *
				spd::Math::cos(spd::Math::asin(
					static_cast<double>(j) / (static_cast<double>(i) + 0.5)));
			r[static_cast<size_t>(i)][static_cast<size_t>(j)] =
				spd::Math::toInt(std::min(
					static_cast<double>(j), static_cast<double>(spd::Math::round(v))));
		}
	}
	return r;
}

}  // namespace

const std::vector<int32_t>& ShadowCaster::rounding(int distance) {
	static const std::array<std::vector<int32_t>, MAX_DISTANCE + 1> table =
		buildRounding();
	if (distance < 0 || distance > MAX_DISTANCE) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"ShadowCaster::rounding(%d): Java's rounding table has %d rows",
			distance, MAX_DISTANCE + 1);
	}
	return table[static_cast<size_t>(distance)];
}

// Java (:48-74).
void ShadowCaster::castShadow(int x, int y, int w, BoolArray& fieldOfView,
                              const BoolArray& blocking, int distance) {
	if (distance >= MAX_DISTANCE) {
		distance = MAX_DISTANCE;
	}

	BArray::setFalse(fieldOfView);

	const int source = y * w + x;
	if (source < 0 || source >= static_cast<int>(fieldOfView.size())) {
		// Outside Java's try block: both languages fail here.
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"ShadowCaster::castShadow: source cell %d is outside the map (%d)",
			source, static_cast<int>(fieldOfView.size()));
	}
	// set source cell to true
	fieldOfView[static_cast<size_t>(source)] = 1;

	// scans octants, clockwise
	bool failed = false;
	scanOctant(distance, fieldOfView, blocking, 1, x, y, w, 0.0, 1.0, +1, -1,
	           false, failed);
	scanOctant(distance, fieldOfView, blocking, 1, x, y, w, 0.0, 1.0, -1, +1,
	           true, failed);
	scanOctant(distance, fieldOfView, blocking, 1, x, y, w, 0.0, 1.0, +1, +1,
	           true, failed);
	scanOctant(distance, fieldOfView, blocking, 1, x, y, w, 0.0, 1.0, +1, +1,
	           false, failed);
	scanOctant(distance, fieldOfView, blocking, 1, x, y, w, 0.0, 1.0, -1, +1,
	           false, failed);
	scanOctant(distance, fieldOfView, blocking, 1, x, y, w, 0.0, 1.0, +1, -1,
	           true, failed);
	scanOctant(distance, fieldOfView, blocking, 1, x, y, w, 0.0, 1.0, -1, -1,
	           true, failed);
	scanOctant(distance, fieldOfView, blocking, 1, x, y, w, 0.0, 1.0, -1, -1,
	           false, failed);

	if (failed) {
		// Java: catch (Exception e) { reportException(e); setFalse(fov); }
		spd::javaLog(
			"ShadowCaster::castShadow: out-of-range cell while scanning; "
			"clearing field of view (Java caught the exception)");
		BArray::setFalse(fieldOfView);
	}
}

// Java (:78-164). `failed` is the port's catch block, see the header.
void ShadowCaster::scanOctant(int distance, BoolArray& fov,
                             const BoolArray& blocking, int row, int x, int y,
                             int w, double lSlope, double rSlope, int mX, int mY,
                             bool mXY, bool& failed) {
	bool inBlocking = false;
	int start, end;
	int col;

	const std::vector<int32_t>& roundingAtDistBase = rounding(distance);
	std::vector<int32_t> roundingAtDistCopy;
	const std::vector<int32_t>* roundingAtDist;
	if (distance == 2) {
		// at a visibility distance of 2 we fill in the corners of vision
		roundingAtDistCopy = roundingAtDistBase;
		if (roundingAtDistCopy.size() > 2) {
			roundingAtDistCopy[2] = 2;
		}
		roundingAtDist = &roundingAtDistCopy;
	} else {
		roundingAtDist = &roundingAtDistBase;
	}

	// calculations are offset by 0.5 because FOV is coming from the center of
	// the source cell

	// for each row, starting with the current one
	for (; row <= distance; row++) {
		if (failed) {
			return;
		}
		if (roundingAtDist->size() <= static_cast<size_t>(row)) {
			failed = true;
			return;
		}

		// if we have negative space to traverse, just quit.
		if (rSlope < lSlope) return;

		// we offset by slightly less than 0.5 to account for slopes just
		// touching a cell
		if (lSlope == 0) {
			start = 0;
		} else {
			start = spd::Math::toInt(
				spd::Math::floor((row - 0.5) * lSlope + 0.499));
		}

		if (rSlope == 1) {
			end = (*roundingAtDist)[static_cast<size_t>(row)];
		} else {
			end = spd::Math::min(
				(*roundingAtDist)[static_cast<size_t>(row)],
				spd::Math::toInt(
					spd::Math::ceil((row + 0.5) * rSlope - 0.499)));
		}

		// coordinates of source
		int cell = x + y * w;

		// plus coordinates of current cell (including mirroring in x, y, and
		// x=y)
		if (mXY) {
			cell += mX * start * w + mY * row;
		} else {
			cell += mX * start + mY * row * w;
		}

		// for each column in this row, which
		for (col = start; col <= end; col++) {
			if (cell < 0 || cell >= static_cast<int>(fov.size()) ||
			    cell >= static_cast<int>(blocking.size())) {
				failed = true;
				return;
			}

			// handles the error case of the slope value at the end of a cell
			// being 1 farther along then at the beginning of the cell, and
			// that earlier cell is vision blocking
			if (col == end && inBlocking &&
			    spd::Math::toInt(spd::Math::ceil((row - 0.5) * rSlope - 0.499)) !=
			        end) {
				break;
			}

			fov[static_cast<size_t>(cell)] = 1;

			if (blocking[static_cast<size_t>(cell)]) {
				if (!inBlocking) {
					inBlocking = true;

					// start a new scan, 1 row deeper, ending at the left side
					// of current cell
					if (col != start) {
						scanOctant(distance, fov, blocking, row + 1, x, y, w,
						           lSlope,
						           // change in x over change in y
						           (col - 0.5) / (row + 0.5), mX, mY, mXY,
						           failed);
						if (failed) {
							return;
						}
					}
				}

			} else {
				if (inBlocking) {
					inBlocking = false;

					// restrict current scan to the left side of current cell
					// for future rows

					// change in x over change in y
					lSlope = (col - 0.5) / (row - 0.5);
				}
			}

			if (!mXY) {
				cell += mX;
			} else {
				cell += mX * w;
			}
		}

		// if the row ends in a blocking cell, this scan is finished.
		if (inBlocking) return;
	}
}

}  // namespace mechanics
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
