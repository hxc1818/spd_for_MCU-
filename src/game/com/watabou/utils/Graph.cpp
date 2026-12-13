// SPD C++17 port -- com.watabou.utils.Graph (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/utils/Graph.java
//
// Everything here is out-of-line for the two non-template pieces only: the FIFO
// queue used by buildDistanceMap and the single shared instance of it. The
// algorithms themselves are templates in Graph.h because they are generic over
// the Node implementor (Java's `<T extends Node>`), and C++ cannot put a template
// body in a .cpp without explicit instantiation for every T.
//
// WHY A SHARED QUEUE: the Java version allocates `new LinkedList<>()` on every
// buildDistanceMap call. RegularPainter calls it up to four times per level while
// hiding doors, and MiningLevelPainter once more, so the allocation is real but
// the queue is strictly scratch. One instance keeps its capacity and is cleared
// per call. This is the one deviation, and it is not observable: the queue is
// empty at entry and at exit of every buildDistanceMap call, so no state leaks
// between calls.
#include "game/com/watabou/utils/Graph.h"

#include <cstddef>
#include <cstdint>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

namespace detail {

// Java LinkedList.poll(): removeFirst(), or null when empty. The call site in
// buildDistanceMap guards with isEmpty(), so this never sees an empty queue.
Node* NodeQueue::poll() {
	if (head_ >= buf_.size()) return nullptr;
	Node* n = buf_[head_++];
	// Compact once the consumed prefix dominates, so a long-lived queue does not
	// grow without bound across calls. Cheap: at most one memmove per call.
	if (head_ > 32 && head_ * 2 >= buf_.size()) {
		buf_.erase(buf_.begin(), buf_.begin() + static_cast<std::ptrdiff_t>(head_));
		head_ = 0;
	}
	return n;
}

NodeQueue& scratchQueue() {
	static NodeQueue q;
	return q;
}

} // namespace detail

} // namespace utils
} // namespace watabou
} // namespace com
} // namespace game
} // namespace spd
