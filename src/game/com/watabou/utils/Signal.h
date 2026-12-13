// SPD C++17 port -- com.watabou.utils.Signal (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/utils/Signal.java
//
// A tiny listener list with three behaviours that must be preserved exactly:
//
// 1. IDENTITY DEDUPLICATION. `listeners.contains(listener)` on a
//    java.util.LinkedList<Listener<T>> uses Listener.equals, and the Listeners
//    the game registers are anonymous inner classes that do not override equals
//    -- so this is *reference* identity, not value comparison. The port keeps
//    listeners as `Ref<Listener<T>>` and compares the pointers, which is the same
//    thing. Comparing the pointee by value would let two distinct anonymous
//    listeners collapse into one, and key handling would silently drop one.
//
// 2. stackMode. `new Signal<>(true)` (KeyEvent, PointerEvent, ScrollEvent)
//    inserts at the FRONT, so the most recently added listener is called first
//    and can consume the event before older ones see it. `false` appends.
//
// 3. SNAPSHOT + RE-CHECK ON DISPATCH. dispatch() copies the listener array and
//    then, for each entry, re-tests `listeners.contains(listener)` before calling
//    it. That is what makes it safe for a listener to remove itself (or another)
//    during dispatch, and a listener added during dispatch is NOT called for the
//    event in flight. Both are observable; both are reproduced.
//
// `synchronized` is dropped: the port is single-threaded by design (same
// decision as Random.cpp).
#pragma once

#include <cstddef>
#include <vector>

#include "compat/compat.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

template <class T>
class Signal {
public:
	// Java: public interface Listener<T> { boolean onSignal( T t ); }
	//
	// Returns true when the signal has been handled, which stops the dispatch
	// (see dispatch()). The parameter is passed by const reference: for
	// Ref<T> types that is Java's reference pass, and for value types it avoids
	// a copy per listener without changing observable behaviour (no listener
	// mutates the argument).
	class Listener {
	public:
		virtual ~Listener() = default;
		virtual bool onSignal(const T& t) = 0;
	};

	// Java: public Signal() { this( false ); }
	Signal() = default;

	// Java: public Signal( boolean stackMode )
	explicit Signal(bool stackMode) : stackMode_(stackMode) {}

	// Java: public synchronized void add( Listener<T> listener )
	void add(const spd::Ref<Listener>& listener) {
		if (contains(listener)) {
			return;
		}
		if (stackMode_) {
			listeners_.insert(listeners_.begin(), listener);  // addFirst
		} else {
			listeners_.push_back(listener);                   // addLast
		}
	}

	// Java: public synchronized void remove( Listener<T> listener )
	void remove(const spd::Ref<Listener>& listener) {
		for (size_t i = 0; i < listeners_.size(); i++) {
			if (listeners_[i] == listener) {
				listeners_.erase(listeners_.begin() + static_cast<long>(i));
				return;
			}
		}
	}

	// Java: public synchronized void removeAll()
	void removeAll() { listeners_.clear(); }

	// Java: public synchronized void replace( Listener<T> listener )
	void replace(const spd::Ref<Listener>& listener) {
		removeAll();
		add(listener);
	}

	// Java: public synchronized int numListeners()
	int numListeners() const { return static_cast<int>(listeners_.size()); }

	// Java: public synchronized void dispatch( T t )
	//
	// `listeners.toArray(new Listener[0])` is a snapshot of the references;
	// a std::vector<Ref<Listener>> copy reproduces it exactly.
	void dispatch(const T& t) {
		const std::vector<spd::Ref<Listener>> list = listeners_;
		for (size_t i = 0; i < list.size(); i++) {
			// Re-check: a listener removed earlier in this same dispatch must not
			// be called, even though it is still in the snapshot.
			if (!contains(list[i])) {
				continue;
			}
			if (list[i]->onSignal(t)) {
				return;
			}
		}
	}

private:
	bool contains(const spd::Ref<Listener>& listener) const {
		for (size_t i = 0; i < listeners_.size(); i++) {
			if (listeners_[i] == listener) return true;
		}
		return false;
	}

	std::vector<spd::Ref<Listener>> listeners_;
	bool stackMode_ = false;
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
