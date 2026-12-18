// Wave 47 lane D -- in-game MenuPane integration and the document flash.
//
// WHAT THIS PINS
//  1. GameScene owns a MenuPane (Java GameScene.java:173, created at :447) on
//     the HUD group, camera uiCamera, placed at the menu bar's right edge.
//  2. The BACK-key listener order on the stack-mode KeyEvent signal:
//     an open Window consumes BACK first and the menu does not also open
//     WndGame; with no window the menu's BACK button opens WndGame and the
//     scene's onBackPressed() fallback is never requested.
//  3. flashForDocument() routes to MenuPane::flashForPage(): the journal
//     button keeps the last document/page pair, and a later call replaces it.
//  4. The menu show/hide state gates its key listener: hidden, BACK falls
//     through to the scene fallback; shown again, BACK is consumed again.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/MenuPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDSettings;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::journal::Document;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::MenuPane;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Window;
using spd::game::com::watabou::input::KeyEvent;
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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got > want ? got - want : want - got;
	if (diff > 0.0001f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

Char* heroAsChar() {
	return Dungeon::hero.get();
}

// The smallest concrete Level (Level is abstract).
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevel";
	}
};

void sendKey(int code, bool pressed) {
	KeyEvent::addKeyEvent(code, pressed);
	KeyEvent::processKeyEvents();
}

// A full BACK press: Buttons run onClick() on the release of a pressed key.
void pressBack() {
	sendKey(HAL_ACT_BACK, true);
	sendKey(HAL_ACT_BACK, false);
}

// The scene fallback factory: counts requests and returns no scene, so a
// requested switch is observable without destroying the live GameScene when
// the request is stepped (Game::step keeps the current scene on a null
// factory result).
int g_fallbackRequests = 0;
spd::Ref<Scene> countingFallback() {
	++g_fallbackRequests;
	return nullptr;
}

// The topmost Window member of the scene, or null.
Window* topWindow(GameScene* scene) {
	if (scene == nullptr) return nullptr;
	for (int i = scene->length - 1; i >= 0; --i) {
		spd::game::com::watabou::noosa::Gizmo* const g = scene->get(i).get();
		if (g != nullptr && Window::isWindow(g)) {
			return static_cast<Window*>(g);
		}
	}
	return nullptr;
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave47_menu: all %d checks passed\n", g_checks);
	return 0;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	const int savedInterfaceSize = SPDSettings::interfaceSize();
	SPDSettings::interfaceSize(2);  // desktop UI: screentop stays 0

	auto level = spd::makeRef<TestLevel>();
	level->setSize(10, 10);
	for (int y = 0; y < 10; ++y) {
		for (int x = 0; x < 10; ++x) {
			const bool border = x == 0 || y == 0 || x == 9 || y == 9;
			level->map[static_cast<size_t>(y * 10 + x)] =
			    border ? Terrain::WALL : Terrain::EMPTY;
		}
	}
	level->map[static_cast<size_t>(1 * 10 + 1)] = Terrain::ENTRANCE;
	level->map[static_cast<size_t>(8 * 10 + 8)] = Terrain::EXIT;
	level->buildFlagMaps();

	Dungeon::hero = spd::makeRef<Hero>();
	Dungeon::hero->pos = 4 * 10 + 5;
	Dungeon::level = level;
	Dungeon::setHeroCharProvider(&heroAsChar);
	Dungeon::depth = 1;
	Dungeon::observe();

	GameScene::setFallbackSceneFactory(&countingFallback);

	Game game(&GameScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);

	// Render past the fade-in.
	for (int frame = 0; frame < 40; ++frame) {
		game.render();
	}

	check(GameScene::scene != nullptr, "GameScene is live");
	check(PixelScene::inGameScene, "GameScene is the in-game scene");

	GameScene* const active = GameScene::scene;
	if (active == nullptr) {
		GameScene::setFallbackSceneFactory(nullptr);
		Dungeon::hero = nullptr;
		Dungeon::setHeroCharProvider(nullptr);
		Dungeon::level = nullptr;
		SPDSettings::interfaceSize(savedInterfaceSize);
		return finish();
	}

	Dungeon::hero->ready_ = true;
	Dungeon::hero->resting = false;

	// -------------------------------------- 1: the scene owns the menu
	MenuPane* const menu = active->menuPane();
	check(menu != nullptr, "GameScene owns a MenuPane");
	check(menu != nullptr && menu->camera() == PixelScene::uiCamera.get(),
	      "the menu uses the ui camera like Java's menu.camera = uiCamera");
	// Inset-free HAL: menuBarMaxLeft = 480 - MenuPane.WIDTH; screentop = 0
	// for the desktop interface (Java clips 1 px only on mobile UI).
	checkNear(menu != nullptr ? menu->left() : -1.0f,
	          480.0f - static_cast<float>(MenuPane::WIDTH),
	          "the menu sits at the right edge of the menu bar");
	checkNear(menu != nullptr ? menu->top() : -1.0f, 0.0f,
	          "the desktop menu starts at the top of the screen");
	check(menu != nullptr && menu->visible && menu->active,
	      "the menu starts visible and active");

	// ------------------------- 2: BACK listener order (window > menu > scene)
	{
		// An open Window is the newest listener. It consumes BACK on press,
		// closes itself, and the menu never sees the key: no WndGame opens.
		auto wnd = spd::makeRef<Window>(80, 50);
		GameScene::show(wnd);
		check(GameScene::showingWindow(), "a window is open");

		pressBack();
		check(!GameScene::showingWindow(),
		      "the window consumed BACK, closed, and the menu opened nothing");
		check(!Game::switchingScene(),
		      "the window did not fall through to the scene fallback");

		// No window now: the menu's BACK button is the next consumer. It
		// opens WndGame (120 wide) and stops the dispatch before the scene.
		pressBack();
		check(GameScene::showingWindow(),
		      "the menu's BACK button opened a window");
		check(!Game::switchingScene(),
		      "the menu consumed BACK before the scene fallback");
		Window* const menuWnd = topWindow(active);
		checkEq(menuWnd != nullptr ? menuWnd->width() : -1, 120,
		        "the menu's BACK button opened WndGame (120 wide)");

		// WndGame is now the newest listener again: BACK closes it.
		pressBack();
		check(!GameScene::showingWindow(), "BACK closed WndGame");
	}

	// ------------------------- 3: flashForDocument routes to the menu
	{
		check(!menu->flashingDocument().has_value(),
		      "the journal button starts unflashed");
		check(!menu->flashingPage().has_value(),
		      "the journal page starts unset");

		// A non-guide document: the guidebook log/status branch is orthogonal
		// to the routing pinned here.
		GameScene::flashForDocument(Document::ALCHEMY_GUIDE, "Alchemy_Page");
		check(menu->flashingDocument().has_value() &&
		          *menu->flashingDocument() == Document::ALCHEMY_GUIDE,
		      "flashForDocument routes the document to the menu");
		check(menu->flashingPage().has_value() &&
		          *menu->flashingPage() == "Alchemy_Page",
		      "flashForDocument routes the page to the menu");

		// A later flash replaces both fields (Java overwrites the pair).
		GameScene::flashForDocument(Document::INTROS, "Sewers_Intro");
		check(menu->flashingDocument().has_value() &&
		          *menu->flashingDocument() == Document::INTROS,
		      "a later flash replaces the document");
		check(menu->flashingPage().has_value() &&
		          *menu->flashingPage() == "Sewers_Intro",
		      "a later flash replaces the page");
	}

	// ------------------------- 4: show/hide state gates the key listener
	{
		// Hidden: the menu button no longer consumes BACK, so the scene's
		// onBackPressed() runs and asks for the fallback scene.
		menu->visible = false;
		pressBack();
		check(Game::switchingScene(),
		      "a hidden menu lets BACK reach the scene fallback");
		// The factory runs on the next step and returns null, so the scene
		// survives; this clears the pending request.
		game.render();
		checkEq(g_fallbackRequests, 1, "the scene fallback was requested");
		check(GameScene::scene == active, "the null fallback keeps the scene");

		// Shown again: the menu consumes BACK again.
		menu->visible = true;
		pressBack();
		check(GameScene::showingWindow(),
		      "a shown menu consumes BACK again");
		pressBack();
		check(!GameScene::showingWindow(), "cleanup closes WndGame");
	}

	game.destroy();
	check(GameScene::scene == nullptr, "destroy() clears GameScene::scene");

	GameScene::setFallbackSceneFactory(nullptr);
	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::level = nullptr;
	SPDSettings::interfaceSize(savedInterfaceSize);

	return finish();
}
