// SPD C++17 port -- com.watabou.noosa.ScrollArea. See ScrollArea.h.
#include "game/com/watabou/noosa/ScrollArea.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

bool ScrollArea::Proxy::onSignal(const spd::Ref<input::ScrollEvent>& event) {
	if (owner_ == nullptr) return false;
	return owner_->onScrollSignal(event);
}

ScrollArea::ScrollArea(Visual* target) : PointerArea(target) {
	registerScrollListener();
}

ScrollArea::ScrollArea(const spd::Ref<Visual>& target) : PointerArea(target) {
	registerScrollListener();
}

ScrollArea::ScrollArea(float x, float y, float width, float height)
    : PointerArea(x, y, width, height) {
	registerScrollListener();
}

ScrollArea::~ScrollArea() {
	if (scrollProxy_) {
		input::ScrollEvent::removeScrollListener(scrollProxy_);
		scrollProxy_ = nullptr;
	}
}

void ScrollArea::registerScrollListener() {
	scrollProxy_ = spd::makeRef<Proxy>(this);
	input::ScrollEvent::addScrollListener(scrollProxy_);
}

void ScrollArea::destroy() {
	// Java: super.destroy(); ScrollEvent.removeScrollListener( scrollListener ).
	PointerArea::destroy();
	if (scrollProxy_) {
		input::ScrollEvent::removeScrollListener(scrollProxy_);
		scrollProxy_ = nullptr;
	}
}

bool ScrollArea::onScrollSignal(const spd::Ref<input::ScrollEvent>& event) {
	const bool hit = event && target != nullptr &&
	                 target->overlapsScreenPoint(static_cast<int>(event->pos.x),
	                                             static_cast<int>(event->pos.y));

	if (!isActive()) {
		return hit && blockLevel == ALWAYS_BLOCK;
	}

	if (hit) {
		onScroll(event);
		return true;
	}
	return false;
}

void ScrollArea::onScroll(const spd::Ref<input::ScrollEvent>&) {}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
