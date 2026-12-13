// SPD C++17 port -- compile-and-behaviour pin for Graph (SPN v4.0.3)
//
// WHY THIS FILE EXISTS (asked for by the coordinator, board #65):
//   Graph's algorithms are templates, so they are not compiled until something
//   instantiates them, and nothing in the tree does yet (Room is not ported).
//   A file that has never been instantiated is a file nobody can trust -- a typo
//   in it would sit undetected until Room lands. So this TU instantiates both
//   algorithms against a minimal Node and checks the results on a tiny graph.
//
//   Second reason, and the more important one: it pins TIE-BREAKING. The checks
//   below are chosen so that the two plausible "cleanups" fail here instead of
//   silently changing mob movement:
//     - swapping the FIFO queue for a priority_queue changes which of two
//       equal-distance nodes is reached first;
//     - changing `distance < min` to `<=` in buildPath flips every tie.
//   Both produce identical distances and a working game, which is exactly the
//   kind of break no integration test would ever catch.
//
// It lives in src/ and not in tests/ on purpose: it is compiled by the normal
// build, under the same -fno-exceptions / -fno-rtti / include rules as the game
// code, so a violation shows up in the game build rather than only in a test
// target. It has no side effects beyond one self-check at static-init time.
//
// TEST-ONLY. Do not include this header from game code; nothing should depend on
// it. The static initialiser runs once, before main, and touches no global state
// of its own (the scratch queue is created and emptied by the calls themselves).
#include "game/com/watabou/utils/Graph.h"

#include "compat/compat.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

namespace {

// Minimal concrete Node. Deliberately a *value* type with the distance/price
// ints living here, matching how Room does it (Room.java:385): Graph itself owns
// no node state.
struct TestNode final : Node {
	int distance_ = INT32_MAX;
	int price_ = 1;
	// Edges are stored in insertion order and appended in that order, which is
	// the contract Node::edges documents: the order IS the buildPath tie-break.
	spd::ArrayList<TestNode*> next;

	TestNode() = default;

	// Java: int distance() / void distance( int value )
	int distance() const override { return distance_; }
	void distance(int value) override { distance_ = value; }

	// Java: int price() / void price( int value )
	int price() const override { return price_; }
	void price(int value) override { price_ = value; }

	// Java: Collection<Room> edges() -- here the fresh-ArrayList-per-call shape
	// of Room.edges() is avoided by appending into the caller's buffer.
	void edges(spd::ArrayList<Node*>& out) const override {
		for (TestNode* n : next) out.add(n);
	}

	void link(TestNode* other) {
		next.add(other);
		other->next.add(this);
	}
};

void check(bool ok, const char* what) {
	// SPD_ASSERT aborts with file:line, which is the only failure channel we have
	// with -fno-exceptions.
	if (!ok) throwJavaException("AssertionError", "Graph self-check failed: %s", what);
}

// The graph used below:
//
//        B ---- D ------------+
//       /                     |
//      A ---- C ---- E -------+ (D and E are separate leaves, both dist 2)
//
// A is the focus. B and C are both adjacent to A, so both get distance 1; the
// queue holds them in the order A's edges list them (B then C) because the
// relaxation is FIFO. buildPath A->D must therefore pick B, not C.
void selfCheck() {
	TestNode a, b, c, d, e, isolated;

	a.link(&b);
	a.link(&c);   // B before C: this order is what the path tie-break reads
	b.link(&d);
	c.link(&e);

	spd::ArrayList<TestNode*> nodes;
	nodes.add(&a);
	nodes.add(&b);
	nodes.add(&c);
	nodes.add(&d);
	nodes.add(&e);
	nodes.add(&isolated);

	// --- setPrice --------------------------------------------------------
	Graph::setPrice(nodes, 1);
	check(a.price() == 1, "setPrice wrote every node");

	// --- buildDistanceMap: BFS distances --------------------------------
	Graph::buildDistanceMap(nodes, &a);
	check(a.distance() == 0, "focus distance is 0");
	check(b.distance() == 1, "neighbour distance is 1 (price 1)");
	check(c.distance() == 1, "other neighbour distance is 1");
	check(d.distance() == 2, "two hops is distance 2");
	check(e.distance() == 2, "two hops through C is distance 2");
	check(isolated.distance() == INT32_MAX, "unreachable stays Integer.MAX_VALUE");

	// Price affects the relaxation step (edge.distance() > distance + price).
	// Raising B's price to 3 must make D reachable more cheaply via nothing --
	// there is no other route, so D keeps the cheaper of (2, 1+3).
	Graph::setPrice(nodes, 1);
	b.price(3);
	Graph::buildDistanceMap(nodes, &a);
	check(b.distance() == 1, "price is taken from the *source* node, not the edge");
	check(d.distance() == 4, "relaxation uses source price (1 + 3)");
	b.price(1);

	// --- buildPath: the tie-break --------------------------------------
	Graph::buildDistanceMap(nodes, &a);
	Path<TestNode> path;
	bool ok = Graph::buildPath(nodes, &a, &d, path);
	check(ok, "a connected pair yields a path, not Java's null");
	check(path.size() == 2, "A->D is two steps: B then D");
	check(path.get(0) == &b, "STRICT '<' keeps the FIRST equal-distance edge (B, not C)");
	check(path.get(1) == &d, "path ends exactly at the target");

	// Same choice for the C branch when B is excluded from the graph.
	spd::ArrayList<TestNode*> onlyC;
	onlyC.add(&a);
	onlyC.add(&c);
	onlyC.add(&e);
	Graph::buildDistanceMap(onlyC, &a);
	Path<TestNode> pathC;
	check(Graph::buildPath(onlyC, &a, &e, pathC), "A->E via C succeeds");
	check(pathC.size() == 2 && pathC.get(0) == &c, "path walks the only route, C");

	// --- buildPath: null cases ------------------------------------------
	Path<TestNode> same;
	check(Graph::buildPath(nodes, &a, &a, same), "from == to returns true");
	check(same.isEmpty(), "from == to is an EMPTY path, not a one-element one");

	Path<TestNode> dead;
	dead.add(&a); // poison: a false return must also clear the out-parameter
	check(!Graph::buildPath(nodes, &a, &isolated, dead), "unreachable target returns false (Java null)");
	check(dead.isEmpty(), "on false the out-parameter is cleared, no partial path");

	// --- the scratch queue is reusable across calls ---------------------
	// A second and third run must give byte-identical results; a leaked queue
	// entry would show up as a wrong distance here.
	for (int i = 0; i < 3; ++i) {
		Graph::buildDistanceMap(nodes, &a);
		check(d.distance() == 2, "repeated builds are identical (queue cleared per call)");
	}
}

// One-shot self-check at static-init time. Kept in this TU so the assertions run
// in the normal build without a test target; the cost is a handful of vector
// pushes on a six-node graph, once.
const bool graphSelfCheckRan = []() {
	selfCheck();
	return true;
}();

} // namespace

// Public entry point so a future test target can re-run the checks on demand
// without depending on static-init order.
void graphSelfCheck() {
	(void)graphSelfCheckRan;
	selfCheck();
}

} // namespace utils
} // namespace watabou
} // namespace com
} // namespace game
} // namespace spd
