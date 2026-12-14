// SPD C++17 port -- com.watabou.input.PointerEvent. See PointerEvent.h.
#include "game/com/watabou/input/PointerEvent.h"

#include <algorithm>

#include "game/com/watabou/input/InputHandler.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace input {

namespace {

utils::Signal<spd::Ref<PointerEvent>>& pointerSignal() {
	static utils::Signal<spd::Ref<PointerEvent>> signal(true);
	return signal;
}

std::vector<spd::Ref<PointerEvent>>& pointerEvents() {
	static std::vector<spd::Ref<PointerEvent>> events;
	return events;
}

std::map<int, spd::Ref<PointerEvent>>& activePointers() {
	static std::map<int, spd::Ref<PointerEvent>> pointers;
	return pointers;
}

utils::PointF& lastHoverPos() {
	static utils::PointF pos;
	return pos;
}

}  // namespace

PointerEvent::PointerEvent(int x, int y, int id, Type type)
    : PointerEvent(x, y, id, type, NONE) {}

PointerEvent::PointerEvent(int x, int y, int id, Type type, int button)
    : start(static_cast<float>(x), static_cast<float>(y)),
      current(static_cast<float>(x), static_cast<float>(y)),
      id(id),
      type(type),
      button(button) {}

void PointerEvent::update(const PointerEvent& other) {
	current.set(other.current);
}

void PointerEvent::update(int x, int y) {
	current.set(static_cast<float>(x), static_cast<float>(y));
}

PointerEvent& PointerEvent::up() {
	if (type == Type::DOWN) type = Type::UP;
	return *this;
}

PointerEvent& PointerEvent::cancel() {
	if (type == Type::DOWN) type = Type::CANCEL;
	return *this;
}

PointerEvent& PointerEvent::handle() {
	handled = true;
	return *this;
}

void PointerEvent::addPointerListener(const spd::Ref<Listener>& listener) {
	pointerSignal().add(listener);
}

void PointerEvent::removePointerListener(const spd::Ref<Listener>& listener) {
	pointerSignal().remove(listener);
}

void PointerEvent::clearListeners() {
	pointerSignal().removeAll();
}

utils::PointF PointerEvent::currentHoverPos() {
	utils::PointF& pos = lastHoverPos();
	if (pos.x == 0 && pos.y == 0) {
		// Java: lastHoverPos.set(Game.width/2, Game.height/2).
		pos.x = static_cast<float>(noosa::Game::width) / 2.0f;
		pos.y = static_cast<float>(noosa::Game::height) / 2.0f;
	}
	return pos;
}

void PointerEvent::setHoverPos(const utils::PointF& pos) {
	lastHoverPos().set(pos);
}

void PointerEvent::addPointerEvent(const spd::Ref<PointerEvent>& event) {
	pointerEvents().push_back(event);
}

void PointerEvent::addIfExisting(const spd::Ref<PointerEvent>& event) {
	if (!event) return;
	if (activePointers().count(event->id) != 0) {
		pointerEvents().push_back(event);
	}
}

void PointerEvent::processPointerEvents() {
	if (pointerEvents().empty()) {
		return;
	}

	// Snapshot: Java iterates the live ArrayList, but a listener that appends
	// during dispatch would hit ConcurrentModificationException there, so a
	// snapshot is the same observable behaviour without the UB of mutating a
	// vector mid-iteration. The live list is cleared before dispatch, which
	// also preserves Java's property that events queued by emulateDrag() (after
	// its clear) survive to the next frame.
	std::vector<spd::Ref<PointerEvent>> events = pointerEvents();
	pointerEvents().clear();

	// Handle hover events separately first: they may add drag events.
	bool hovered = false;
	for (const spd::Ref<PointerEvent>& p : events) {
		if (p && p->type == Type::HOVER) {
			lastHoverPos().set(p->current);
			pointerSignal().dispatch(p);
			hovered = true;
		}
	}

	for (const spd::Ref<PointerEvent>& p : events) {
		if (!p || p->type == Type::HOVER) {
			continue;
		}
		clearKeyboardThisPress = true;
		auto existingIt = activePointers().find(p->id);
		if (existingIt != activePointers().end()) {
			spd::Ref<PointerEvent> existing = existingIt->second;
			existing->current.set(p->current);
			if (existing->type == p->type) {
				// Same type again: the drag signal is a null event.
				pointerSignal().dispatch(spd::Ref<PointerEvent>());
			} else if (p->type == Type::DOWN) {
				pointerSignal().dispatch(existing);
			} else if (p->type == Type::UP) {
				activePointers().erase(existing->id);
				existing->up();
				pointerSignal().dispatch(existing);
			} else if (p->type == Type::CANCEL) {
				activePointers().erase(existing->id);
				existing->cancel();
				pointerSignal().dispatch(existing);
			}
		} else {
			if (p->type == Type::DOWN) {
				activePointers()[p->id] = p;
			}
			pointerSignal().dispatch(p);
		}
		// Java hides the on-screen keyboard here (Game.platform). Not ported:
		// the HAL has no keyboard-visibility primitive.
	}

	// Java: if hovered and a controller pointer is active, emulate a drag.
	// Controller input is not ported (hal.h has none), so nothing to do.
	(void)hovered;
}

}  // namespace input
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
