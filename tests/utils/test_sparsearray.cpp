// Tests for spd::game::com::watabou::utils::SparseArray.
//
// WHAT THIS PINS, and why each test would fail if someone "improved" the type:
//
//  1. `size` is a FIELD, not a method. Rankings.java:216 reads
//     `Statistics.floorsExplored.size` directly, so a refactor to `size()` would
//     break that call site. The field must also stay correct across every
//     mutator, including after remove + re-put.
//  2. Ascending key iteration. libGDX IntMap walks its bucket table, which for
//     the small non-negative keys SPD stores is ascending key order, and that
//     order is observable because Level.save serialises `valueList()`. Swapping
//     to an insertion-ordered or hash-ordered container would silently change
//     the save format, so the order is asserted rather than assumed.
//  3. remove + re-put keeps the order. This is the case an insertion-ordered
//     container gets wrong: the key comes back at the *end*, not its old place.
//  4. Identity of the get/put return conventions: put returns the previous
//     value, remove returns the removed value, and a miss yields T().
//
// No exceptions are used anywhere; a failure is a message plus a non-zero exit.

#include <cstdio>
#include <cstdint>
#include <type_traits>
#include <vector>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/watabou/utils/SparseArray.h"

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

using spd::game::com::watabou::utils::SparseArray;

// ---------------------------------------------------------------------------
// 2. Ascending key order regardless of insertion order.
// ---------------------------------------------------------------------------
void testKeyOrderIsAscending() {
	SparseArray<int> m;
	m.put(7, 70);
	m.put(1, 10);
	m.put(42, 420);
	m.put(3, 30);
	m.put(15, 150);

	const std::vector<int> keys = m.keyArray();
	check(keys.size() == 5, "keyArray length matches the number of puts");
	const int want[] = {1, 3, 7, 15, 42};
	for (size_t i = 0; i < keys.size() && i < 5; i++) {
		checkEq(keys[i], want[i], "keyArray is ascending by key");
	}

	// valueList() must be in the same order as keyArray(), because Level.save
	// writes valueList() and the pairing is what the format relies on.
	const spd::ArrayList<int> vals = m.valueList();
	check(vals.size() == 5, "valueList length matches");
	if (vals.size() == 5) {
		checkEq(vals.get(0), 10, "valueList follows ascending key order (1 -> 10)");
		checkEq(vals.get(1), 30, "valueList follows ascending key order (3 -> 30)");
		checkEq(vals.get(2), 70, "valueList follows ascending key order (7 -> 70)");
		checkEq(vals.get(3), 150, "valueList follows ascending key order (15 -> 150)");
		checkEq(vals.get(4), 420, "valueList follows ascending key order (42 -> 420)");
	}
}

// ---------------------------------------------------------------------------
// 3. remove + re-put keeps ascending order (the insertion-ordered-container
//    trap) and keeps `size` in step.
// ---------------------------------------------------------------------------
void testRemoveThenRePutKeepsOrder() {
	SparseArray<int> m;
	m.put(1, 10);
	m.put(5, 50);
	m.put(9, 90);
	checkEq(m.size, 3, "size after three puts");

	const int removed = m.remove(5);
	checkEq(removed, 50, "remove returns the removed value");
	checkEq(m.size, 2, "size drops on remove");

	// Re-put the middle key: it must land back between 1 and 9, NOT at the end.
	m.put(5, 55);
	checkEq(m.size, 3, "size recovers on re-put");
	const std::vector<int> keys = m.keyArray();
	if (keys.size() == 3) {
		checkEq(keys[0], 1, "re-put key 5: still 1 first");
		checkEq(keys[1], 5, "re-put key 5: back in the middle, not appended");
		checkEq(keys[2], 9, "re-put key 5: 9 last");
	} else {
		check(false, "keyArray length after re-put");
	}

	// Removing a key that is not there is a no-op returning T().
	checkEq(m.remove(1000), 0, "remove of a missing key returns T()");
	checkEq(m.size, 3, "remove of a missing key does not change size");
}

// ---------------------------------------------------------------------------
// 4. put/get/containsKey conventions.
// ---------------------------------------------------------------------------
void testPutGetConventions() {
	SparseArray<int> m;
	checkEq(m.put(2, 20), 0, "put on a new key returns T() (Java returns null)");
	checkEq(m.put(2, 21), 20, "put on an existing key returns the previous value");
	checkEq(m.get(2), 21, "get returns the stored value");

	// Java's get(key, defaultValue): only the *second* form has a fallback, and
	// this is the form value element types must use for a miss.
	checkEq(m.get(4, -1), -1, "get with default returns the default on a miss");
	checkEq(m.get(2, -1), 21, "get with default returns the value on a hit");

	check(m.containsKey(2), "containsKey true for a present key");
	check(!m.containsKey(4), "containsKey false for an absent key");
	check(!m.isEmpty(), "isEmpty false with one entry");

	m.clear();
	checkEq(m.size, 0, "clear resets size");
	check(m.isEmpty(), "isEmpty true after clear");
	check(!m.containsKey(2), "containsKey false after clear");
}

// ---------------------------------------------------------------------------
// get() must return a REFERENCE: Java call sites mutate through it
//   Dungeon.java:522  ArrayList<Item> dropped = droppedItems.get(depth);
// and mutate `dropped`. A by-value get() compiles and silently mutates a
// temporary, so this is tested rather than assumed.
// ---------------------------------------------------------------------------
void testGetReturnsReference() {
	SparseArray<spd::ArrayList<int>> m;
	m.put(3, spd::ArrayList<int>());
	m.get(3).add(11);
	m.get(3).add(22);
	checkEq(m.get(3).size(), 2, "ArrayList element grows in place through get()");

	// The reference must be the stored object, not a copy.
	const spd::ArrayList<int>& stored = m.get(3);
	checkEq(stored.size(), 2, "get() aliases the stored element");

	// A missing key on an identity element type yields Java's null, which is
	// exactly what the game tests for:
	//   Hero.java:1022  Dungeon.level.plants.get(cell) == null
	SparseArray<spd::Ref<int>> ids;
	check(ids.get(7) == nullptr, "missing Ref<T> key yields null (plant.get(cell) == null)");
	check(!ids.containsKey(7), "missing key is absent from containsKey");

	ids.put(7, spd::makeRef<int>(42));
	check(ids.get(7) != nullptr, "present Ref<T> key is non-null");
	if (ids.get(7)) {
		checkEq(*ids.get(7), 42, "Ref<T> value round-trips");
	}

	// find() is the pointer form, for value element types where null is not
	// representable.
	SparseArray<int> vi;
	vi.put(1, 10);
	check(vi.find(1) != nullptr, "find() returns a pointer for a present key");
	check(vi.find(2) == nullptr, "find() returns nullptr for a missing key");
	if (vi.find(1)) {
		checkEq(*vi.find(1), 10, "find() points at the stored value");
	}
}

// ---------------------------------------------------------------------------
// compile-time pins: `size` must be an int member, and T must not be widened.
// ---------------------------------------------------------------------------
static_assert(std::is_same<decltype(std::declval<SparseArray<int>>().size), int>::value,
              "SparseArray::size must be an int field (Rankings.java:216 reads .size)");
// NOT asserted as trivially copyable: the backing std::vector has a non-trivial
// destructor, so it is not. Copyable (value semantics) is what is required.
static_assert(std::is_copy_constructible<SparseArray<int>>::value,
              "SparseArray must be copyable by value");

}  // namespace

int main() {
	testKeyOrderIsAscending();
	testRemoveThenRePutKeepsOrder();
	testPutGetConventions();
	testGetReturnsReference();

	std::printf("test_sparsearray: %d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
