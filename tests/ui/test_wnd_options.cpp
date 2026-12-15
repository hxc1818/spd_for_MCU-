// Tests for the SPD windows WndOptions port.
//
// WHAT THIS PINS
//  1. Landscape uses WIDTH_L (144); the title and message text blocks are
//     added before one full-width RedButton per option.
//  2. The window height is the last button bottom (Java: pos - MARGIN).
//  3. Clicking an option button calls onSelect(index) and hides the window.
//  4. The icon/info seams do not change the default layout (hasIcon and
//     hasInfo are false by default).

#include <cstdio>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::RedButton;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Window;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndOptions;
using spd::game::com::watabou::input::PointerEvent;
using spd::game::com::watabou::noosa::BitmapText;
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

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

spd::Ref<Scene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<Scene>();
	return g_scene;
}

class ProbeOptions : public WndOptions {
public:
	ProbeOptions(const std::string& title, const std::string& message,
	             const std::vector<std::string>& options)
	    : WndOptions(title, message, options) {}

	int selected = -1;

protected:
	void onSelect(int index) override { selected = index; }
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
	check(PixelScene::landscape(), "480x320 is landscape");

	// ------------------------------------------------------ 1: layout
	const std::vector<std::string> options{"Alpha", "Beta", "Gamma"};
	auto wnd = spd::makeRef<ProbeOptions>("Pick", "Choose", options);
	g_scene->add(wnd);

	checkEq(wnd->width(), 144, "landscape uses WIDTH_L");

	auto* title = static_cast<BitmapText*>(wnd->get(3).get());
	auto* message = static_cast<BitmapText*>(wnd->get(4).get());
	check(title != nullptr && title->text() == "Pick",
	      "the title text block is added first");
	check(message != nullptr && message->text() == "Choose",
	      "the message text block follows the title");

	std::vector<spd::Ref<RedButton>> buttons;
	for (int i = 0; i < 3; ++i) {
		auto button = std::static_pointer_cast<RedButton>(wnd->get(5 + i));
		check(button != nullptr, "each option gets a RedButton");
		if (button) {
			check(button->text() == options[static_cast<size_t>(i)],
			      "the button label is the option text");
			check(button->active, "options are enabled by default");
			checkEq(static_cast<int>(button->width()), 144,
			        "an option button is full width");
			checkEq(static_cast<int>(button->height()), 18,
			        "an option button is BUTTON_HEIGHT tall");
			buttons.push_back(button);
		}
	}

	if (buttons.size() == 3) {
		checkEq(wnd->height(),
		        static_cast<int>(buttons[2]->top() + buttons[2]->height()),
		        "window height is the last button bottom");
	}

	// ------------------------------------------------ 2: click an option
	Camera* cam = wnd->camera();
	check(cam != nullptr, "the options window has a camera");
	if (cam != nullptr && !buttons.empty()) {
		const auto screen = cam->cameraToScreen(
		    buttons[0]->left() + buttons[0]->width() / 2.0f,
		    buttons[0]->top() + buttons[0]->height() / 2.0f);
		clickAt(screen.x, screen.y);

		checkEq(wnd->selected, 0, "clicking an option calls onSelect(index)");
		check(!wnd->exists, "selecting an option hides the window");
	}

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wnd_options: all %d checks passed\n", g_checks);
	return 0;
}
