// Wave 62 lane C: the remaining window creation sites go through
// PixelScene::makeRestorableWindow<T>().
//
// WHAT THIS PINS
//  1. GameScene::openGameWindow() (GameScene.cpp, WndGame site) creates its
//     window through the restore factory: a live GameScene with no windows
//     saves an empty bundle, and after the call saveWindows() has exactly the
//     one window, so the site is recorded for restore.
//  2. GameScene::examineCell(hero cell) (the examineObject WndHero site)
//     does the same for WndHero.
//  3. The saved WndHero is rebuilt as a FRESH instance by restoreWindows()
//     and the bundle is consumed.
//  4. The argument-taking limitation: WndMetamorphReplace's zero-arg restore
//     constructor rebuilds from INSTANCE, which only the (talent, tier)
//     constructor sets. With no INSTANCE the factory-made window has nothing
//     to rebuild and hides itself - the reason TalentButton.cpp keeps the
//     argument constructor (a TODO seam there).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit, following
// tests/ui/test_wave61_window_restore.cpp and tests/scenes/test_wave47_menu.cpp.

#include <cstddef>
#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMetamorphReplace.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Scene.h"

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;
namespace windows = spdn::windows;
namespace ui = spdn::ui;
using spdn::Dungeon;
using spdn::actors::Char;
using spdn::actors::hero::Hero;
using spdn::levels::Level;
using spdn::levels::Terrain;
using spdn::scenes::GameScene;
using spdn::scenes::PixelScene;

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

void step(const char* what) {
	std::printf("[wave62c] %s\n", what);
	std::fflush(stdout);
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave62 window sites: all %d checks passed\n", g_checks);
	return 0;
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

int windowCount(noosa::Scene* scene) {
	int count = 0;
	if (scene == nullptr) return 0;
	for (int i = 0; i < scene->length; ++i) {
		const spd::Ref<noosa::Gizmo> member = scene->get(i);
		if (member != nullptr && ui::Window::isWindow(member.get())) {
			++count;
		}
	}
	return count;
}

// Closes the topmost Window through its own onBackPressed() without depending
// on key-listener ordering (hide() also removes it from the scene).
void closeTopWindow(GameScene* scene) {
	if (scene == nullptr) return;
	for (int i = scene->length - 1; i >= 0; --i) {
		noosa::Gizmo* const g = scene->get(i).get();
		if (g != nullptr && ui::Window::isWindow(g)) {
			static_cast<ui::Window*>(g)->onBackPressed();
			return;
		}
	}
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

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

	noosa::Game game(&GameScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);

	// Render past the fade-in.
	for (int frame = 0; frame < 40; ++frame) {
		game.render();
	}

	check(GameScene::scene != nullptr, "GameScene is live");
	if (GameScene::scene == nullptr) {
		game.destroy();
		Dungeon::hero = nullptr;
		Dungeon::setHeroCharProvider(nullptr);
		Dungeon::level = nullptr;
		return finish();
	}
	GameScene* const active = GameScene::scene;

	// --------------------------------- 1: the WndGame site (openGameWindow)
	step("openGameWindow: WndGame is recorded for restore");
	active->saveWindows();
	checkEq(PixelScene::savedWindowCount(), 0,
	        "a freshly booted GameScene has no restorable windows");

	GameScene::openGameWindow();
	check(GameScene::showingWindow(), "the game menu opens");
	active->saveWindows();
	checkEq(PixelScene::savedWindowCount(), 1,
	        "WndGame opened by openGameWindow() is saved");
	closeTopWindow(active);
	check(!GameScene::showingWindow(), "back closes the game menu");

	// ------------------------------- 2: the WndHero site (examineObject)
	step("examineCell(hero): WndHero is recorded for restore");
	Dungeon::level->visited[static_cast<size_t>(Dungeon::hero->pos)] = 1;
	GameScene::examineCell(Dungeon::hero->pos);
	check(GameScene::showingWindow(), "the hero cell opens WndHero");
	active->saveWindows();
	checkEq(PixelScene::savedWindowCount(), 1,
	        "WndHero opened by examineObject() is saved");

	// ---------------------- 3: the bundle restores a fresh WndHero
	step("restoreWindows: the saved WndHero is rebuilt");
	closeTopWindow(active);
	check(!GameScene::showingWindow(), "the original WndHero is closed");
	const int before = windowCount(active);
	active->restoreWindows();
	checkEq(PixelScene::savedWindowCount(), 0, "the bundle is consumed");
	checkEq(windowCount(active), before + 1,
	        "the saved WndHero was rebuilt as a window");
	closeTopWindow(active);

	game.destroy();
	check(GameScene::scene == nullptr, "destroy() clears GameScene::scene");

	// ----------------- 4: the argument-taking limitation (TalentButton)
	step("WndMetamorphReplace: the zero-arg factory cannot rebuild state");
	windows::WndMetamorphReplace::INSTANCE = nullptr;
	const spd::Ref<ui::Window> pinned =
	    PixelScene::makeRestorableWindow<windows::WndMetamorphReplace>();
	check(pinned != nullptr, "the WndMetamorphReplace factory exists");
	check(pinned != nullptr && !pinned->exists,
	      "without INSTANCE the restore constructor hides itself");
	check(windows::WndMetamorphReplace::INSTANCE == nullptr,
	      "nothing was rebuilt for the pinned (talent, tier) state");

	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::level = nullptr;

	return finish();
}
