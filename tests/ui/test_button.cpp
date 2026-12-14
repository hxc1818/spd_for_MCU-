// Tests for the SPD ui Button port.
//
// WHAT THIS PINS
//  1. A Button in a headless Game/Scene lays its PointerArea over its own
//     rectangle: a left click inside runs down/up/click, a click outside does
//     nothing.
//  2. Right and middle clicks reach onRightClick/onMiddleClick, and an unset
//     (NONE) button falls back to the left-click hook.
//  3. Holding the pointer past Button::longClick fires onLongClick across
//     update() calls and suppresses the regular click on release.
//  4. A bound key action matching keyAction() drives the same press/release/
//     click hooks.
//  5. destroy() detaches both the pointer area and the key listener, so later
//     events cannot reach the hooks.

#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/watabou/input/GameAction.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"

using namespace spd::game::com::watabou;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Button;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

spd::Ref<noosa::Scene> g_scene;

spd::Ref<noosa::Scene> sceneFactory() {
	g_scene = spd::makeRef<noosa::Scene>();
	return g_scene;
}

// Counts the Button hooks so the test can observe exactly which one ran.
class ProbeButton : public Button {
public:
	explicit ProbeButton(input::GameAction action = input::GameAction::none())
	    : action_(action) {}

	int downs = 0;
	int ups = 0;
	int lefts = 0;
	int rights = 0;
	int middles = 0;
	int longs = 0;
	bool longResult = true;

protected:
	void onPointerDown() override { ++downs; }
	void onPointerUp() override { ++ups; }
	void onClick() override { ++lefts; }
	void onRightClick() override { ++rights; }
	void onMiddleClick() override { ++middles; }
	bool onLongClick() override {
		++longs;
		return longResult;
	}
	input::GameAction keyAction() override { return action_; }

private:
	input::GameAction action_;
};

void sendPointer(int x, int y, int id, input::PointerEvent::Type type,
                 int button) {
	input::PointerEvent::addPointerEvent(
	    spd::makeRef<input::PointerEvent>(x, y, id, type, button));
	input::PointerEvent::processPointerEvents();
}

void clickPointer(int x, int y, int button) {
	sendPointer(x, y, 0, input::PointerEvent::Type::DOWN, button);
	sendPointer(x, y, 0, input::PointerEvent::Type::UP, button);
}

void sendKey(int code, bool pressed) {
	input::KeyEvent::addKeyEvent(code, pressed);
	input::KeyEvent::processKeyEvents();
}

}  // namespace

int main() {
	noosa::Game game(sceneFactory, 480, 320);
	game.create();
	game.render();  // first frame: Camera.reset() + the scene is created

	check(g_scene != nullptr, "scene factory ran");
	check(noosa::Camera::main && noosa::Camera::main->zoom == 1.0f,
	      "Camera.main exists at zoom 1");

	Button::longClick = 0.5f;

	auto button = spd::makeRef<ProbeButton>();
	g_scene->add(button);
	button->init();
	button->setRect(10.0f, 10.0f, 40.0f, 20.0f);
	check(!button->isPressed(), "a new button is not pressed");

	// ------------------------------------------------ 1: left click / bounds
	clickPointer(20, 20, input::PointerEvent::LEFT);
	checkEq(button->downs, 1, "left DOWN inside calls onPointerDown");
	checkEq(button->ups, 1, "left UP inside calls onPointerUp");
	checkEq(button->lefts, 1, "left UP inside calls onClick");
	check(!button->isPressed(), "click clears the pressed state");

	clickPointer(5, 5, input::PointerEvent::LEFT);
	checkEq(button->downs, 1, "click outside does not call onPointerDown");
	checkEq(button->ups, 1, "click outside does not call onPointerUp");
	checkEq(button->lefts, 1, "click outside does not call onClick");

	// ------------------------------------------- 2: right / middle / default
	clickPointer(20, 20, input::PointerEvent::RIGHT);
	checkEq(button->rights, 1, "right click calls onRightClick");
	checkEq(button->lefts, 1, "right click does not call onClick");

	clickPointer(20, 20, input::PointerEvent::MIDDLE);
	checkEq(button->middles, 1, "middle click calls onMiddleClick");
	checkEq(button->lefts, 1, "middle click does not call onClick");

	clickPointer(20, 20, input::PointerEvent::NONE);
	checkEq(button->lefts, 2, "NONE behaves like a left click");

	// ------------------------------------------------------- 3: long click
	const int longsBefore = button->longs;
	const int leftsBefore = button->lefts;

	sendPointer(20, 20, 0, input::PointerEvent::Type::DOWN,
	            input::PointerEvent::LEFT);
	check(button->isPressed(), "pointer DOWN marks the button pressed");

	noosa::Game::elapsed = 0.3f;
	button->update();
	checkEq(button->longs, longsBefore, "no long click before the threshold");

	noosa::Game::elapsed = 0.3f;
	button->update();
	checkEq(button->longs, longsBefore + 1, "long click at the threshold");
	check(!button->isPressed(), "long click clears the pressed state");

	sendPointer(20, 20, 0, input::PointerEvent::Type::UP,
	            input::PointerEvent::LEFT);
	checkEq(button->lefts, leftsBefore, "long click suppresses the release click");

	// ------------------------------------------------------- 4: key action
	const input::GameAction action =
	    input::GameAction::registerAction("test_button_action");
	const int keyCode = 100000;
	input::KeyBindings::bind(keyCode, action);

	auto keyButton = spd::makeRef<ProbeButton>(action);
	g_scene->add(keyButton);
	keyButton->init();
	keyButton->setRect(100.0f, 10.0f, 40.0f, 20.0f);

	sendKey(keyCode + 1, true);
	sendKey(keyCode + 1, false);
	checkEq(keyButton->downs, 0, "an unbound key does not press the button");

	sendKey(keyCode, true);
	checkEq(keyButton->downs, 1, "bound key DOWN calls onPointerDown");
	check(keyButton->isPressed(), "bound key DOWN marks the button pressed");

	sendKey(keyCode, false);
	checkEq(keyButton->ups, 1, "bound key UP calls onPointerUp");
	checkEq(keyButton->lefts, 1, "bound key UP calls onClick");
	check(!keyButton->isPressed(), "bound key UP clears the pressed state");

	keyButton->destroy();

	// ---------------------------------------------------------- 5: destroy
	auto doomed = spd::makeRef<ProbeButton>(action);
	g_scene->add(doomed);
	doomed->init();
	doomed->setRect(200.0f, 10.0f, 40.0f, 20.0f);
	doomed->destroy();

	sendPointer(210, 20, 0, input::PointerEvent::Type::DOWN,
	            input::PointerEvent::LEFT);
	sendPointer(210, 20, 0, input::PointerEvent::Type::UP,
	            input::PointerEvent::LEFT);
	sendKey(keyCode, true);
	sendKey(keyCode, false);

	checkEq(doomed->downs, 0, "destroy detaches the pointer listener");
	checkEq(doomed->ups, 0, "destroy detaches the pointer release");
	checkEq(doomed->lefts, 0, "destroy detaches the pointer click");
	check(!doomed->isPressed(), "destroy leaves the button unpressed");

	input::KeyBindings::unbind(keyCode);

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("button: all %d checks passed\n", g_checks);
	return 0;
}
