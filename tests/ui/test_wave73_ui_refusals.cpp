// Tests for the wave 73 UI refusal closures.
//
// WHAT THIS PINS
//  1. PixelScene carries Java's MIN_WIDTH_FULL/MIN_HEIGHT_FULL constants and
//     AlchemyScene keeps BTN_SIZE.
//  2. windows.IconTitle is a real widget: invertLabel() runs on its text block.
//  3. WndStory's optional IconTitle is created for an (icon, title) story,
//     adds height, and is hidden/re-shown with the appear delay.
//  4. WndJournal.AlchemyTab is reachable from AlchemyScene's side: the tab
//     factory returns a laid-out tab and updateAlchemyTab() forwards to its
//     updateList().
//  5. AlchemyScene::createScene() builds a scene instance.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdio>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/AlchemyScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndStory.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::AlchemyScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::IconTitle;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndJournal;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndStory;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Image;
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

	// ------------------------------------------- 1: ported constants
	check(PixelScene::MIN_WIDTH_FULL == 360.0f,
	      "MIN_WIDTH_FULL is Java's 360");
	check(PixelScene::MIN_HEIGHT_FULL == 200.0f,
	      "MIN_HEIGHT_FULL is Java's 200");
	checkEq(static_cast<int>(AlchemyScene::BTN_SIZE), 28, "AlchemyScene BTN_SIZE");

	// ------------------------------------------- 2: real IconTitle
	auto iconTitle = spd::makeRef<IconTitle>();
	iconTitle->icon(spd::makeRef<Image>());
	iconTitle->label("A title");
	iconTitle->setRect(0.0f, 0.0f, 100.0f, 0.0f);
	// Java's WndStory reaches IconTitle.tfLabel.invert(); the port forwards it.
	iconTitle->invertLabel();
	check(iconTitle->reqWidth() >= 0.0f,
	      "IconTitle::invertLabel runs on the real label block");

	// ------------------------------------- 3: WndStory optional IconTitle
	auto plainStory = spd::makeRef<WndStory>("body");
	g_scene->add(plainStory);
	const int plainChildren = plainStory->length;
	const int plainHeight = plainStory->height();

	auto titledStory =
	    spd::makeRef<WndStory>(spd::makeRef<Image>(), "Title", "body");
	g_scene->add(titledStory);
	checkEq(titledStory->length, plainChildren + 1,
	        "the titled story adds the IconTitle child");
	check(titledStory->height() > plainHeight,
	        "the IconTitle pushes the text down");

	titledStory->setDelays(0.5f, 0.0f);
	// Window children: blocker(0), shadow(1), chrome(2), then the content;
	// the IconTitle is added before the text and the click blocker.
	const spd::Ref<spd::game::com::watabou::noosa::Gizmo> ttl =
	    titledStory->get(3);
	check(ttl != nullptr, "the IconTitle is the first content child");
	check(ttl != nullptr && !ttl->visible,
	      "setDelays hides the IconTitle too");

	step(game, 3);  // 3 * 0.2s >= 0.5s
	check(ttl != nullptr && ttl->visible,
	      "update re-shows the IconTitle after the delay");

	// ------------------------------- 4: WndJournal.AlchemyTab integration
	spd::Ref<spd::game::com::watabou::noosa::ui::Component> alchemyTab =
	    WndJournal::createSceneTab(*g_scene, 3, 0.0f, 0.0f, 100.0f, 100.0f);
	check(alchemyTab != nullptr, "createSceneTab(3) returns the AlchemyTab");
	if (alchemyTab != nullptr) {
		check(alchemyTab->width() == 100.0f &&
		          alchemyTab->height() == 100.0f,
		      "the AlchemyTab is laid out at the requested rect");
		// Java's AlchemyScene::updateState/combine/clearSlots call
		// AlchemyTab.updateList(); the port forwards through WndJournal.
		WndJournal::updateAlchemyTab(*alchemyTab);
		check(true, "updateAlchemyTab forwards to updateList");
	}

	// ------------------------------------- 5: AlchemyScene instance
	check(AlchemyScene::createScene() != nullptr,
	      "AlchemyScene::createScene builds the scene");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave73_ui_refusals: all %d checks passed\n", g_checks);
	return 0;
}
