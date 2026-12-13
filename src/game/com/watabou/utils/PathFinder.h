// SPD C++17 port -- com.watabou.utils.PathFinder (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/utils/PathFinder.java
//
// WHAT THIS IS: not a weighted graph search. A breadth-first flood over an
// 8-connected grid that writes *step counts* into the public `distance`
// array, then a descent that repeatedly steps to the neighbour with the
// smallest value. The queue is a plain FIFO (int[] + head/tail, :33), so
// enqueue order is the BFS wave order and is observable through the results.
//
// TIE-BREAKING, the load-bearing part (Graph.java:79 has the same rule):
//   - Every descent uses STRICT `<` over `dir` (find :97, getStep :123,
//     getStepBack :195), so among equal minima the FIRST neighbour in `dir`
//     order wins: {-1, +1, -width, +width, -width-1, -width+1, +width-1,
//     +width+1} (:66). Not row-major, not clockwise: do not reorder it and do
//     not turn `<` into `<=`.
//   - Every relaxation uses STRICT `>` (`distance[n] > nextDistance`), so a
//     cell is enqueued only when its value strictly improves. With FIFO
//     order that makes the distance field independent of enqueue order; the
//     *path* is then decided entirely by the `<` rule above.
//   - The floods scan neighbours in `dirLR` order (:67) and skip the three
//     left offsets at column 0 / three right offsets at column width-1
//     (:231-232) so the flood does not wrap across row ends. The descents
//     use `dir` and DO read across row ends - see distAt below. Both are
//     Java behaviour, kept as-is.
//
// BOUNDARIES: unreachable cells hold INT32_MAX, Java's Integer.MAX_VALUE
// (maxVal, :63-64). The `<`/`>` comparisons against that sentinel are
// load-bearing; do not "improve" it to -1. Java's descents index
// distance[n] unchecked (:96, :123, :193) and throw
// ArrayIndexOutOfBoundsException at the map edge; the port's distAt() reads
// out-of-range as INT32_MAX ("no such cell"). That is the one behavioural
// deviation, and it only fires where the original crashes.
#pragma once

#include <cstdint>
#include <vector>

#include "compat/java_linkedlist.h"
#include "game/com/watabou/utils/BArray.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class PathFinder {
public:
	// Java: public static int[] distance; (:29)
	//
	// PUBLIC and mutable, exactly like Java: call sites read it directly
	// (Challenge.java:122-123 scans it for Integer.MAX_VALUE) and one clones
	// it (Challenge.java:114), so it stays a plain addressable array, not an
	// accessor. Scratch contents survive a failed call (Java only resets the
	// array inside a build that actually runs), which callers may observe.
	static std::vector<int32_t> distance;

	// Java: public static class Path extends LinkedList<Integer> {} (:415)
	//
	// A LinkedList, not an ArrayList or the ArrayDeque shim: Hero.java:1880
	// and Mob.java:658/702 removeFirst(), Mob.java:667/675 addFirst(),
	// Hero.java:1850/Mob.java:615 getFirst() - a deque-with-indexing, which
	// is exactly java.util.LinkedList's List+Deque combination.
	//
	// ELEMENT TYPE: Java's Integer, ported as int32_t. No Path call site
	// stores null (every get()/getFirst() result is used as a cell index),
	// so the null-vs-0 distinction is unused and int is exact.
	using Path = spd::LinkedList<int32_t>;

	// Java: public static int[] NEIGHBOURS4/8/9, CIRCLE4/8 (:44-51)
	//
	// Offsets computed from `width` in setMapSize (:69-74) and read directly
	// by dozens of call sites (`pos + PathFinder.NEIGHBOURS8[i]`). The scan
	// order is part of the observable result; CIRCLE4/8 are the clockwise
	// variants (Java's own comment, :48-49).
	static std::vector<int32_t> NEIGHBOURS4;
	static std::vector<int32_t> NEIGHBOURS8;
	static std::vector<int32_t> NEIGHBOURS9;
	static std::vector<int32_t> CIRCLE4;
	static std::vector<int32_t> CIRCLE8;

	// Java: public static void setMapSize( int width, int height ) (:53)
	//
	// Called once per level (Dungeon.java:478). Reallocates the scratch
	// arrays; the only place they are allocated.
	static void setMapSize(int width, int height);

	// Java: public static Path find( int from, int to, boolean[] passable ) (:77)
	//
	// RETURN CONVENTION (same deviation as Graph::buildPath): Java returns
	// `Path` or `null`; the port returns bool. Java's null happens when
	// from == to (:206) or when `to` is unreachable - both leave `out` empty.
	// A successful path is never empty: the do/while (:88-104) adds at least
	// the first step.
	static bool find(int from, int to, const BoolArray& passable, Path& out);

	// Java: public static int getStep( int from, int to, boolean[] passable ) (:109)
	//
	// Returns Java's -1 when there is no path (from == to, or unreachable).
	static int getStep(int from, int to, const BoolArray& passable);

	// Java: public static int getStepBack( int cur, int from, int lookahead,
	//            boolean[] passable, boolean canApproachFromPos ) (:132)
	//
	// MUTATES `passable` (:163 `passable[n] = false;`) when
	// canApproachFromPos is false, so the parameter is a mutable reference,
	// matching Java's non-const array. Dungeon.flee (Dungeon.java:1085-1090)
	// relies on exactly that: it re-calls getStepBack on the same array in a
	// loop and needs each retry to see the previous mutation.
	//
	// Returns Java's -1 when the escape map yields distance 0 (:135) or when
	// no goal cell is reachable (:180-182).
	static int getStepBack(int cur, int from, int lookahead, BoolArray& passable,
	                       bool canApproachFromPos);

	// Java: public static void buildDistanceMap( int to, boolean[] passable ) (:382)
	// Java: public static void buildDistanceMap( int to, boolean[] passable, int limit ) (:248)
	//
	// Overloads, as in Java. The unbounded form never checks a limit; the
	// limited form returns as soon as it would write a distance > limit
	// (:264-267), so cells at exactly `limit` are fully relaxed and cells
	// beyond keep INT32_MAX. They are separate bodies in Java, not one
	// delegating to the other - keep them separate.
	static void buildDistanceMap(int to, const BoolArray& passable);
	static void buildDistanceMap(int to, const BoolArray& passable, int limit);

private:
	// Java: private static boolean buildDistanceMap( int from, int to, boolean[] passable ) (:204)
	// Java: private static boolean buildDistanceMap( int from, boolean[] to, boolean[] passable ) (:284)
	//
	// The same name overloads in Java on the second parameter's type; C++
	// overloads the same way (int vs BoolArray), so the names stay Java's.
	// Both return false when there is nothing to do (from == to, or
	// to[from]), and both break out of the flood as soon as `from` is
	// dequeued - the distance field past `from` is NOT completed, exactly as
	// in Java; the descents only ever read at or below distance[from].
	static bool buildDistanceMap(int from, int to, const BoolArray& passable);
	static bool buildDistanceMap(int from, const BoolArray& to, const BoolArray& passable);

	// Java: private static int buildEscapeDistanceMap( int cur, int from,
	//            int lookAhead, boolean[] passable ) (:334)
	//
	// Floods from `from`; when `cur` is reached, targets distance[cur] +
	// lookAhead and early-returns (:355-356) the moment a farther cell is
	// dequeued. Returns the highest distance reached (0 when `from` has no
	// passable neighbour and `cur` == `from`).
	static int buildEscapeDistanceMap(int cur, int from, int lookAhead,
	                                  const BoolArray& passable);

	// distance[n] where Java indexes unchecked. Out-of-range reads as
	// INT32_MAX instead of throwing (see the file header). Private because
	// it exists only to keep the descent loops total; the floods below do
	// their own explicit `n >= 0 && n < size` checks, exactly like Java.
	static int32_t distAt(int32_t n);

	// Java would throw ArrayIndexOutOfBoundsException on the first
	// out-of-range cell position or on a short passable/goals array; the
	// port reports the same condition fatally instead (compat.h policy:
	// an uncaught Java exception is a port bug, not a recoverable state).
	static void checkPos(int pos, const char* what);
	static void checkLevelArray(const BoolArray& a, const char* what);

	// --- scratch state, allocated once in setMapSize ------------------------
	//
	// Java also keeps `private static int[] maxVal` (:30) purely to be
	// arraycopied over `distance` at the top of every build (:210, :250,
	// :290, :336, :384). The port fills `distance` with INT32_MAX directly:
	// the same O(size) reset per call, one buffer less to keep.
	static std::vector<int32_t> queue;   // Java: private static int[] queue (:33)
	static BoolArray goals;              // Java: private static boolean[] goals (:32)
	static BoolArray queued;             // Java: private static boolean[] queued (:34)

	static int size;    // Java: private static int size (:36)
	static int width;   // Java: private static int width (:37)

	static std::vector<int32_t> dir;    // Java: private static int[] dir (:39)
	static std::vector<int32_t> dirLR;  // Java: private static int[] dirLR (:40)
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
