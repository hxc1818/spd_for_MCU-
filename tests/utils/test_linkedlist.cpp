// Tests for spd::LinkedList (src/compat/java_linkedlist.h).
//
// WHAT THIS PINS, and why each test would fail if someone "improved" the type:
//
//  1. It is BOTH a List and a Deque, like java.util.LinkedList. The existing
//     shims each cover only one half (ArrayList: no addFirst/removeFirst;
//     ArrayDeque: no get(int)), and PathFinder.Path needs both halves:
//     find() add()s, Hero.java:1880/Mob.java:658 removeFirst(),
//     Mob.java:667/675 addFirst(), Hero.java:1850 getFirst(). The test drives
//     that exact sequence.
//  2. FIFO order everywhere: add/addLast append, addFirst prepends, iteration
//     is insertion order. A port on top of a LIFO or a sorted container fails
//     the very first assertions.
//  3. remove(int) means INDEX for integral element types, exactly like Java's
//     LinkedList<Integer>.remove(int) - the same SFINAE split java_list.h
//     uses. remove(1) on [5,1,1] removes the middle element, not a `1`.
//  4. The null-returning empty-behaviour (peek*/poll* -> default-constructed
//     T) versus the fatal empty-behaviour (getFirst/getLast/removeFirst/
//     removeLast abort via throwJavaException, like java_deque.h). The fatal
//     side cannot be exercised in-process (it aborts by design), so the test
//     pins the null side and the non-empty side of every fatal method.
//  5. get(int) returns a mutable reference (Java returns the boxed Integer
//     that call sites then mutate) and Heap.java:139's addAll(0, ...)
//     front-insertion works.
//
// No exceptions are used anywhere; a failure is a message plus a non-zero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/java_linkedlist.h"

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

using spd::ArrayList;
using spd::LinkedList;

// 1 + 2. List+Deque surface and FIFO order.
void testListDequeSurface() {
	LinkedList<int32_t> l;
	check(l.isEmpty(), "new list is empty");
	checkEq(l.size(), 0, "new list has size 0");

	l.add(10);
	l.add(20);
	l.addLast(30);
	checkEq(l.size(), 3, "add/addLast append");
	checkEq(l.get(0), 10, "index 0 after appends");
	checkEq(l.get(1), 20, "index 1 after appends");
	checkEq(l.get(2), 30, "index 2 after appends");

	l.addFirst(5);
	checkEq(l.getFirst(), 5, "addFirst prepends");
	checkEq(l.getLast(), 30, "addFirst leaves the tail alone");
	checkEq(l.get(0), 5, "addFirst shifts the old head to index 1");
	checkEq(l.get(1), 10, "addFirst keeps FIFO order behind the new head");

	// Insertion order == iteration order.
	int32_t expect[] = {5, 10, 20, 30};
	size_t k = 0;
	for (int32_t v : l) {
		checkEq(v, expect[k], "range-for is FIFO insertion order");
		++k;
	}
	checkEq(static_cast<long long>(k), 4, "range-for visits every element");

	l.push(1);  // Java: push == addFirst
	checkEq(l.getFirst(), 1, "push == addFirst");

	// add(index, e) inserts before index (java_list.h semantics).
	l.add(1, 7);
	checkEq(l.get(1), 7, "add(index, e) inserts at index");
	checkEq(l.get(2), 5, "add(index, e) shifts the old element right");
	checkEq(l.get(3), 10, "add(index, e) keeps the rest of the tail");

	l.clear();
	check(l.isEmpty(), "clear empties the list");
	checkEq(l.size(), 0, "clear leaves size 0");
}

// 3 + 5. Index semantics for LinkedList<Integer>: remove(int) is an INDEX,
// get returns a mutable reference, set returns the previous value.
void testIndexSemantics() {
	LinkedList<int32_t> l;
	l.add(5);
	l.add(1);
	l.add(1);
	l.add(9);

	// Java's LinkedList<Integer>: remove(1) is remove(int index), NOT
	// remove(Object). The middle `1` goes, leaving [5, 1, 9].
	int32_t removed = l.remove(1);
	checkEq(removed, 1, "remove(1) removes the element at INDEX 1");
	checkEq(l.size(), 3, "remove(int) shrinks the list");
	checkEq(l.get(1), 1, "remove(int) keeps the order behind the index");
	checkEq(l.get(2), 9, "remove(int) keeps the tail");

	// get() hands back a reference call sites can mutate.
	l.get(0) = 50;
	checkEq(l.get(0), 50, "get() returns a mutable reference");

	int32_t old = l.set(0, 5);
	checkEq(old, 50, "set returns the previous element");
	checkEq(l.get(0), 5, "set stores the new element");
}

// 4. Fatal-side methods on a NON-empty list, null-side on an empty one.
//    (The empty fatal side aborts the process by design - compat.h - and so
//    is pinned by documentation plus the non-empty behaviour here.)
void testEmptyBehaviour() {
	LinkedList<int32_t> empty;
	check(empty.peekFirst() == 0, "peekFirst on empty -> default T (\"null\")");
	check(empty.peekLast() == 0, "peekLast on empty -> default T");
	check(empty.peek() == 0, "peek on empty -> default T");
	check(empty.pollFirst() == 0, "pollFirst on empty -> default T");
	check(empty.pollLast() == 0, "pollLast on empty -> default T");
	check(empty.poll() == 0, "poll on empty -> default T");
	check(empty.isEmpty(), "poll* on empty does not crash or mutate");

	LinkedList<int32_t> l;
	l.add(4);
	l.add(6);
	checkEq(l.getFirst(), 4, "getFirst on non-empty -> head");
	checkEq(l.getLast(), 6, "getLast on non-empty -> tail");
	checkEq(l.element(), 4, "element() == getFirst()");

	int32_t head = l.removeFirst();
	checkEq(head, 4, "removeFirst returns the old head");
	int32_t tail = l.removeLast();
	checkEq(tail, 6, "removeLast returns the old tail");
	check(l.isEmpty(), "removeFirst+removeLast emptied the list");

	l.add(3);
	int32_t popped = l.pop();
	checkEq(popped, 3, "pop() == removeFirst()");

	// poll* on non-empty behave like removeFirst/removeLast.
	l.add(1);
	l.add(2);
	checkEq(l.pollFirst(), 1, "pollFirst on non-empty removes the head");
	checkEq(l.pollLast(), 2, "pollLast on non-empty removes the tail");
	check(l.isEmpty(), "poll* emptied the list");
}

// 6. contains / indexOf / lastIndexOf, in FIFO positions.
void testSearch() {
	LinkedList<int32_t> l;
	l.add(5);
	l.add(7);
	l.add(5);
	l.add(9);

	check(l.contains(7), "contains finds a middle element");
	check(!l.contains(8), "contains is false for a missing element");
	checkEq(l.indexOf(5), 0, "indexOf finds the FIRST occurrence");
	checkEq(l.lastIndexOf(5), 2, "lastIndexOf finds the LAST occurrence");
	checkEq(l.indexOf(9), 3, "indexOf of the tail");
	checkEq(l.indexOf(8), -1, "indexOf of a missing element is -1");
	checkEq(l.lastIndexOf(8), -1, "lastIndexOf of a missing element is -1");
}

// 7. remove(Object) participates only for non-integral T (Signal.java:51
//    removes a listener by value).
void testRemoveObject() {
	LinkedList<std::string> l;
	l.add("alpha");
	l.add("beta");
	l.add("alpha");

	check(l.remove(std::string("alpha")), "remove(Object) removes the first match");
	checkEq(l.size(), 2, "remove(Object) shrinks the list");
	check(l.get(0) == "beta", "remove(Object) removed the FIRST occurrence");
	check(l.get(1) == "alpha", "remove(Object) kept the later occurrence");
	check(!l.remove(std::string("gamma")), "remove(Object) returns false when absent");
}

// 8. addAll / addAll(index, ...) / collection constructor / toArray.
void testBulkOperations() {
	LinkedList<int32_t> l;
	l.add(1);
	l.add(4);

	ArrayList<int32_t> bonus;
	bonus.add(10);
	bonus.add(20);

	// Heap.java:139: items.addAll(0, bonus) inserts the bonus at the FRONT.
	l.addAll(0, bonus);
	checkEq(l.get(0), 10, "addAll(0, c) inserts at the front");
	checkEq(l.get(1), 20, "addAll(0, c) keeps c's order");
	checkEq(l.get(2), 1, "addAll(0, c) shifts the old elements back");
	checkEq(l.size(), 4, "addAll grew the list");

	l.addAll(bonus);
	checkEq(l.get(4), 10, "addAll(c) appends");

	// Collection constructor: from an ArrayList and from another LinkedList.
	LinkedList<int32_t> fromVec(bonus);
	checkEq(fromVec.size(), 2, "collection ctor copies an ArrayList");
	checkEq(fromVec.get(1), 20, "collection ctor preserves order");
	LinkedList<int32_t> fromList(l);
	checkEq(fromList.size(), 6, "collection ctor copies a LinkedList");

	ArrayList<int32_t> arr = l.toArray();
	checkEq(arr.size(), 6, "toArray copies every element");
	checkEq(arr.get(0), 10, "toArray preserves FIFO order");
}

// 9. The PathFinder::Path call shape, exactly as Hero/Mob use it:
//    build, peek the ends, walk with removeFirst, push back with addFirst.
void testPathUsageShape() {
	LinkedList<int32_t> path;
	path.add(11);
	path.add(12);
	path.add(13);

	check(!path.isEmpty(), "path is non-empty after build");
	checkEq(path.getFirst(), 11, "Hero.java:1850 getFirst()");
	checkEq(path.getLast(), 13, "Hero.java:1852 getLast()");

	int32_t step = path.removeFirst();  // Hero.java:1880
	checkEq(step, 11, "removeFirst() walks the path head");
	checkEq(path.getFirst(), 12, "the next step is the new head");

	path.addFirst(11);  // Mob.java:667/675: put a step back
	checkEq(path.getFirst(), 11, "addFirst() restores the walked step");
	checkEq(path.size(), 3, "addFirst() restores the size");
}

}  // namespace

int main() {
	testListDequeSurface();
	testIndexSemantics();
	testEmptyBehaviour();
	testSearch();
	testRemoveObject();
	testBulkOperations();
	testPathUsageShape();

	std::printf("test_linkedlist: %d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
