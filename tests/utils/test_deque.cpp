// Tests for spd::ArrayDeque (src/compat/java_deque.h).
//
// WHAT THIS PINS:
//  1. The collection constructor and toArray() actually compile. Both used
//     iterator pairs where ArrayList expects a collection, so the bug stayed
//     latent until either member was instantiated.
//  2. ArrayDeque is FIFO at the back and LIFO at the front, matching Java's
//     ArrayDeque rather than LinkedList's addFirst/addLast naming alone.
//  3. Empty peek/poll forms return default-constructed T (the port's null
//     convention), while non-empty destructive operations preserve order.

#include <cstdio>
#include <vector>

#include "compat/java_deque.h"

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

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got, want);
		++g_failures;
	}
}

}  // namespace

int main() {
	std::vector<int> source = {1, 2, 3};
	spd::ArrayDeque<int> d(source);
	checkEq(d.size(), 3, "collection constructor copies every element");
	checkEq(d.peekFirst(), 1, "collection constructor preserves front");
	checkEq(d.peekLast(), 3, "collection constructor preserves back");

	d.addLast(4);
	d.addFirst(0);
	checkEq(d.peekFirst(), 0, "addFirst prepends");
	checkEq(d.peekLast(), 4, "addLast appends");

	spd::ArrayList<int> array = d.toArray();
	checkEq(array.size(), 5, "toArray returns every element");
	const int expected[] = {0, 1, 2, 3, 4};
	for (int i = 0; i < array.size(); ++i) {
		checkEq(array.get(i), expected[i], "toArray preserves deque order");
	}

	checkEq(d.removeFirst(), 0, "removeFirst removes the front");
	checkEq(d.removeLast(), 4, "removeLast removes the back");
	checkEq(d.pop(), 1, "pop removes the new front");

	int out = -1;
	check(d.pollLast(out), "pollLast succeeds when non-empty");
	checkEq(out, 3, "pollLast returns the back element");
	check(d.pollFirst(out), "pollFirst succeeds when non-empty");
	checkEq(out, 2, "pollFirst returns the front element");
	check(d.isEmpty(), "destructive operations emptied the deque");
	check(!d.pollFirst(out), "pollFirst reports empty");
	checkEq(d.peekFirst(), 0, "empty peekFirst returns default T");
	checkEq(d.peekLast(), 0, "empty peekLast returns default T");

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures ? 1 : 0;
}
