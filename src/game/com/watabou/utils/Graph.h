// SPD C++17 port -- com.watabou.utils.Graph (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/utils/Graph.java
//
// Java names are kept exactly (board rule #3): Graph, Node, setPrice,
// buildDistanceMap, buildPath, distance/price/edges.
//
// WHAT THIS IS USED FOR: `Room implements Graph.Node` (Room.java:37), and the
// level painters call Graph.buildDistanceMap(rooms, r) to decide whether hiding a
// door would disconnect the room graph (RegularPainter.java:226-256,
// MiningLevelPainter.java:141). So the only production Node implementor is Room;
// the templates below are over the concrete element type (Room), exactly like
// Java's `<T extends Node>`.
//
// WHY Node IS AN INTERFACE AND NOT A DATA STRUCT -- the Java version is an
// interface with two int properties, and the ints live in the implementor
// (`Room.distance`, `Room.price`). Keeping that split is what preserves the
// reuse behaviour the callers rely on: the same Room objects are re-used for
// every path query on a level, so a distance field is rebuilt *in place* on
// objects that are never reallocated. Node therefore carries no state of its own
// and is a zero-sized, non-owning interface; see Graph.cpp for the scratch
// queue that is likewise reused across calls.
//
// edges() takes an out-parameter instead of returning a collection: Java's
// `Collection<? extends Node> edges()` cannot be returned covariantly in C++
// without RTTI (banned), and Room allocates a fresh ArrayList per call, which is
// the per-turn cost we want to avoid. Implementors fill the caller's buffer:
//     void edges(spd::ArrayList<Node*>& out) const override;
// Iteration order of `out` is the iteration order of the Java collection and is
// part of the result (see buildPath below), so implementors must preserve it.
//
// TODO(Room port): Room.edges() (Room.java:407) builds `new ArrayList<>()` and
// fills it from `connected.keySet()` on every call. That is an allocation per
// node per buildDistanceMap, i.e. per turn. When Room is ported it must append
// into the caller's buffer (as TestNode does in GraphInstantiate.cpp) and must
// walk `connected` in the SAME order the Java HashMap does, because that order
// feeds the buildPath tie-break. Both facts belong to Room, not here.
//
// Verifying this file: the algorithms are templates, so they are only compiled
// when instantiated. GraphInstantiate.cpp does that (with assertions on the
// tie-break), which is why a change here should keep that TU green.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "compat/compat.h"
#include "compat/java_list.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class Node {
public:
	virtual ~Node() = default;

	// Java: int distance(); void distance( int value );
	virtual int distance() const = 0;
	virtual void distance(int value) = 0;

	// Java: int price(); void price( int value );
	virtual int price() const = 0;
	virtual void price(int value) = 0;

	// Java: Collection<? extends Node> edges();
	// Appends this node's outgoing edges, in the Java collection's order.
	virtual void edges(spd::ArrayList<Node*>& out) const = 0;
};

// Java: List<T> returned by buildPath. Aliased rather than wrapped so the
// element type stays the caller's concrete type (Room), as in Java.
template <class T>
using Path = spd::ArrayList<T*>;

namespace detail {

// FIFO queue used by buildDistanceMap, mirroring java.util.LinkedList:
// add() == addLast, poll() == removeFirst. Order is observable -- see the
// tie-breaking note in Graph.cpp -- so this must stay strictly FIFO.
//
// One instance is reused across calls (detail::scratchQueue) because the Java
// version allocates a LinkedList per buildDistanceMap call and the painters call
// it several times per level; the buffer keeps its capacity instead.
class NodeQueue {
public:
	void clear() { buf_.clear(); head_ = 0; }
	bool isEmpty() const { return head_ >= buf_.size(); }
	void add(Node* n) { buf_.push_back(n); }
	Node* poll();
	int size() const { return static_cast<int>(buf_.size() - head_); }

private:
	std::vector<Node*> buf_;
	std::size_t head_ = 0;
};

// The single shared scratch queue. Single-threaded by design (same decision as
// Random.cpp); never hold a reference to it across a call.
NodeQueue& scratchQueue();

} // namespace detail

class Graph {
public:
	// Java: public static <T extends Node> void setPrice( List<T> nodes, int value )
	template <class T>
	static void setPrice(const spd::ArrayList<T*>& nodes, int value) {
		for (T* node : nodes) node->price(value);
	}

	// Java: public static <T extends Node> void buildDistanceMap( Collection<T> nodes, Node focus )
	//
	// Java does NOT reset prices, does NOT clear the queue of stale entries, and
	// does NOT use a priority queue: it is a plain FIFO relaxation loop that may
	// re-enqueue a node whose distance improves. With equal prices the first
	// assignment always wins, so the resulting field is the BFS field of the
	// `nodes` order. Do not "optimise" this into Dijkstra -- that changes which
	// equal-distance node a path walks through (board hazard #1).
	template <class T>
	static void buildDistanceMap(const spd::ArrayList<T*>& nodes, Node* focus) {
		for (T* node : nodes) node->distance(INT32_MAX);

		detail::NodeQueue& queue = detail::scratchQueue();
		queue.clear();

		focus->distance(0);
		queue.add(focus);

		spd::ArrayList<Node*> edges; // reused buffer; see Node::edges

		while (!queue.isEmpty()) {
			Node* node = queue.poll();
			const int distance = node->distance();
			const int price = node->price();

			edges.clear();
			node->edges(edges);
			for (Node* edge : edges) {
				if (edge->distance() > distance + price) {
					queue.add(edge);
					edge->distance(distance + price);
				}
			}
		}
	}

	// Java: public static <T extends Node> List<T> buildPath( Collection<T> nodes, T from, T to )
	//
	// The `nodes` argument is unused in the Java body (the field is already on the
	// objects); it is kept for signature parity. Walk from `from` to `to`,
	// always stepping to the adjacent node with the smallest distance.
	//
	// TIE-BREAKING (Graph.java:79-82): `if (distance < min)` -- STRICT less-than,
	// so among equal-distance edges the FIRST one in the implementor's edges()
	// order wins and later ties are ignored. Changing `<` to `<=` reverses every
	// tie and makes mob/room paths diverge from the original.
	//
	// RETURN CONVENTION (deviation, forced by no-exceptions/no-nullable-refs):
	// Java returns `List<T>` or `null`. `null` and "empty path" are different
	// results (from == to yields empty, a dead end yields null), so the port
	// returns bool: true = path in `out` (possibly empty), false = Java's null.
	// Graph.buildPath has no call sites in the v4.0.3 tree, so nothing depends on
	// the exact shape yet; the bool keeps the two outcomes distinguishable.
	template <class T>
	static bool buildPath(const spd::ArrayList<T*>& nodes, T* from, T* to, Path<T>& out) {
		(void)nodes;

		Path<T>& path = out;
		path.clear();

		T* room = from;

		// Hoisted out of the loop: one buffer for the whole walk, matching the
		// "allocate once" rule for per-turn pathfinding.
		spd::ArrayList<Node*> edges;

		while (room != to) {
			int min = room->distance();
			T* next = nullptr;

			edges.clear();
			room->edges(edges);

			for (Node* edge : edges) {
				const int distance = edge->distance();
				if (distance < min) {
					min = distance;
					next = static_cast<T*>(edge);
				}
			}

			if (next == nullptr) {
				path.clear(); // Java: return null -- do not hand back a partial path
				return false;
			}
			path.add(next);
			room = next;
		}

		return true;
	}
};

} // namespace utils
} // namespace watabou
} // namespace com
} // namespace game
} // namespace spd
