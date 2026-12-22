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
//  3. Walking off an open door runs Door::leave() and shuts the door (the
//     interactive crash before Wave 71 aborted there).
//  4. The hero sprite runs its move animation (isMoving is observed).
//  5. A wait turn lets the mobs act through the same pump without aborting.
//
// The walk happens on a carved run of plain EMPTY floor so it never steps on
// a level transition (the entrance cell the hero starts on would otherwise
// trigger an ascend at depth 1 and generate the depth-0 DeadEndLevel).
//
// This is the closest headless match of "enter the game and walk a few steps";
// the real textures are absent, but the sprite/scene objects and the turn pump
// are real.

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

namespace actors =
    spd::game::com::shatteredpixel::shatteredpixeldungeon::actors;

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

// stderr, not stdout: a ctest abort keeps the unbuffered lines, so a crash
// names its phase in the CI log.
void phase(const char* what) {
	std::fprintf(stderr, "[walk] %s\n", what);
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

// One tap of a movement key: press, one frame, release. Returns the frames
// rendered until the hero left `from`.
bool g_sawMotion = false;
bool g_movedWhileMoving = false;

int walkUntilMoved(Game& game, Hero* hero, int from, int budget) {
	int frames = 0;
	int posAtMotionStart = -1;
	while (frames < budget) {
		game.render();
		++frames;
		if (hero != nullptr && hero->sprite != nullptr &&
		    hero->sprite->isMoving) {
			g_sawMotion = true;
			if (posAtMotionStart == -1) {
				posAtMotionStart = hero->pos;
			} else if (hero->pos != posAtMotionStart) {
				// A second turn while the first move still animates is the
				// instant-teleport bug (Java's actor thread waits).
				g_movedWhileMoving = true;
			}
		}
		if (hero != nullptr && hero->pos != from) break;
	}
	return frames;
}

void tapAndWalk(Game& game, Hero* hero, int action, int budget = 120) {
	// The turn pump parks while the previous move still animates; wait for it
	// before tapping, then hold the key until the move starts (a release
	// before the hero is ready would drop the held action).
	int guard = 0;
	while (hero->sprite != nullptr && hero->sprite->isMoving && guard < 120) {
		game.render();
		if (guard < 8) {
			std::fprintf(stderr,
			             "[walk] wait f%d pos=%d ready=%d moving=%d\n", guard,
			             hero->pos, hero->ready_ ? 1 : 0,
			             hero->sprite->isMoving ? 1 : 0);
		}
		++guard;
	}
	if (guard >= 120) {
		for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
			actors::Char* const c = a->asChar();
			if (c != nullptr && c->sprite != nullptr && c->sprite->isMoving) {
				std::fprintf(stderr, "[walk] stuck actor %s pos=%d\n",
				             c->javaClassName(), c->pos);
			}
		}
	}
	const int from = hero->pos;
	sendKey(action, true);
	walkUntilMoved(game, hero, from, budget);
	sendKey(action, false);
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

	phase("title");
	TitleScene* title = static_cast<TitleScene*>(Game::scene());
	check(title != nullptr, "TitleScene is the active scene");
	if (title != nullptr && title->playButton() != nullptr) {
		const spd::Ref<RedButton> play = title->playButton();
		clickPointer(static_cast<int>(play->centerX()),
		             static_cast<int>(play->centerY()), PointerEvent::LEFT);
	}
	game.render();

	phase("game scene");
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

	// Carve a deterministic three-cell run of plain EMPTY floor away from any
	// level transition: the hero stands on the first cell, an open door on the
	// second, the third is the landing. Walking here can never trigger an
	// ascend/descend (which is what a start-cell walk did at depth 1).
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
	if (doorCell < 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}

	// The hero is placed on the run's first cell. occupyCell is not run for
	// the teleport itself (Char::move runs it for the walk below).
	hero->pos = fromCell;
	Level::set(doorCell, Terrain::OPEN_DOOR);
	Level::set(toCell, Terrain::EMPTY);
	Dungeon::observe();
	game.render();

	phase("walk onto the open door");
	tapAndWalk(game, hero, HAL_ACT_E);
	check(hero->pos == doorCell, "the hero walked onto the open door");

	// Door::leave() shuts the door only with no heap and at most one char on
	// it; read that state before walking off.
	int charsOnDoor = 0;
	for (const spd::Ref<actors::Actor>& actor : actors::Actor::chars()) {
		if (actor->charPos() == doorCell) ++charsOnDoor;
	}
	const bool willShut =
	    level->heaps.get(doorCell) == nullptr && charsOnDoor <= 1;

	phase("walk off the open door");
	tapAndWalk(game, hero, HAL_ACT_E);
	check(hero->pos == toCell, "the hero walked off the door");
	check(level->map[static_cast<size_t>(doorCell)] ==
	          (willShut ? Terrain::DOOR : Terrain::OPEN_DOOR),
	      "Door::leave closes the door behind the hero");

	phase("walk back onto the closed door");
	tapAndWalk(game, hero, HAL_ACT_W);
	check(hero->pos == doorCell, "the hero walked back onto the door");

	phase("animation");
	check(g_sawMotion,
	      "the hero sprite ran a move animation (isMoving was seen)");
	check(!g_movedWhileMoving,
	      "the hero takes no second turn while its sprite is moving");

	phase("wait turn");
	sendKey(HAL_ACT_WAIT_OR_PICKUP, true);
	game.render();
	sendKey(HAL_ACT_WAIT_OR_PICKUP, false);
	for (int i = 0; i < 30; ++i) game.render();
	check(hero->isAlive(), "the hero survives a wait turn");
	check(GameScene::scene != nullptr, "the scene survives a mob turn");
	check(level->insideMap(hero->pos), "the hero stays inside the level");

	std::fprintf(stderr, "[walk] done hero=%d hp=%d\n", hero->pos, hero->HP);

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
