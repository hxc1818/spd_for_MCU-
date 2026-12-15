// SPD C++17 port -- com.watabou.input.ScrollEvent (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/input/ScrollEvent.java
//
// Scroll-wheel events are queued by the platform layer and dispatched once per
// frame by processScrollEvents(). Listeners (ScrollArea) are a stack-mode
// Signal: the newest listener runs first and a listener returning true stops
// the dispatch.
//
// `synchronized` is dropped: the port is single-threaded by design (the same
// decision as Signal.h / Random.cpp).
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Signal.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace input {

class ScrollEvent {
public:
	using Listener = utils::Signal<spd::Ref<ScrollEvent>>::Listener;

	// Java: public PointF pos; public float amount;
	utils::PointF pos;
	float amount = 0;

	ScrollEvent(const utils::PointF& mousePos, float amount);

	// ---- static members (Java's Static members section) ----
	static void addScrollListener(const spd::Ref<Listener>& listener);
	static void removeScrollListener(const spd::Ref<Listener>& listener);
	static void clearListeners();

	static void addScrollEvent(const spd::Ref<ScrollEvent>& event);
	static void processScrollEvents();
};

}  // namespace input
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
