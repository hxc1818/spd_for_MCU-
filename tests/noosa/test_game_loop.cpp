// Tests for the noosa Game/Scene lifecycle and frame order.
//
// WHAT THIS PINS (the faithful Java Game.render/step/update order)
//  1. render = clear -> draw -> present -> step, and step = (scene switch) ->
//     update. So DRAW of frame N happens BEFORE UPDATE of frame N, and the
//     first frame after a switch draws nothing (the scene did not exist yet).
//  2. A switch destroys the old scene BEFORE creating the new one, runs the
//     SceneChangeCallback around create(), and resets elapsed/timeScale/
//     timeTotal.
//  3. update() processes input BEFORE scene.update(), and Camera.updateAll()
//     runs AFTER scene.update().
//  4. Game.elapsed = timeScale * min(0.2, frameDelta); timeTotal accumulates.
//  5. pause() forwards to Scene.onPause(); finish() records the request.

#include <cstdio>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Gizmo.h"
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

std::vector<std::string> g_log;

class Probe : public noosa::Gizmo {
public:
	explicit Probe(const char* name) : name_(name) {}
	void update() override { g_log.push_back("update:" + name_); }
	void draw() override { g_log.push_back("draw:" + name_); }
private:
	std::string name_;
};

class ProbeCamera : public noosa::Camera {
public:
	ProbeCamera() : Camera(0, 0, 480, 320, 1.0f) {}
	void update() override {
		g_log.push_back("camera");
		Camera::update();
	}
};

class LoopScene : public noosa::Scene {
public:
	explicit LoopScene(const char* n) : name(n) {}

	std::string name;
	spd::Ref<Probe> probe;

	void create() override {
		noosa::Scene::create();
		g_log.push_back("create:" + name);
		if (probe) add(probe);
	}

	void destroy() override {
		g_log.push_back("destroy:" + name);
		noosa::Scene::destroy();
	}

	void onPause() override { g_log.push_back("pause:" + name); }
};

spd::Ref<LoopScene> g_scene;

spd::Ref<noosa::Scene> factoryA() {
	g_scene = spd::makeRef<LoopScene>("A");
	g_scene->probe = spd::makeRef<Probe>("p");
	return g_scene;
}

spd::Ref<noosa::Scene> factoryB() {
	g_scene = spd::makeRef<LoopScene>("B");
	g_scene->probe = spd::makeRef<Probe>("q");
	return g_scene;
}

class TestCallback : public noosa::Game::SceneChangeCallback {
public:
	void beforeCreate() override { g_log.push_back("before"); }
	void afterCreate() override { g_log.push_back("after"); }
};

class KeyProbe : public input::KeyEvent::Listener {
public:
	bool onSignal(const spd::Ref<input::KeyEvent>& event) override {
		if (event && event->code == 42) g_log.push_back("key");
		return false;
	}
};

std::string joined() {
	std::string s;
	for (size_t i = 0; i < g_log.size(); i++) {
		if (i) s += ",";
		s += g_log[i];
	}
	return s;
}

void checkLog(const std::vector<std::string>& want, const char* what) {
	std::string expected;
	for (size_t i = 0; i < want.size(); i++) {
		if (i) expected += ",";
		expected += want[i];
	}
	++g_checks;
	if (joined() != expected) {
		std::fprintf(stderr, "FAIL: %s\n  got:  %s\n  want: %s\n",
		             what, joined().c_str(), expected.c_str());
		++g_failures;
	}
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	noosa::Game game(factoryA, 480, 320);
	game.create();

	// ---------------------------------------------------------------- 1/2
	g_log.clear();
	game.render();  // frame 1: nothing to draw, then switch+create+update
	checkLog({"create:A", "update:p"}, "first frame: create then update, no draw");

	// ---------------------------------------------------------------- 3/4
	auto keyProbe = spd::makeRef<KeyProbe>();
	input::KeyEvent::addKeyListener(keyProbe);

	// Camera added after the switch, so Camera.reset() does not clear it.
	auto probeCam = spd::makeRef<ProbeCamera>();
	noosa::Camera::add(probeCam);

	input::KeyEvent::addKeyEvent(42, true);
	game.setFrameDelta(1.0f / 60.0f);
	g_log.clear();
	game.render();  // frame 2: draw -> key -> update -> camera
	checkLog({"draw:p", "key", "update:p", "camera"},
	         "frame order: draw before input before scene update before camera update");

	checkEq(static_cast<int>(noosa::Game::elapsed * 60.0f + 0.5f), 1,
	        "elapsed = timeScale * frameDelta");

	noosa::Game::timeScale = 3.0f;
	game.render();
	checkEq(static_cast<int>(noosa::Game::elapsed * 60.0f + 0.5f), 3,
	        "elapsed scales with timeScale");
	noosa::Game::timeScale = 1.0f;

	game.setFrameDelta(1.0f);  // clamped to 0.2s
	game.render();
	checkEq(static_cast<int>(noosa::Game::elapsed * 1000.0f + 0.5f), 200,
	        "frame delta is clamped to 200ms");

	// ---------------------------------------------------------------- 2
	TestCallback callback;
	g_log.clear();
	game.setFrameDelta(0.0f);
	noosa::Game::switchScene(factoryB, &callback);
	check(noosa::Game::switchingScene(), "switchingScene is true after switchScene");
	game.render();
	check(!noosa::Game::switchingScene(), "switchingScene is cleared by the next frame");
	// Camera.reset() during the switch also drops probeCam, so no "camera"
	// line appears here.
	checkLog({"draw:p", "destroy:A", "before", "create:B", "after", "update:q"},
	         "scene switch: old draw, destroy, callback, create, update");
	checkEq(static_cast<int>(noosa::Game::timeTotal * 1000.0f), 0,
	        "timeTotal resets on a scene switch");

	// ---------------------------------------------------------------- 5
	g_log.clear();
	game.pause();
	checkLog({"pause:B"}, "pause forwards to the scene");

	check(!game.finished(), "not finished before finish()");
	game.finish();
	check(game.finished(), "finish records the request");

	input::KeyEvent::removeKeyListener(keyProbe);
	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("game_loop: all %d checks passed\n", g_checks);
	return 0;
}
