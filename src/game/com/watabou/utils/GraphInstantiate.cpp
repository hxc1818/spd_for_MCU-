// SPD C++17 port -- compile-and-behaviour pin for Graph (SPN v4.0.3)
//
// WHY THIS FILE EXISTS (asked for by the coordinator, board #65):
//   Graph's algorithms are templates, so nothing compiles them until something
//   instantiates them, and nothing in the tree does yet (Room is not ported).
//   A file that has never been instantiated is a file nobody can trust: a typo
//   in it would sit undetected until Room lands. So this TU instantiates both
//   algorithms against a minimal Node and checks the results on a tiny graph.
//
//   The more important reason is that it pins TIE-BREAKING. The checks below are
//   chosen so the two plausible "cleanups" fail here instead of silently
//   changing mob movement:
//     - swapping the FIFO queue for a priority_queue changes which of two
//       equal-distance nodes is reached first;
//     - changing `distance < min` to `<=` in buildPath flips every tie
//       (the diamond below is built so that flip picks the other node).
//   Both give identical distances and a working game, which is exactly the kind
//   of break no integration test would catch.
//
// It lives in src/ and not in tests/ on purpose: it is compiled by the normal
// build under the same -fno-exceptions / -fno-rtti / include rules as the game
// code, so a violation shows up in the game build, not only in a test target.
//
// TEST-ONLY. Do not include anything from this file; no game code may depend on
// it. Its only effect is one self-check that runs before main.
//
// DECISION ON RECORD (2026-12-13, graph + coordinator): the assertions run from a
// static initialiser on purpose, so a broken Graph breaks the PC binary at
// startup rather than failing one ctest case, and the `spd_pc --version` smoke
// test becomes the gate without any test infrastructure. Revisit if static-init
// order or cost becomes a problem on the RP2350 target; the check is pure and
// order-independent today, so the only real risk there is code size.
// Caveat: a failure here fires before the Java log sink is installed, so the
// abort message may go nowhere. If that ever hides a failure, move the call to
// the top of main() -- the assertions themselves do not change.
#include "game/com/watabou/utils/Graph.h"

#include "compat/compat.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

namespace {

// Minimal concrete Node. Deliberately holds the distance/price ints here rather
// than in Graph, exactly as Room does (Room.java:385): Graph owns no node state,
// which is what lets the same node objects be reused across pathfinding calls.
struct TestNode final : Node {
	int distance_ = INT32_MAX;
	int price_ = 1;
	// Edges are kept in insertion order and appended in that order, which is the
	// contract Node::edges documents: that order IS buildPath's tie-break.
	spd::ArrayList<TestNode*> next;

	TestNode() = default;

	int distance() const override { return distance_; }
	void distance(int value) override { distance_ = value; }
	int price() const override { return price_; }
	void price(int value) override { price_ = value; }

	// Java: Collection<Room> edges() -- here appending into the caller's buffer,
	// so there is no allocation per call (see the Room TODO in Graph.h).
	void edges(spd::ArrayList<Node*>& out) const override {
		for (TestNode* n : next) out.add(n);
	}

	// Undirected link, appended to both ends.
	void link(TestNode* other) {
		next.add(other);
		other->next.add(this);
	}
};

void check(bool ok, const char* what) {
	// With -fno-exceptions this abort is the only failure channel available.
	if (!ok) throwJavaException("AssertionError", "Graph self-check failed: %s", what);
}

// The graph, with F as the distance-map focus:
//
//        F              F: focus, distance 0
//      /   \            X, Y: distance 1 (both adjacent to F)
//     X     Y           Z:  distance 2 (adjacent to X and Y)
//      \   /            P, Q: chain F-P-Q at distance 1 and 2
//        Z              isolated: unreachable
//
// Z's edge list is [X, Y] -- equal distance, X first. buildPath walks downhill
// towards the focus, so buildPath(Z, F) must pass through X, not Y.
void selfCheck() {
	TestNode f, x, y, z, p, q, isolated;

	f.link(&x); // F.edges() == [X, Y]
	f.link(&y);
	x.link(&z); // Z.edges() == [X, Y], built in this order
	y.link(&z);

	// A short chain for the price test: F - P - Q.
	f.link(&p);
	p.link(&q);

	spd::ArrayList<TestNode*> nodes;
	nodes.add(&f);
	nodes.add(&x);
	nodes.add(&y);
	nodes.add(&z);
	nodes.add(&p);
	nodes.add(&q);
	nodes.add(&isolated);

	// --- setPrice ---------------------------------------------------------
	Graph::setPrice(nodes, 1);
	check(x.price() == 1 && isolated.price() == 1, "setPrice wrote every node");

	// --- buildDistanceMap: BFS distances from F ---------------------------
	Graph::buildDistanceMap(nodes, &f);
	check(f.distance() == 0, "focus distance is 0");
	check(x.distance() == 1 && y.distance() == 1, "adjacent nodes have distance 1");
	check(z.distance() == 2, "two hops is distance 2");
	check(p.distance() == 1 && q.distance() == 2, "chain F-P-Q is 1 and 2");
	check(isolated.distance() == INT32_MAX, "unreachable stays Integer.MAX_VALUE");

	// The relaxation step uses the *source* node's price (Graph.java:52-57):
	// raising P's price to 2 makes Q cost 1 + 2, not 1 + 1.
	p.price(2);
	Graph::buildDistanceMap(nodes, &f);
	check(p.distance() == 1, "P is still one hop from F");
	check(q.distance() == 3, "relaxation adds the source node's price, 1 + 2");
	p.price(1);

	// --- buildPath: the tie-break ----------------------------------------
	Graph::buildDistanceMap(nodes, &f);
	Path<TestNode> path;
	check(Graph::buildPath(nodes, &z, &f, path), "connected pair yields a path, not Java's null");
	check(path.size() == 2, "Z->F is two steps");
	check(path.get(0) == &x, "STRICT '<' keeps the FIRST equal-distance edge, X not Y");
	check(path.get(1) == &f, "path ends exactly at the target");

	Path<TestNode> chainPath;
	check(Graph::buildPath(nodes, &q, &f, chainPath), "Q->F succeeds");
	check(chainPath.size() == 2 && chainPath.get(0) == &p, "Q->F walks P");

	// --- buildPath: the two null-ish cases -------------------------------
	Path<TestNode> same;
	check(Graph::buildPath(nodes, &f, &f, same), "from == to returns true");
	check(same.isEmpty(), "from == to is an EMPTY path, not a one-element one");

	Path<TestNode> dead;
	dead.add(&f); // poison: a false return must also clear the out-parameter
	check(!Graph::buildPath(nodes, &isolated, &f, dead), "unreachable target returns false (Java null)");
	check(dead.isEmpty(), "on false the out-parameter is cleared, no partial path");

	// --- the scratch queue is reusable across calls ----------------------
	// Repeated runs must be identical; a queue entry leaking between calls would
	// show up as a stale distance here.
	for (int i = 0; i < 3; ++i) {
		Graph::buildDistanceMap(nodes, &f);
		check(z.distance() == 2, "repeated builds are identical (queue cleared per call)");
		check(q.distance() == 2, "repeated builds are identical for the chain");
	}
}

// Runs once, before main. A seven-node graph and a few vector pushes: the cost is
// noise, and it is the only place these templates get compiled today.
const bool graphSelfCheckRan = []() {
	selfCheck();
	return true;
}();

} // namespace

// Kept so a future test target can re-run the checks on demand without depending
// on static-init order; also keeps the constant above from being flagged unused
// in builds where the check is optimised away.
void graphSelfCheck() {
	(void)graphSelfCheckRan;
	selfCheck();
}

} // namespace utils
} // namespace watabou
} // namespace com
} // namespace game
} // namespace spd
