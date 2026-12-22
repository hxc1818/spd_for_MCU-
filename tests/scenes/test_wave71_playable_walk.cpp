// Wave 71: the playable walk - the real new-game composition driven by the
// real key listener and the GameScene actor pump.
//
// WHAT THIS PINS
//  1. TitleScene PLAY boots a GameScene over Dungeon::newGame() and the scene
//     becomes ready (the intro/fade finished), exactly like the interactive
//     build.
//  2. A movement key (HAL_ACT_N/S/E/W) pressed and released through
//     KeyEvent reaches CellSelector's listener, the hero acts, and the hero's
//     position changes - the whole input -> HeroAction -> Char::move ->
//     Level::occupyCell chain runs with a live GameScene (sprites, tilemaps,
//     HUD), not the sprite-less soak world.
//  3. Several consecutive moves keep the invariants: the hero stays inside
//     the level, stays alive, the scene stays registered, and no frame
//     aborts.
//  4. A wait turn (HAL_ACT_WAIT_OR_PICKUP) lets the mobs act through the same
//     pump without aborting.
//
// This is the closest headless match of "enter the game and walk a few steps"
// (the interactive crash report); the real textures are absent, but the
// sprite/scene objects and the turn pump are real.

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GameMain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::GameMain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDAction;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::HeroClass;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::TitleScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::RedButton;
using spd::game::com::watabou::input::KeyEvent;
using spd::game::com::watabou::input::PointerEvent;
using spd::game::com::watabou::noosa::Game;

namespace actors = spd::game::com::shatteredpixel::shatteredpixeldungeon::actors;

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

void sendPointer(int x, int y, int id, PointerEvent::Type type, int button) {
	PointerEvent::addPointerEvent(
	    spd::makeRef<PointerEvent>(x, y, id, type, button));
	PointerEvent::processPointerEvents();
}

void clickPointer(int x, int y, int button) {
	sendPointer(x, y, 0, PointerEvent::Type::DOWN, button);
	sendPointer(x, y, 0, PointerEvent::Type::UP, button);
}

void sendKey(int code, bool pressed) {
	KeyEvent::addKeyEvent(code, pressed);
	KeyEvent::processKeyEvents();
}

// Renders until the hero leaves `from` (or the budget runs out). Returns the
// number of frames rendered. Records whether the hero sprite was ever seen
// mid-motion (the walk animation the interactive build plays).
bool g_sawMotion = false;

int walkUntilMoved(Game& game, Hero* hero, int from, int budget) {
	int frames = 0;
	while (frames < budget) {
		game.render();
		++frames;
		if (hero != nullptr && hero->sprite != nullptr &&
		    hero->sprite->isMoving) {
			g_sawMotion = true;
		}
		if (hero != nullptr && hero->pos != from) break;
	}
	return frames;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	Dungeon::resetRun();
	Dungeon::seed = 0x51E70;
	GameMain::wireDefaultScenes();
	// The real launcher (ShatteredPixelDungeon::create) installs the default
	// key bindings; a bare test host must do the same or every KeyEvent maps
	// to no action and the hero never moves.
	SPDAction::installDefaultBindings();

	Game game(&TitleScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	for (int i = 0; i < 4; ++i) game.render();

	TitleScene* title = static_cast<TitleScene*>(Game::scene());
	check(title != nullptr, "TitleScene is the active scene");
	if (title != nullptr && title->playButton() != nullptr) {
		const spd::Ref<RedButton> play = title->playButton();
		clickPointer(static_cast<int>(play->centerX()),
		             static_cast<int>(play->centerY()), PointerEvent::LEFT);
	}
	game.render();

	check(GameScene::scene != nullptr, "PLAY boots a live GameScene");
	check(Dungeon::hero != nullptr, "PLAY starts a run (hero)");
	check(Dungeon::level != nullptr, "PLAY starts a run (level)");
	check(Dungeon::hero != nullptr &&
	          Dungeon::hero->heroClass == HeroClass::WARRIOR,
	      "the demo run is the warrior");

	// Draw past the fade-in, then finish the intro exactly like the real
	// scene (the interactive build calls ready() when the intro ends).
	for (int i = 0; i < 10; ++i) game.render();
	GameScene::ready();
	check(GameScene::isReady(), "the scene is ready after the intro");

	Hero* hero = Dungeon::hero.get();
	Level* level = Dungeon::level.get();
	if (hero == nullptr || level == nullptr) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}

	const int start = hero->pos;
	int moves = 0;

	// Try each direction once; a door, a mob or an obstacle can block one.
	const int dirs[4] = {HAL_ACT_N, HAL_ACT_S, HAL_ACT_W, HAL_ACT_E};
	for (int round = 0; round < 2 && moves < 4; ++round) {
		for (const int dir : dirs) {
			if (moves >= 4) break;
			const int from = hero->pos;
			sendKey(dir, true);
			game.render();
			sendKey(dir, false);
			const int frames = walkUntilMoved(game, hero, from, 120);
			if (hero->pos != from) {
				++moves;
				std::printf("[walk] move %d: %d -> %d after %d frames\n",
				            moves, from, hero->pos, frames);
			}
			check(level->insideMap(hero->pos),
			      "the hero stays inside the level");
			check(hero->isAlive(), "the hero stays alive while walking");
			check(GameScene::scene != nullptr,
			      "the scene stays registered while walking");
		}
	}

	check(moves >= 1, "at least one walking move happened");
	check(hero->pos != start || moves == 0,
	      "the hero actually changed cell");
	check(g_sawMotion,
	      "the hero sprite ran a move animation (isMoving was seen)");

	// ------------------------------ door leave: the interactive crash
	// Char::move() on an OPEN_DOOR cell runs Door::leave() (Java :1311-1313).
	// Carve a deterministic three-cell run of EMPTY floor, put the hero on the
	// first cell and an open door in the middle, then walk east twice: onto
	// the door and off it. Before the fix this aborted with the loud
	// UnsupportedOperationException.
	{
		const int w = level->width();
		int fromCell = -1;
		int doorCell = -1;
		int toCell = -1;
		for (int y = 1; y < level->height() - 1 && doorCell < 0; ++y) {
			for (int x = 1; x < w - 2 && doorCell < 0; ++x) {
				const int a = y * w + x;
				const int b = a + 1;
				const int c = a + 2;
				if (level->map[static_cast<size_t>(a)] != Terrain::EMPTY ||
				    level->map[static_cast<size_t>(b)] != Terrain::EMPTY ||
				    level->map[static_cast<size_t>(c)] != Terrain::EMPTY) {
					continue;
				}
				if (actors::Actor::findChar(a) != nullptr ||
				    actors::Actor::findChar(b) != nullptr ||
				    actors::Actor::findChar(c) != nullptr) {
					continue;
				}
				if (level->heaps.get(a) != nullptr ||
				    level->heaps.get(b) != nullptr ||
				    level->heaps.get(c) != nullptr) {
					continue;
				}
				fromCell = a;
				doorCell = b;
				toCell = c;
			}
		}
		check(doorCell >= 0, "the starter level has a free three-cell run");
		if (doorCell >= 0) {
			hero->pos = fromCell;
			Level::set(doorCell, Terrain::OPEN_DOOR);
			Level::set(toCell, Terrain::EMPTY);
			Dungeon::observe();
			game.render();

			sendKey(HAL_ACT_E, true);
			game.render();
			sendKey(HAL_ACT_E, false);
			walkUntilMoved(game, hero, fromCell, 120);
			check(hero->pos == doorCell,
			      "the hero walked onto the open door");

			// Door::leave() shuts the door only with no heap and at most one
			// char on it; read that state before walking off.
			int charsOnDoor = 0;
			for (const spd::Ref<actors::Actor>& actor :
			     actors::Actor::chars()) {
				if (actor->charPos() == doorCell) ++charsOnDoor;
			}
			const bool willShut = level->heaps.get(doorCell) == nullptr &&
			                      charsOnDoor <= 1;

			sendKey(HAL_ACT_E, true);
			game.render();
			sendKey(HAL_ACT_E, false);
			walkUntilMoved(game, hero, doorCell, 120);
			check(hero->pos == toCell, "the hero walked off the door");
			check(level->map[static_cast<size_t>(doorCell)] ==
			          (willShut ? Terrain::DOOR : Terrain::OPEN_DOOR),
			      "Door::leave closes the door behind the hero");
		}
	}

	// A wait turn: the hero spends a turn, the mobs act through the same pump.
	sendKey(HAL_ACT_WAIT_OR_PICKUP, true);
	game.render();
	sendKey(HAL_ACT_WAIT_OR_PICKUP, false);
	for (int i = 0; i < 30; ++i) game.render();
	check(hero->isAlive(), "the hero survives a wait turn");
	check(GameScene::scene != nullptr,
	      "the scene survives a mob turn");

	std::printf("[walk] moves=%d hero=%d hp=%d\n", moves, hero->pos,
	            hero->HP);

	game.destroy();
	GameMain::resetDemoState();
	Dungeon::resetRun();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("playable_walk: all %d checks passed\n", g_checks);
	return 0;
}
