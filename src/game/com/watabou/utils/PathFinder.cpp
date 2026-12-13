// SPD C++17 port -- com.watabou.utils.PathFinder (SPN v4.0.3).
// PathFinder.h carries the tie-break and boundary rationale; this file is
// the body, kept in Java declaration order with Java line numbers cited, so
// it can be reviewed against PathFinder.java side by side.
//
// Reading convention used below: `distance` and `queue` are often shadowed
// by raw pointers to the static arrays' storage (`int32_t* distance = ...`).
// The arrays are only ever resized in setMapSize, so the pointers stay valid
// for the whole call, and every `distance[n]` / `queue[tail++]` expression
// then reads exactly as it does in Java. Cells the floods visit are always
// bounds-checked first (Java checks them too, :236/:274/:320/:370/:404); the
// descents' unchecked reads go through distAt() instead (see the header).
#include "game/com/watabou/utils/PathFinder.h"

#include "compat/compat.h"

#include <algorithm>
#include <cstdint>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

std::vector<int32_t> PathFinder::distance;
std::vector<int32_t> PathFinder::queue;
BoolArray PathFinder::goals;
BoolArray PathFinder::queued;
int PathFinder::size = 0;
int PathFinder::width = 0;
std::vector<int32_t> PathFinder::dir;
std::vector<int32_t> PathFinder::dirLR;
std::vector<int32_t> PathFinder::NEIGHBOURS4;
std::vector<int32_t> PathFinder::NEIGHBOURS8;
std::vector<int32_t> PathFinder::NEIGHBOURS9;
std::vector<int32_t> PathFinder::CIRCLE4;
std::vector<int32_t> PathFinder::CIRCLE8;

namespace {

constexpr int32_t kMaxValue = INT32_MAX;  // Java: Integer.MAX_VALUE

}  // namespace

// --- input validation -------------------------------------------------------
//
// Java reaches these conditions lazily: an out-of-range cell index or a
// short passable/goals array throws ArrayIndexOutOfBoundsException on the
// first bad access. The port has no exceptions, so the same conditions are
// checked up front and reported fatally (compat.h policy: an uncaught Java
// exception is a port bug, not a recoverable state). For every valid input
// the two behaviours are identical, because valid input never trips either.

void PathFinder::checkPos(int pos, const char* what) {
	if (pos < 0 || pos >= size) {
		throwJavaException("ArrayIndexOutOfBoundsException",
		                   "%s: index %d, map size %d", what, pos, size);
	}
}

void PathFinder::checkLevelArray(const BoolArray& a, const char* what) {
	if (a.size() < static_cast<size_t>(size)) {
		throwJavaException("ArrayIndexOutOfBoundsException",
		                   "%s: length %d, map size %d",
		                   what, static_cast<int>(a.size()), size);
	}
}

int32_t PathFinder::distAt(int32_t n) {
	int32_t* distance = PathFinder::distance.data();
	return (n >= 0 && n < size) ? distance[n] : kMaxValue;
}

// --- public API -------------------------------------------------------------

void PathFinder::setMapSize(int width, int height) {
	// Java: new int[negative] throws NegativeArraySizeException; zero is
	// legal and yields empty scratch arrays.
	if (width < 0 || height < 0) {
		throwJavaException("NegativeArraySizeException",
		                   "setMapSize(%d, %d)", width, height);
	}

	PathFinder::width = width;
	size = width * height;

	distance.assign(static_cast<size_t>(size), 0);
	goals.assign(static_cast<size_t>(size), 0);
	queue.assign(static_cast<size_t>(size), 0);
	queued.assign(static_cast<size_t>(size), 0);

	// Java keeps a `maxVal` scratch filled with Integer.MAX_VALUE (:63-64)
	// and arraycopies it over `distance` at the top of every build (:210,
	// :250, :290, :336, :384). The builds below std::fill INT32_MAX
	// directly: the same O(size) reset per call, without the second buffer.

	dir = { -1, +1, -width, +width, -width - 1, -width + 1, +width - 1, +width + 1 };
	dirLR = { -1 - width, -1, -1 + width, -width, +width, +1 - width, +1, +1 + width };

	NEIGHBOURS4 = { -width, -1, +1, +width };
	NEIGHBOURS8 = { -width - 1, -width, -width + 1, -1, +1, +width - 1, +width, +width + 1 };
	NEIGHBOURS9 = { -width - 1, -width, -width + 1, -1, 0, +1, +width - 1, +width, +width + 1 };

	CIRCLE4 = { -width, +1, +width, -1 };
	CIRCLE8 = { -width - 1, -width, -width + 1, +1, +width + 1, +width, +width - 1, -1 };
}

bool PathFinder::find(int from, int to, const BoolArray& passable, Path& out) {
	checkPos(from, "find from");
	checkPos(to, "find to");
	checkLevelArray(passable, "find passable");

	out.clear();  // Java hands back a fresh Path; on failure there is none

	if (!buildDistanceMap(from, to, passable)) {
		return false;
	}

	int s = from;

	// From the starting position we are moving downwards,
	// until we reach the ending point (:88-104)
	do {
		int minD = distAt(s);
		int mins = s;

		for (size_t i = 0; i < dir.size(); i++) {

			int n = s + dir[i];

			int thisD = distAt(n);
			if (thisD < minD) {
				minD = thisD;
				mins = n;
			}
		}
		s = mins;
		out.add(s);
	} while (s != to);

	return true;
}

int PathFinder::getStep(int from, int to, const BoolArray& passable) {
	checkPos(from, "getStep from");
	checkPos(to, "getStep to");
	checkLevelArray(passable, "getStep passable");

	if (!buildDistanceMap(from, to, passable)) {
		return -1;
	}

	// From the starting position we are making one step downwards (:115-127)
	int minD = distAt(from);
	int best = from;

	for (size_t i = 0; i < dir.size(); i++) {

		int step = from + dir[i];

		int stepD = distAt(step);
		if (stepD < minD) {
			minD = stepD;
			best = step;
		}
	}

	return best;
}

int PathFinder::getStepBack(int cur, int from, int lookahead, BoolArray& passable,
                            bool canApproachFromPos) {
	checkPos(cur, "getStepBack cur");
	checkPos(from, "getStepBack from");
	checkLevelArray(passable, "getStepBack passable");

	int d = buildEscapeDistanceMap(cur, from, lookahead, passable);
	if (d == 0) return -1;

	int32_t* distance = PathFinder::distance.data();
	int32_t* queue = PathFinder::queue.data();

	if (!canApproachFromPos) {
		// We can't approach the position we are retreating from
		// re-calculate based on this, and reduce the target distance if
		// need-be (:137-175)
		int head = 0;
		int tail = 0;

		int newD = distAt(cur);
		BArray::setFalse(queued);

		queue[tail++] = cur;
		queued[cur] = 1;

		while (head < tail) {
			int step = queue[head++];

			if (distance[step] > newD) {
				newD = distance[step];
			}

			int start = (step % width == 0 ? 3 : 0);
			int end = ((step + 1) % width == 0 ? 3 : 0);
			for (int i = start; i < static_cast<int>(dirLR.size()) - end; i++) {

				int n = step + dirLR[i];
				if (n >= 0 && n < size && passable[n]) {
					if (distance[n] < distance[cur]) {
						passable[n] = 0;
					} else if (distance[n] >= distance[step] && !queued[n]) {
						// Add to queue
						queue[tail++] = n;
						queued[n] = 1;
					}
				}
			}

		}

		d = std::min(newD, d);
	}

	for (int i = 0; i < size; i++) {
		goals[i] = (distance[i] == d) ? 1 : 0;
	}
	if (!buildDistanceMap(cur, goals, passable)) {
		return -1;
	}

	int s = cur;

	// From the starting position we are making one step downwards (:186-199)
	int minD = distAt(s);
	int mins = s;

	for (size_t i = 0; i < dir.size(); i++) {

		int n = s + dir[i];
		int thisD = distAt(n);

		if (thisD < minD) {
			minD = thisD;
			mins = n;
		}
	}

	return mins;
}

// --- private builds ----------------------------------------------------------

bool PathFinder::buildDistanceMap(int from, int to, const BoolArray& passable) {
	// Java :206-208. Checked first: a from==to call must not touch
	// `distance`, so a failed call leaves the previous field in place and
	// callers can observe that.
	if (from == to) {
		return false;
	}

	std::fill(distance.begin(), distance.end(), kMaxValue);  // Java :210

	int32_t* distance = PathFinder::distance.data();
	int32_t* queue = PathFinder::queue.data();

	bool pathFound = false;

	int head = 0;
	int tail = 0;

	// Add to queue
	queue[tail++] = to;
	distance[to] = 0;

	while (head < tail) {

		// Remove from queue
		int step = queue[head++];
		if (step == from) {
			pathFound = true;
			break;
		}
		int nextDistance = distance[step] + 1;

		int start = (step % width == 0 ? 3 : 0);
		int end = ((step + 1) % width == 0 ? 3 : 0);
		for (int i = start; i < static_cast<int>(dirLR.size()) - end; i++) {

			int n = step + dirLR[i];
			if (n == from || (n >= 0 && n < size && passable[n] && distance[n] > nextDistance)) {
				// Add to queue
				//
				// Overflow guard: Java's queue is int[size] and the
				// `n == from` branch above deliberately skips the
				// distance check, so a map where several neighbours of
				// `from` are processed before `from` itself can enqueue
				// `from` repeatedly and Java dies with
				// ArrayIndexOutOfBoundsException. Abort the same way
				// rather than write past the end.
				if (tail >= size) {
					throwJavaException("ArrayIndexOutOfBoundsException",
					                   "buildDistanceMap queue overflow");
				}
				queue[tail++] = n;
				distance[n] = nextDistance;
			}

		}
	}

	return pathFound;
}

void PathFinder::buildDistanceMap(int to, const BoolArray& passable, int limit) {
	checkPos(to, "buildDistanceMap to");
	checkLevelArray(passable, "buildDistanceMap passable");

	std::fill(distance.begin(), distance.end(), kMaxValue);  // Java :250

	int32_t* distance = PathFinder::distance.data();
	int32_t* queue = PathFinder::queue.data();

	int head = 0;
	int tail = 0;

	// Add to queue
	queue[tail++] = to;
	distance[to] = 0;

	while (head < tail) {

		// Remove from queue
		int step = queue[head++];

		int nextDistance = distance[step] + 1;
		if (nextDistance > limit) {
			return;  // Java :265-267
		}

		int start = (step % width == 0 ? 3 : 0);
		int end = ((step + 1) % width == 0 ? 3 : 0);
		for (int i = start; i < static_cast<int>(dirLR.size()) - end; i++) {

			int n = step + dirLR[i];
			if (n >= 0 && n < size && passable[n] && distance[n] > nextDistance) {
				// Add to queue
				queue[tail++] = n;
				distance[n] = nextDistance;
			}

		}
	}
}

bool PathFinder::buildDistanceMap(int from, const BoolArray& to, const BoolArray& passable) {
	if (to[from]) {
		return false;  // Java :286-288
	}

	std::fill(distance.begin(), distance.end(), kMaxValue);  // Java :290

	int32_t* distance = PathFinder::distance.data();
	int32_t* queue = PathFinder::queue.data();

	bool pathFound = false;

	int head = 0;
	int tail = 0;

	// Add to queue
	for (int i = 0; i < size; i++) {
		if (to[i]) {
			queue[tail++] = i;
			distance[i] = 0;
		}
	}

	while (head < tail) {

		// Remove from queue
		int step = queue[head++];
		if (step == from) {
			pathFound = true;
			break;
		}
		int nextDistance = distance[step] + 1;

		int start = (step % width == 0 ? 3 : 0);
		int end = ((step + 1) % width == 0 ? 3 : 0);
		for (int i = start; i < static_cast<int>(dirLR.size()) - end; i++) {

			int n = step + dirLR[i];
			if (n == from || (n >= 0 && n < size && passable[n] && distance[n] > nextDistance)) {
				// Add to queue -- same overflow hazard as the from/to
				// build above (`n == from` skips the distance check).
				if (tail >= size) {
					throwJavaException("ArrayIndexOutOfBoundsException",
					                   "buildDistanceMap queue overflow");
				}
				queue[tail++] = n;
				distance[n] = nextDistance;
			}

		}
	}

	return pathFound;
}

int PathFinder::buildEscapeDistanceMap(int cur, int from, int lookAhead,
                                       const BoolArray& passable) {
	std::fill(distance.begin(), distance.end(), kMaxValue);  // Java :336

	int32_t* distance = PathFinder::distance.data();
	int32_t* queue = PathFinder::queue.data();

	int destDist = INT32_MAX;  // Java :338

	int head = 0;
	int tail = 0;

	// Add to queue
	queue[tail++] = from;
	distance[from] = 0;

	int dist = 0;

	while (head < tail) {

		// Remove from queue
		int step = queue[head++];
		dist = distance[step];

		if (dist > destDist) {
			return destDist;  // Java :355-357
		}

		if (step == cur) {
			// Java :359-361 `destDist = dist + lookAhead`. dist can be any
			// value in [0, size) and lookAhead any int, so the sum can
			// exceed INT32_MAX: Java's int addition wraps (defined
			// behaviour there), signed overflow in C++ is not. Add in
			// uint32_t to reproduce Java's wrap bit-for-bit.
			destDist = static_cast<int32_t>(static_cast<uint32_t>(dist) +
			                                static_cast<uint32_t>(lookAhead));
		}

		int nextDistance = dist + 1;

		int start = (step % width == 0 ? 3 : 0);
		int end = ((step + 1) % width == 0 ? 3 : 0);
		for (int i = start; i < static_cast<int>(dirLR.size()) - end; i++) {

			int n = step + dirLR[i];
			if (n >= 0 && n < size && passable[n] && distance[n] > nextDistance) {
				// Add to queue
				queue[tail++] = n;
				distance[n] = nextDistance;
			}

		}
	}

	return dist;
}

void PathFinder::buildDistanceMap(int to, const BoolArray& passable) {
	checkPos(to, "buildDistanceMap to");
	checkLevelArray(passable, "buildDistanceMap passable");

	std::fill(distance.begin(), distance.end(), kMaxValue);  // Java :384

	int32_t* distance = PathFinder::distance.data();
	int32_t* queue = PathFinder::queue.data();

	int head = 0;
	int tail = 0;

	// Add to queue
	queue[tail++] = to;
	distance[to] = 0;

	while (head < tail) {

		// Remove from queue
		int step = queue[head++];
		int nextDistance = distance[step] + 1;

		int start = (step % width == 0 ? 3 : 0);
		int end = ((step + 1) % width == 0 ? 3 : 0);
		for (int i = start; i < static_cast<int>(dirLR.size()) - end; i++) {

			int n = step + dirLR[i];
			if (n >= 0 && n < size && passable[n] && distance[n] > nextDistance) {
				// Add to queue
				queue[tail++] = n;
				distance[n] = nextDistance;
			}

		}
	}
}

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
