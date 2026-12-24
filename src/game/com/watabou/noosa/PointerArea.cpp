// SPD C++17 port -- com.watabou.noosa.PointerArea. See PointerArea.h.
#include "game/com/watabou/noosa/PointerArea.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

bool PointerArea::Proxy::onSignal(const spd::Ref<input::PointerEvent>& event) {
	if (owner_ == nullptr) return false;
	return owner_->onSignal(event);
}

PointerArea::PointerArea(Visual* target)
    : Visual(0, 0, 0, 0), target(target) {
	proxy_ = spd::makeRef<Proxy>(this);
	input::PointerEvent::addPointerListener(proxy_);
}

PointerArea::PointerArea(const spd::Ref<Visual>& target) : PointerArea(target.get()) {
	targetOwned_ = target;
}

PointerArea::PointerArea(float x, float y, float width, float height)
    : Visual(x, y, width, height) {
	target = this;
	visible = false;

	proxy_ = spd::makeRef<Proxy>(this);
	input::PointerEvent::addPointerListener(proxy_);
}

PointerArea::~PointerArea() {
	if (proxy_) {
		proxy_->invalidate();
		input::PointerEvent::removePointerListener(proxy_);
		proxy_ = nullptr;
	}
}

void PointerArea::destroy() {
	if (proxy_) {
		proxy_->invalidate();
		input::PointerEvent::removePointerListener(proxy_);
		proxy_ = nullptr;
	}
	Visual::destroy();
}

bool PointerArea::onSignal(const spd::Ref<input::PointerEvent>& event) {
	using Type = input::PointerEvent::Type;

	const bool hit = event && target != nullptr &&
	                 target->overlapsScreenPoint(static_cast<int>(event->current.x),
	                                             static_cast<int>(event->current.y));

	const int savedBlockLevel = blockLevel;
	if (!isActive()) {
		return hit && savedBlockLevel == ALWAYS_BLOCK;
	}

	// Keep the proxy alive across virtual callbacks: a button's onClick() (or
	// onPointerUp()) can destroy/hide its owning Window and free `this`.
	const spd::Ref<Proxy> selfGuard = proxy_;

	if (hit) {
		const bool returnValue =
		    (event->type == Type::DOWN || event == curEvent);

		if (event->type == Type::DOWN) {
			if (!curEvent) {
				curEvent = event;
			}
			onPointerDown(event);
		} else if (event->type == Type::UP) {
			const bool wasCur = (curEvent == event);
			onPointerUp(event);
			if (selfGuard && !selfGuard->isAlive()) {
				return returnValue && savedBlockLevel != NEVER_BLOCK;
			}
			if (wasCur && curEvent == event) {
				curEvent = nullptr;
				onClick(event);
			}
			// Java compares with ==, and PointerEvent does not override
			// equals, so this is reference identity. spd::Ref's == on
			// shared_ptr is the same identity comparison.
		} else if (event->type == Type::CANCEL) {
			const bool wasCur = (curEvent == event);
			onPointerUp(event);
			if (selfGuard && !selfGuard->isAlive()) {
				return returnValue && savedBlockLevel != NEVER_BLOCK;
			}
			if (wasCur && curEvent == event) {
				curEvent = nullptr;
			}
		} else if (event->type == Type::HOVER) {
			if (event->handled && hovered) {
				hovered = false;
				onHoverEnd(event);
			} else if (!event->handled && !hovered) {
				hovered = true;
				onHoverStart(event);
			}
			event->handle();
		}

		return returnValue && savedBlockLevel != NEVER_BLOCK;
	} else {
		if (!event && curEvent) {
			onDrag(curEvent);
		} else if (curEvent &&
		           (event->type == Type::UP || event->type == Type::CANCEL)) {
			const bool wasCur = (curEvent == event);
			onPointerUp(event);
			if (selfGuard && !selfGuard->isAlive()) {
				return false;
			}
			if (wasCur) {
				curEvent = nullptr;
			}
		} else if (event && event->type == Type::HOVER && hovered) {
			hovered = false;
			onHoverEnd(event);
		}
		return false;
	}
}

void PointerArea::onPointerDown(const spd::Ref<input::PointerEvent>&) {}
void PointerArea::onPointerUp(const spd::Ref<input::PointerEvent>&) {}
void PointerArea::onClick(const spd::Ref<input::PointerEvent>&) {}
void PointerArea::onDrag(const spd::Ref<input::PointerEvent>&) {}
void PointerArea::onHoverStart(const spd::Ref<input::PointerEvent>&) {}
void PointerArea::onHoverEnd(const spd::Ref<input::PointerEvent>&) {}

void PointerArea::reset() {
	curEvent = nullptr;
}

void PointerArea::givePointerPriority() {
	if (!proxy_) return;
	input::PointerEvent::removePointerListener(proxy_);
	input::PointerEvent::addPointerListener(proxy_);
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
