// SPD C++17 port -- com.watabou.input.ScrollEvent. See ScrollEvent.h.
#include "game/com/watabou/input/ScrollEvent.h"

#include <vector>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace input {

namespace {

utils::Signal<spd::Ref<ScrollEvent>>& scrollSignal() {
	// Java: new Signal<>( true ) -- stack mode, newest listener first.
	static utils::Signal<spd::Ref<ScrollEvent>> signal(true);
	return signal;
}

// Java: private static ArrayList<ScrollEvent> scrollEvents.
std::vector<spd::Ref<ScrollEvent>>& scrollEvents() {
	static std::vector<spd::Ref<ScrollEvent>> events;
	return events;
}

}  // namespace

ScrollEvent::ScrollEvent(const utils::PointF& mousePos, float amount)
    : pos(mousePos), amount(amount) {}

void ScrollEvent::addScrollListener(const spd::Ref<Listener>& listener) {
	scrollSignal().add(listener);
}

void ScrollEvent::removeScrollListener(const spd::Ref<Listener>& listener) {
	scrollSignal().remove(listener);
}

void ScrollEvent::clearListeners() {
	scrollSignal().removeAll();
}

void ScrollEvent::addScrollEvent(const spd::Ref<ScrollEvent>& event) {
	scrollEvents().push_back(event);
}

void ScrollEvent::processScrollEvents() {
	if (scrollEvents().empty()) {
		return;
	}

	// Snapshot + clear before dispatch, exactly like the PointerEvent and
	// KeyEvent ports: Java iterates the live ArrayList (adding to it from a
	// listener would be a ConcurrentModificationException) and clears it
	// after the loop.
	std::vector<spd::Ref<ScrollEvent>> events = scrollEvents();
	scrollEvents().clear();

	for (const spd::Ref<ScrollEvent>& k : events) {
		scrollSignal().dispatch(k);
	}
}

}  // namespace input
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
