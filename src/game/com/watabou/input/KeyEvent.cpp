// SPD C++17 port -- com.watabou.input.KeyEvent. See KeyEvent.h.
#include "game/com/watabou/input/KeyEvent.h"

#include <vector>

#include "game/com/watabou/input/InputHandler.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace input {

namespace {

utils::Signal<spd::Ref<KeyEvent>>& keySignal() {
	// Java: new Signal<>( true ) -- stack mode, newest listener first.
	static utils::Signal<spd::Ref<KeyEvent>> signal(true);
	return signal;
}

std::vector<spd::Ref<KeyEvent>>& keyEvents() {
	static std::vector<spd::Ref<KeyEvent>> events;
	return events;
}

void emulateClick(int button, bool pressed) {
	if (noosa::Game::inputHandler) {
		noosa::Game::inputHandler->emulateTouch(
		    InputHandler::CONTROLLER_POINTER_ID, button, pressed);
	}
}

}  // namespace

void KeyEvent::addKeyListener(const spd::Ref<Listener>& listener) {
	keySignal().add(listener);
}

void KeyEvent::removeKeyListener(const spd::Ref<Listener>& listener) {
	keySignal().remove(listener);
}

void KeyEvent::clearListeners() {
	keySignal().removeAll();
}

void KeyEvent::addKeyEvent(const spd::Ref<KeyEvent>& event) {
	keyEvents().push_back(event);
}

void KeyEvent::addKeyEvent(int code, bool pressed) {
	keyEvents().push_back(spd::makeRef<KeyEvent>(code, pressed));
}

void KeyEvent::processKeyEvents() {
	if (keyEvents().empty()) {
		return;
	}

	// Snapshot + clear, like the PointerEvent port: Java iterates the live
	// ArrayList and clears it afterwards.
	std::vector<spd::Ref<KeyEvent>> events = keyEvents();
	keyEvents().clear();

	for (const spd::Ref<KeyEvent>& k : events) {
		if (!k) continue;
		const GameAction action = KeyBindings::getActionForKey(*k);
		if (action == GameAction::leftClick()) {
			emulateClick(PointerEvent::LEFT, k->pressed);
			if (KeyBindings::bindingKey) keySignal().dispatch(k);
		} else if (action == GameAction::rightClick()) {
			emulateClick(PointerEvent::RIGHT, k->pressed);
			if (KeyBindings::bindingKey) keySignal().dispatch(k);
		} else if (action == GameAction::middleClick()) {
			emulateClick(PointerEvent::MIDDLE, k->pressed);
			if (KeyBindings::bindingKey) keySignal().dispatch(k);
		} else {
			keySignal().dispatch(k);
		}
	}
}

}  // namespace input
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
