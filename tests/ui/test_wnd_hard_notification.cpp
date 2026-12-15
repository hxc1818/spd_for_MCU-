// Tests for the SPD windows WndHardNotification port.
//
// WHAT THIS PINS
//  1. The OK button starts disabled with the "(time)" suffix.
//  2. Back is ignored while the countdown runs.
//  3. update() burns Game.elapsed, decreases the countdown once a second has
//     accumulated, re-enables the button at zero and drops the suffix.
//  4. Clicking the enabled button calls buttonPressed() and hides the window.

#include <cstdio>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndHardNotification.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::RedButton;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::TextTitleBar;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndHardNotification;
using spd::game::com::watabou::input::PointerEvent;
using spd::game::com::watabou::noosa::Camera;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Scene;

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

spd::Ref<Scene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<Scene>();
	return g_scene;
}

class ProbeHardNotification : public WndHardNotification {
public:
	ProbeHardNotification(const std::string& title, const std::string& message,
	                      const std::string& button, int time)
	    : WndHardNotification(spd::makeRef<TextTitleBar>(title), message,
	                          button, time) {}

	int pressed = 0;

	RedButton* okay() const { return btnOkay.get(); }
	spd::Ref<RedButton> okayRef() const { return btnOkay; }

	void buttonPressed() override { ++pressed; }
};

void sendPointer(int x, int y, int id, PointerEvent::Type type, int button) {
	PointerEvent::addPointerEvent(
	    spd::makeRef<PointerEvent>(x, y, id, type, button));
	PointerEvent::processPointerEvents();
}

void clickAt(int x, int y) {
	sendPointer(x, y, 0, PointerEvent::Type::DOWN, PointerEvent::LEFT);
	sendPointer(x, y, 0, PointerEvent::Type::UP, PointerEvent::LEFT);
}

void step(Game& game, int frames) {
	game.setFrameDelta(0.2f);
	for (int i = 0; i < frames; ++i) {
		game.render();
	}
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	Game game(sceneFactory, 480, 320);
	game.create();
	game.render();

	check(g_scene != nullptr, "scene created on the first frame");

	auto wnd = spd::makeRef<ProbeHardNotification>("Notice", "Read me", "OK",
	                                               2);
	g_scene->add(wnd);

	RedButton* okay = wnd->okay();
	check(okay != nullptr, "the OK button exists");
	if (okay == nullptr) {
		game.destroy();
		return 1;
	}
	const spd::Ref<RedButton> okayRef = wnd->okayRef();

	// ------------------------------------------------- 1: initial state
	check(okay->text() == "OK (2)", "the button starts with the countdown");
	check(!okay->active, "the button starts disabled");

	wnd->onBackPressed();
	check(wnd->exists, "back is ignored while the countdown runs");

	// -------------------------------------------------- 2: countdown
	step(game, 4);
	check(okay->text() == "OK (2)", "less than a second does not tick");
	check(!okay->active, "the button is still disabled");

	step(game, 2);
	check(okay->text() == "OK (1)", "one second ticks the countdown to 1");

	step(game, 4);
	check(okay->text() == "OK (0)", "another second reaches zero");
	check(!okay->active, "the button is still disabled at zero");

	step(game, 1);
	check(okay->active, "the button enables after the countdown");
	check(okay->text() == "OK", "the enabled button drops the suffix");

	// --------------------------------------------------- 3: click OK
	Camera* cam = wnd->camera();
	check(cam != nullptr, "the notification has a camera");
	if (cam != nullptr) {
		const auto screen = cam->cameraToScreen(
		    okayRef->left() + okayRef->width() / 2.0f,
		    okayRef->top() + okayRef->height() / 2.0f);
		clickAt(screen.x, screen.y);

		check(wnd->pressed == 1, "clicking OK calls buttonPressed()");
		check(!wnd->exists, "clicking OK hides the window");
	}

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wnd_hard_notification: all %d checks passed\n", g_checks);
	return 0;
}
