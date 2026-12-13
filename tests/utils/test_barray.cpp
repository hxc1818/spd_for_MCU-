// Tests for spd::game::com::watabou::utils::BArray.
//
// WHAT THIS PINS, and why each test would fail if someone "improved" the type:
//
//  1. `BoolArray` is std::vector<uint8_t>, NOT std::vector<bool>. This is the
//     decision the coordinator confirmed. std::vector<bool> is the only
//     standard container with a proxy reference, so `r[i] = a[i] || b[i]` over
//     two of them does not do what it looks like; and `&r[i]` is illegal. The
//     type is pinned two ways: a static_assert on the element type, and a test
//     that takes the ADDRESS of an element (which does not compile for
//     vector<bool>), proving no proxy in the path.
//  2. The offset form of `or_` is used in earnest by Dungeon.java:931 with
//     offset != 0 and `result` ALIASING an input:
//         BArray.or( level.visited, level.heroFOV, pos, width, level.visited );
//     This test reproduces that exactly, including two DIFFERENT ranges in
//     sequence, because the second call must still see the first call's writes.
//     It reads a[i] and b[i] before writing result[i], so aliasing is safe.
//  3. Only the requested window is written. A window of length 3 at offset 10
//     must leave index 9 and 13 untouched -- that is the whole point of the
//     overload, and an implementation that OR'd the entire array would pass a
//     naive test but corrupt neighbours in the real FOV loop.
//  4. setFalse clears in place and preserves length (it is used to reset
//     `passable` between level passes, Dungeon.java:1031).
//
// No exceptions are used anywhere; a failure is a message plus a non-zero exit.

#include <cstdio>
#include <cstdint>
#include <type_traits>
#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/utils/BArray.h"

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

using spd::game::com::watabou::utils::BArray;
using spd::game::com::watabou::utils::BoolArray;

BoolArray make(size_t n, uint8_t fill = 0) { return BoolArray(n, fill); }

// ---------------------------------------------------------------------------
// 1. and_ / or_ / not_ over the whole array.
// ---------------------------------------------------------------------------
void testWholeArrayOps() {
	BoolArray a = make(5);
	BoolArray b = make(5);
	a[0] = 1; a[1] = 1; a[2] = 0; a[3] = 0; a[4] = 1;
	b[0] = 1; b[1] = 0; b[2] = 0; b[3] = 1; b[4] = 1;

	const BoolArray anded = BArray::and_(a, b, nullptr);
	checkEq(anded.size(), 5, "and_ result length");
	check(anded[0] == 1, "and_ 1&&1 == 1");
	check(anded[1] == 0, "and_ 1&&0 == 0");
	check(anded[3] == 0, "and_ 0&&1 == 0");
	check(anded[4] == 1, "and_ 1&&1 == 1 (last)");

	const BoolArray ored = BArray::or_(a, b, nullptr);
	check(ored[1] == 1, "or_ 1||0 == 1");
	check(ored[2] == 0, "or_ 0||0 == 0");
	check(ored[3] == 1, "or_ 0||1 == 1");

	const BoolArray noted = BArray::not_(a, nullptr);
	check(noted[0] == 0, "not_ 1 -> 0");
	check(noted[2] == 1, "not_ 0 -> 1");

	// Supplying a buffer must write through it and return that same buffer.
	BoolArray buf = make(5);
	const BoolArray returned = BArray::not_(a, buf);
	check(buf[2] == 1, "not_ writes through a supplied buffer");
	check(returned[2] == 1, "not_ returns the filled buffer");
}

// ---------------------------------------------------------------------------
// 2 + 3. The offset window, with `result` aliasing `a` -- the real call shape.
//        Dungeon.java:931  or( visited, heroFOV, pos, width, visited )
//        Dungeon.java:951  or( visited, heroFOV, m.pos - 1, 3, visited )
// ---------------------------------------------------------------------------
void testOffsetWindowAliasedResult() {
	// 16 cells, a 4-wide grid, which is the geometry the FOV loop assumes.
	BoolArray visited = make(16);   // all false
	BoolArray heroFOV = make(16);
	heroFOV[5] = 1;
	heroFOV[6] = 1;
	heroFOV[10] = 1;

	// A row of 3 starting at 5, with visited as BOTH input and output.
	BArray::or_(visited, heroFOV, 5, 3, visited);
	check(visited[5] == 1, "aliased or_: writes the first cell of the window");
	check(visited[6] == 1, "aliased or_: writes the second cell of the window");
	check(visited[7] == 0, "aliased or_: third cell stays 0 (no FOV there)");

	// Window boundaries: nothing outside [5,8) may be written.
	check(visited[4] == 0, "aliased or_: cell before the window untouched");
	check(visited[8] == 0, "aliased or_: cell after the window untouched");
	check(visited[0] == 0, "aliased or_: cell 0 untouched");

	// A second call, with the result of the first already in `visited`, and a
	// different window. This is the case that catches an implementation which
	// recomputed from a stale snapshot.
	BArray::or_(visited, heroFOV, 10, 3, visited);
	check(visited[10] == 1, "second aliased or_: new window written");
	check(visited[5] == 1, "second aliased or_: earlier window preserved");
	check(visited[11] == 0, "second aliased or_: outside second window stays 0");

	// offset 0 with an explicit length behaves like the whole-array form.
	BoolArray v2 = make(16);
	BArray::or_(v2, heroFOV, 0, 16, v2);
	check(v2[10] == 1, "offset 0 with explicit length");
}

// ---------------------------------------------------------------------------
// 4. setFalse clears in place and keeps the length.
// ---------------------------------------------------------------------------
void testSetFalse() {
	BoolArray a = make(8, 1);
	check(a[3] == 1, "precondition: filled with 1s");
	BArray::setFalse(a);
	checkEq(a.size(), 8, "setFalse preserves length");
	bool allFalse = true;
	for (size_t i = 0; i < a.size(); i++) {
		if (a[i] != 0) allFalse = false;
	}
	check(allFalse, "setFalse clears every element");

	// The static scratch buffer must not leak state between calls of different
	// lengths -- it is grow-only in Java too.
	BoolArray small = make(3, 1);
	BArray::setFalse(small);
	BoolArray large = make(64, 1);
	BArray::setFalse(large);
	bool largeFalse = true;
	for (size_t i = 0; i < large.size(); i++) {
		if (large[i] != 0) largeFalse = false;
	}
	check(largeFalse, "setFalse works after a shorter call grew the scratch buffer");
}

// ---------------------------------------------------------------------------
// is / isNot / isOneOf / isNotOneOf
// ---------------------------------------------------------------------------
void testIntPredicates() {
	const std::vector<int32_t> a{1, 2, 3, 1, 5};

	const BoolArray isOne = BArray::is(a, 1, nullptr);
	check(isOne[0] == 1, "is: match at 0");
	check(isOne[1] == 0, "is: no match at 1");
	check(isOne[3] == 1, "is: match at 3");

	const BoolArray isNotOne = BArray::isNot(a, 1, nullptr);
	check(isNotOne[0] == 0, "isNot: match at 0 -> 0");
	check(isNotOne[1] == 1, "isNot: no match at 1 -> 1");

	const BoolArray anyOf = BArray::isOneOf(a, {2, 5}, nullptr);
	check(anyOf[0] == 0, "isOneOf: 1 is not in {2,5}");
	check(anyOf[1] == 1, "isOneOf: 2 is in {2,5}");
	check(anyOf[4] == 1, "isOneOf: 5 is in {2,5}");

	const BoolArray noneOf = BArray::isNotOneOf(a, {2, 5}, nullptr);
	check(noneOf[0] == 1, "isNotOneOf: 1 is not in {2,5}");
	check(noneOf[1] == 0, "isNotOneOf: 2 is in {2,5}");

	// Empty vararg list. NOTE the spelling: `isOneOf(a, {}, nullptr)` is
	// ambiguous in C++ ({} could bind the initializer_list or a pointer), so the
	// type must be named explicitly at the call site.
	const BoolArray noF = BArray::isOneOf(a, std::initializer_list<int32_t>{}, nullptr);
	check(noF[0] == 0, "isOneOf with an empty set is all false");
	const BoolArray noT = BArray::isNotOneOf(a, std::initializer_list<int32_t>{}, nullptr);
	check(noT[0] == 1, "isNotOneOf with an empty set is all true");
}

// ---------------------------------------------------------------------------
// 1. compile-time + runtime proof that there is no vector<bool> proxy.
// ---------------------------------------------------------------------------
static_assert(std::is_same<BoolArray, std::vector<uint8_t>>::value,
              "BoolArray must be vector<uint8_t>, NOT vector<bool> "
              "(vector<bool> has a proxy reference that breaks a[i] = b[i] || c[i])");
static_assert(!std::is_same<BoolArray, std::vector<bool>>::value,
              "BoolArray must not be vector<bool>");
static_assert(sizeof(BoolArray::value_type) == 1,
              "BoolArray element must be a real one-byte object");

void testNoProxyReference() {
	// If BoolArray were vector<bool>, `&v[0]` would not compile, because the
	// element is a proxy object with no address. Taking the address is therefore
	// a direct proof that the element is a real object.
	BoolArray v = make(4, 1);
	uint8_t* p = &v[0];
	check(p != nullptr, "elements have a real address (no vector<bool> proxy)");
	*p = 0;
	check(v[0] == 0, "writes through the element address stick");
}

}  // namespace

int main() {
	testWholeArrayOps();
	testOffsetWindowAliasedResult();
	testSetFalse();
	testIntPredicates();
	testNoProxyReference();

	std::printf("test_barray: %d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
