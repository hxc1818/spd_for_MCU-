// Tests for noosa input dispatch (KeyEvent / PointerEvent / PointerArea) and
// the HAL -> noosa bridge, using the headless HAL stub from tests/hal.
//
// WHAT THIS PINS
//  1. Signal semantics are Java's stack-mode Signal: the most recently added
//     listener runs FIRST, a listener returning true consumes the event, and
//     removing a listener during dispatch is safe.
//  2. PointerArea: DOWN sets curEvent, UP calls onPointerUp then onClick,
//     a repeat DOWN for the same pointer becomes the null "drag" event, hover
//     starts once and ends when a handled hover is re-dispatched.
//  3. Blocking: BLOCK_WHEN_ACTIVE stops the event at the front area,
//     NEVER_BLOCK lets the back area see it, ALWAYS_BLOCK blocks even when
//     the area is inactive.
//  4. Scene listens for BACK and calls onBackPressed once, which finishes the
//     Game.
//  5. InputHandler::pollHal turns HAL snapshots into noosa events:
//     pressed actions -> KeyEvent(down), released held bits -> KeyEvent(up),
//     pointer pressed/released/move -> PointerEvent DOWN/UP/drag.

#include <cstdio>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/watabou/input/InputHandler.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/PointerArea.h"
#include "game/com/watabou/noosa/Scene.h"

using namespace spd::game::com::watabou;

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

class TestScene : public noosa::Scene {
public:
	int backCount = 0;

	void create() override { noosa::Scene::create(); }

protected:
	void onBackPressed() override {
		backCount++;
		noosa::Scene::onBackPressed();
	}
};

spd::Ref<TestScene> g_scene;

spd::Ref<noosa::Scene> sceneFactory() {
	g_scene = spd::makeRef<TestScene>();
	return g_scene;
}

class OrderListener : public input::PointerEvent::Listener {
public:
	OrderListener(std::vector<std::string>& log, const char* name, bool consume)
	    : log_(log), name_(name), consume_(consume) {}

	bool onSignal(const spd::Ref<input::PointerEvent>& event) override {
		if (event) {
			log_.push_back(name_);
		} else {
			log_.push_back(std::string(name_) + ":drag");
		}
		return consume_;
	}

private:
	std::vector<std::string>& log_;
	const char* name_;
	bool consume_;
};

class ProbeArea : public noosa::PointerArea {
public:
	ProbeArea(float x, float y, float w, float h) : PointerArea(x, y, w, h) {}

	int downs = 0, ups = 0, clicks = 0, drags = 0;
	int hoverStarts = 0, hoverEnds = 0;

protected:
	void onPointerDown(const spd::Ref<input::PointerEvent>&) override { downs++; }
	void onPointerUp(const spd::Ref<input::PointerEvent>&) override { ups++; }
	void onClick(const spd::Ref<input::PointerEvent>&) override { clicks++; }
	void onDrag(const spd::Ref<input::PointerEvent>&) override { drags++; }
	void onHoverStart(const spd::Ref<input::PointerEvent>&) override { hoverStarts++; }
	void onHoverEnd(const spd::Ref<input::PointerEvent>&) override { hoverEnds++; }
};

void sendPointer(int x, int y, int id, input::PointerEvent::Type type) {
	input::PointerEvent::addPointerEvent(
	    spd::makeRef<input::PointerEvent>(x, y, id, type, input::PointerEvent::LEFT));
	input::PointerEvent::processPointerEvents();
}

void sendHover(int x, int y, bool preHandled) {
	auto ev = spd::makeRef<input::PointerEvent>(
	    x, y, -1, input::PointerEvent::Type::HOVER);
	if (preHandled) ev->handle();
	input::PointerEvent::addPointerEvent(ev);
	input::PointerEvent::processPointerEvents();
}

}  // namespace

int main() {
	noosa::Game::width = 480;
	noosa::Game::height = 320;
	hal_stub_reset_input();

	// ---------------------------------------------------------------- 1
	{
		std::vector<std::string> log;
		auto a = spd::makeRef<OrderListener>(log, "a", false);
		auto b = spd::makeRef<OrderListener>(log, "b", false);
		input::PointerEvent::addPointerListener(a);
		input::PointerEvent::addPointerListener(b);

		sendPointer(1, 1, 0, input::PointerEvent::Type::DOWN);
		check(log.size() == 2 && log[0] == "b" && log[1] == "a",
		      "stack-mode signal: newest listener first");

		log.clear();
		auto c = spd::makeRef<OrderListener>(log, "c", true);
		input::PointerEvent::addPointerListener(c);
		sendPointer(1, 1, 1, input::PointerEvent::Type::DOWN);
		check(log.size() == 1 && log[0] == "c",
		      "a consuming listener stops dispatch");

		input::PointerEvent::clearListeners();
	}

	// ---------------------------------------------------------------- 2
	{
		noosa::Camera::reset();
		auto scene = spd::makeRef<TestScene>();
		scene->create();

		auto area = spd::makeRef<ProbeArea>(10, 10, 20, 20);
		scene->add(area);

		sendPointer(5, 5, 0, input::PointerEvent::Type::DOWN);
		checkEq(area->downs, 0, "DOWN outside the area is ignored");
		sendPointer(5, 5, 0, input::PointerEvent::Type::UP);

		sendPointer(15, 15, 0, input::PointerEvent::Type::DOWN);
		checkEq(area->downs, 1, "DOWN inside calls onPointerDown");

		sendPointer(15, 15, 0, input::PointerEvent::Type::UP);
		checkEq(area->ups, 1, "UP calls onPointerUp");
		checkEq(area->clicks, 1, "UP after DOWN on the same event calls onClick");

		sendHover(15, 15, false);
		checkEq(area->hoverStarts, 1, "hover starts inside");
		sendHover(15, 15, true);
		checkEq(area->hoverEnds, 1, "handled hover ends it");

		// drag: DOWN then a repeat DOWN for the active pointer
		sendPointer(15, 15, 0, input::PointerEvent::Type::DOWN);
		input::PointerEvent::addIfExisting(
		    spd::makeRef<input::PointerEvent>(16, 16, 0, input::PointerEvent::Type::DOWN));
		input::PointerEvent::processPointerEvents();
		checkEq(area->drags, 1, "repeat DOWN becomes the drag signal");
		sendPointer(16, 16, 0, input::PointerEvent::Type::UP);

		area->destroy();
		scene->destroy();
	}

	// ---------------------------------------------------------------- 3
	{
		noosa::Camera::reset();

		auto runBlockTest = [](int frontBlockLevel, bool frontActive,
		                       bool& backReceived) {
			auto scene = spd::makeRef<TestScene>();
			scene->create();
			auto back = spd::makeRef<ProbeArea>(0, 0, 100, 100);
			auto front = spd::makeRef<ProbeArea>(0, 0, 100, 100);
			front->blockLevel = frontBlockLevel;
			front->active = frontActive;
			scene->add(back);
			scene->add(front);  // later member -> listener added later -> called first
			sendPointer(50, 50, 0, input::PointerEvent::Type::DOWN);
			backReceived = back->downs == 1;
			sendPointer(50, 50, 0, input::PointerEvent::Type::UP);
			front->destroy();
			back->destroy();
			scene->destroy();
		};

		bool backReceived = false;
		runBlockTest(noosa::PointerArea::BLOCK_WHEN_ACTIVE, true, backReceived);
		check(!backReceived, "BLOCK_WHEN_ACTIVE stops the event at the front area");

		runBlockTest(noosa::PointerArea::NEVER_BLOCK, true, backReceived);
		check(backReceived, "NEVER_BLOCK lets the back area see the event");

		runBlockTest(noosa::PointerArea::ALWAYS_BLOCK, false, backReceived);
		check(!backReceived, "ALWAYS_BLOCK blocks even when inactive");

		runBlockTest(noosa::PointerArea::BLOCK_WHEN_ACTIVE, false, backReceived);
		check(backReceived, "inactive + BLOCK_WHEN_ACTIVE does not block");
	}

	// ---------------------------------------------------------------- 4
	{
		auto game = noosa::Game(sceneFactory, 480, 320);
		game.create();
		game.render();  // first frame switches to the scene

		check(g_scene != nullptr, "scene factory ran");
		checkEq(g_scene->backCount, 0, "no back press yet");

		hal_stub_reset_input();
		hal_stub_tap(HAL_ACT_BACK);
		noosa::Game::inputHandler->pollHal();
		noosa::Game::inputHandler->processAllEvents();

		checkEq(g_scene->backCount, 1, "BACK reaches the scene");
		check(game.finished(), "onBackPressed finished the game");

		g_scene->destroy();
		game.destroy();
	}

	// ---------------------------------------------------------------- 5
	{
		noosa::Game game(sceneFactory, 480, 320);
		game.create();
		auto& ih = *noosa::Game::inputHandler;

		// pressed action -> key down; held release -> key up
		hal_stub_reset_input();
		hal_stub_set_held(HAL_ACT_N, 1);
		hal_stub_tap(HAL_ACT_N);
		ih.pollHal();
		hal_stub_set_held(HAL_ACT_N, 0);
		ih.pollHal();

		struct KeyProbe : input::KeyEvent::Listener {
			std::vector<std::pair<int, bool>> seen;
			bool onSignal(const spd::Ref<input::KeyEvent>& e) override {
				if (e) seen.emplace_back(e->code, e->pressed);
				return false;
			}
		};
		auto kp = spd::makeRef<KeyProbe>();
		input::KeyEvent::addKeyListener(kp);
		input::KeyEvent::processKeyEvents();
		check(kp->seen.size() == 2, "two key events from press+release");
		if (kp->seen.size() == 2) {
			check(kp->seen[0].first == HAL_ACT_N && kp->seen[0].second,
			      "first is key down");
			check(kp->seen[1].first == HAL_ACT_N && !kp->seen[1].second,
			      "second is key up");
		}
		input::KeyEvent::removeKeyListener(kp);

		// pointer: down -> drag -> up
		struct PtrProbe : input::PointerEvent::Listener {
			std::vector<std::string> seen;
			bool onSignal(const spd::Ref<input::PointerEvent>& e) override {
				if (!e) {
					seen.push_back("drag");
				} else if (e->type == input::PointerEvent::Type::DOWN) {
					seen.push_back("down");
				} else if (e->type == input::PointerEvent::Type::UP) {
					seen.push_back("up");
				} else if (e->type == input::PointerEvent::Type::HOVER) {
					seen.push_back("hover");
				}
				return false;
			}
		};
		auto pp = spd::makeRef<PtrProbe>();
		input::PointerEvent::addPointerListener(pp);

		hal_stub_reset_input();
		hal_stub_set_pointer(10, 10, 1);
		ih.pollHal();
		ih.processAllEvents();

		hal_stub_set_pointer(20, 20, 1);
		ih.pollHal();
		ih.processAllEvents();

		hal_stub_set_pointer(20, 20, 0);
		ih.pollHal();
		ih.processAllEvents();

		hal_stub_set_pointer(30, 30, 0);
		ih.pollHal();
		ih.processAllEvents();

		check(pp->seen.size() == 4, "pointer sequence length");
		if (pp->seen.size() == 4) {
			check(pp->seen[0] == "down", "pointer down");
			check(pp->seen[1] == "drag", "move while down is a drag");
			check(pp->seen[2] == "up", "pointer up");
			check(pp->seen[3] == "hover", "move while up is hover");
		}
		input::PointerEvent::removePointerListener(pp);

		game.destroy();
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("input: all %d checks passed\n", g_checks);
	return 0;
}
