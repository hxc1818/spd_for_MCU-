// Tests for the GameScene M1 skeleton.
//
// WHAT THIS PINS
//  1. Bail-out: with no hero/level, create() requests the fallback scene and
//     leaves GameScene::scene null; the fallback is installed next frame.
//  2. Active scene: a concrete 10x10 Level plus Hero (observed first, as
//     Java's switchLevel does) boot a GameScene with the ordered groups
//     (terrain/heaps/mobs/effects/fog/ui), placeholder tilemap, hero marker
//     and HUD.
//  3. Modal helpers: show()/showingWindow() and the back key closing a
//     Window.
//  4. ready()/isReady(), flash() bookkeeping and updateMap() rebuilding the
//     tilemap from the level map.
//  5. destroy() clears the static scene pointer and inGameScene.

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/FogOfWar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Renderer.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Window;
using spd::game::com::watabou::input::KeyEvent;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Renderer;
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

spd::Ref<Scene> g_fallbackScene;

// Dungeon.hero as a Char: Actor::init() (GameScene::create seeds the scheduler
// now) adds the hero, and Mob::onAdd() asks for the hero through
// Dungeon::heroChar(). A live run installs this provider in Dungeon::newGame();
// this test builds its hero directly, so it installs the same seam.
Char* heroAsChar() {
	return Dungeon::hero.get();
}

// Consumes PixelScene::noFade exactly like a real scene's first fadeIn() so
// the next test starts from a clean fade state.
class FallbackScene : public PixelScene {
public:
	void create() override {
		PixelScene::create();
		fadeIn();
	}
};

spd::Ref<Scene> fallbackFactory() {
	g_fallbackScene = spd::makeRef<FallbackScene>();
	return g_fallbackScene;
}

// The smallest concrete Level: Level is abstract (build/createMobs/
// createItems), so the scene test needs its own subclass.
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

bool anyPixelPainted(Renderer* renderer) {
	if (renderer == nullptr) return false;
	for (int y = 0; y < renderer->height(); ++y) {
		for (int x = 0; x < renderer->width(); ++x) {
			if (renderer->pixelAt(x, y) != 0) return true;
		}
	}
	return false;
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("game_scene: all %d checks passed\n", g_checks);
	return 0;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// ------------------------------------------------ 1: bail-out guard
	{
		Dungeon::hero = nullptr;
		Dungeon::level = nullptr;
		GameScene::setFallbackSceneFactory(fallbackFactory);
		g_fallbackScene = nullptr;

		Game game(&GameScene::createScene, 480, 320);
		game.create();
		game.setFrameDelta(1.0f / 60.0f);
		game.render();

		check(GameScene::scene == nullptr,
		      "bail-out leaves GameScene::scene null");
		check(!PixelScene::inGameScene, "bail-out clears inGameScene");
		check(Game::switchingScene(),
		      "bail-out requests the fallback scene switch");

		game.render();
		check(g_fallbackScene != nullptr, "the fallback scene was created");
		check(GameScene::scene == nullptr,
		      "the fallback does not set GameScene::scene");

		game.destroy();
		g_fallbackScene = nullptr;
	}

	// --------------------------------------------- 2: active scene boot
	GameScene::setFallbackSceneFactory(nullptr);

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
	level->map[static_cast<size_t>(2 * 10 + 2)] = Terrain::WATER;
	level->buildFlagMaps();

	Dungeon::level = level;
	Dungeon::hero = spd::makeRef<Hero>();
	Dungeon::hero->pos = 4 * 10 + 5;
	Dungeon::setHeroCharProvider(&heroAsChar);
	Dungeon::depth = 1;

	// Java's switchLevel always observes before the GameScene boots, so the
	// fog layer's first update (GameScene::create calls updateFog()) sees a
	// populated heroFOV. Without it every cell is unknown and the fog is an
	// opaque black layer over the whole map.
	Dungeon::observe();

	Game game(&GameScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);

	// Render past the 0.25 s fade-in.
	for (int frame = 0; frame < 40; ++frame) {
		game.render();
	}

	check(GameScene::scene != nullptr, "the active scene registers itself");
	check(PixelScene::inGameScene, "the active scene is an in-game scene");

	Renderer* renderer = Game::renderer();
	check(renderer != nullptr, "the headless renderer exists");
	check(anyPixelPainted(renderer), "the placeholder scene paints pixels");

	if (GameScene::scene == nullptr || renderer == nullptr) {
		game.destroy();
		Dungeon::hero = nullptr;
		Dungeon::setHeroCharProvider(nullptr);
		Dungeon::level = nullptr;
		GameScene::setFallbackSceneFactory(nullptr);
		return finish();
	}

	GameScene* active = GameScene::scene;
	check(active->terrain != nullptr, "terrain group exists");
	check(active->heaps != nullptr, "heaps group exists");
	check(active->mobs != nullptr, "mobs group exists");
	check(active->effects != nullptr, "effects group exists");
	check(active->uiGroup != nullptr, "ui group exists");
	check(active->get(0).get() == active->terrain.get(),
	      "terrain is the first group");
	check(active->get(1).get() == active->heaps.get(),
	      "heaps is the second group");
	check(active->get(2).get() == active->mobs.get(),
	      "mobs is the third group");
	check(active->get(3).get() == active->effects.get(),
	      "effects is the fourth group");
	// Java adds the fog layer after the world groups and before the HUD/UI
	// (GameScene.java:340 vs the UI groups at :464+), so it is the fifth.
	check(active->fogLayer() != nullptr, "the fog layer exists");
	check(active->get(4).get() ==
	          static_cast<spd::game::com::watabou::noosa::Gizmo*>(
	              active->fogLayer().get()),
	      "fog is the fifth group");
	check(active->get(5).get() == active->uiGroup.get(),
	      "ui group is the sixth group");

	// ---------------------------------------------- 3: modal window helpers
	auto wnd = spd::makeRef<Window>(80, 50);
	GameScene::show(wnd);
	check(GameScene::showingWindow(), "show() puts a Window on the scene");

	sendKey(HAL_ACT_BACK, true);
	check(!GameScene::showingWindow(), "the back key closes the Window");

	// -------------------------------------- 4: ready / flash / updateMap
	// Hero::ready() notifies GameScene::ready() during the 40-frame boot.
	check(GameScene::isReady(),
	      "Hero::ready() marks the scene ready during boot");
	GameScene::ready();
	check(GameScene::isReady(), "ready() keeps the scene ready");

	const int flashesBefore = active->flashCount();
	GameScene::flash(0xFFFFFF);
	checkEq(active->flashCount(), flashesBefore + 1,
	        "flash() increments the flash count");
	checkEq(active->lastFlashColor(), 0xFFFFFF,
	        "flash() records the last colour");

	// Cell 25 is (5,2): an interior EMPTY cell two rows above the hero. The
	// camera is centred on the hero (cell 45 -> centre (88,72)), so its scroll
	// is (-152,-88) and the centre of cell 25 (world (88,40)) lands on screen
	// (240,128). It is clear of the hero sprite and of every wall-adjacent
	// shadow layer, so the probe reads the terrain tile itself.
	const int probeX = 240;
	const int probeY = 128;
	const uint16_t emptyPixel = renderer->pixelAt(probeX, probeY);
	check(emptyPixel != 0, "the probe cell is painted");

	Dungeon::level->map[25] = Terrain::WATER;
	GameScene::updateMap(25);
	// draw() runs before update(): the first frame rebuilds the tilemap, the
	// second draws it.
	game.render();
	game.render();
	const uint16_t waterPixel = renderer->pixelAt(probeX, probeY);
	check(waterPixel != 0, "the rebuilt cell is painted");
	check(waterPixel != emptyPixel,
	      "updateMap() rebuilds the tilemap from the level map");

	// ------------------------------------------------------- 5: destroy
	game.destroy();
	check(GameScene::scene == nullptr, "destroy() clears GameScene::scene");
	check(!PixelScene::inGameScene, "destroy() clears inGameScene");
	check(!GameScene::isReady(), "destroy() clears the ready flag");

	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::level = nullptr;
	GameScene::setFallbackSceneFactory(nullptr);

	return finish();
}
