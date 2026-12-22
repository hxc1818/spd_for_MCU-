// Wave 38 playable-slice bridge.
//
// WHAT THIS PINS
//  1. Dungeon::observe() runs the sight bookkeeping instead of aborting: the
//     hero's field of view is cast, it is unioned into visited, adjacent cells
//     are visited and the hero's fieldOfView is re-aliased. The documented
//     test hook still replaces the body.
//  2. Actor::init() seeds the scheduler from Dungeon.hero and the level's mobs
//     (with Mob.restoreEnemy()).
//  3. A live GameScene installs the CellSelector (movement key listener) and a
//     HeroSprite, and ONE movement key produces exactly ONE hero turn through
//     CellSelector -> Hero::handle -> HeroAction -> Actor::processOne.
//  4. Dungeon::switchLevel() places the hero, re-seeds the scheduler and runs
//     observe() without aborting.
//
// Headless: the stub HAL, a hand-built open level and a counting hero.
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/FileUtils.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDAction;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Actor;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::talent::initClassTalents;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::mobs::Rat;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::CellSelector;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::watabou::input::KeyBindings;
using spd::game::com::watabou::input::KeyEvent;
using spd::game::com::watabou::noosa::Game;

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

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// The smallest concrete Level: Level is abstract (build/createMobs/
// createItems), so the bridge test needs its own subclass.
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevel";
	}
};

// Counts every act() the scheduler calls on the hero, then runs the real body.
class CountingHero : public Hero {
public:
	int acts = 0;
	bool act() override {
		++acts;
		return Hero::act();
	}
};

constexpr int kSide = 11;

spd::Ref<TestLevel> makeOpenLevel() {
	auto level = spd::makeRef<TestLevel>();
	level->setSize(kSide, kSide);
	for (int y = 0; y < kSide; ++y) {
		for (int x = 0; x < kSide; ++x) {
			const bool border =
				x == 0 || y == 0 || x == kSide - 1 || y == kSide - 1;
			level->map[static_cast<size_t>(y * kSide + x)] =
				border ? Terrain::WALL : Terrain::EMPTY;
		}
	}
	level->buildFlagMaps();
	level->cleanWalls();
	return level;
}

Char* heroAsChar() {
	return Dungeon::hero.get();
}

// Installs a depth-1 open level with a counting hero in the middle.
spd::Ref<CountingHero> installWorld() {
	Dungeon::resetRun();
	Dungeon::depth = 1;
	Dungeon::branch = 0;
	Dungeon::level = makeOpenLevel();

	auto hero = spd::makeRef<CountingHero>();
	hero->pos = (kSide / 2) * kSide + (kSide / 2);
	hero->viewDistance = Dungeon::level->viewDistance;
	Dungeon::hero = hero;
	Dungeon::setHeroCharProvider(&heroAsChar);

	// A real hero always has MAX_TALENT_TIERS tier maps (HeroClass::initHero ->
	// Talent.initClassTalents). The bare Hero had none, and the save path that
	// Dungeon::switchLevel now runs indexes them (Talent.storeTalentsInBundle
	// -> hero.talents.get(0..3)), which aborted with "index 0, size 0".
	initClassTalents(*hero);
	return hero;
}

void sendKey(int code, bool pressed) {
	KeyEvent::addKeyEvent(code, pressed);
	KeyEvent::processKeyEvents();
}

// Step markers for CI: the abort in this test carries no stack trace, so each
// section/operation prints its name before running. Cheap, and kept until the
// abort is fixed.
void step(const char* what) {
	std::fprintf(stderr, "[step] %s\n", what);
	std::fflush(stderr);
}

int g_hookCalls = 0;
void countObserve() {
	++g_hookCalls;
}

}  // namespace

int main() {
	step("0 hal init");
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);
	// The real launch sets the save-file root in spd_game_main (mirroring the
	// Java launchers); Dungeon::switchLevel's save tail writes through
	// FileUtils, so point the stub filesystem and FileUtils at a scratch dir.
	hal_stub_files_reset("spd_wave38_playable_loop");
	spd::game::com::watabou::utils::FileUtils::setDefaultFileProperties(
	    spd::game::com::watabou::utils::FileUtils::FileType::Local,
	    spd::String(""));

	// ----------------------------------------- 1: Dungeon::observe() body
	step("1 observe section");
	{
		const spd::Ref<CountingHero> hero = installWorld();

		// The documented test hook still replaces the body.
		step("1a observe hook");
		g_hookCalls = 0;
		Dungeon::setObserveHookForTest(&countObserve);
		Dungeon::observe();
		checkEq(g_hookCalls, 1, "the observe test hook runs once");
		Dungeon::setObserveHookForTest(nullptr);

		step("1b real observe");
		Dungeon::observe();
		check(Dungeon::level->heroFOV[static_cast<size_t>(hero->pos)] != 0,
		      "observe() casts the hero's field of view");
		check(Dungeon::level->visited[static_cast<size_t>(hero->pos)] != 0,
		      "observe() unions the view into visited");
		check(Dungeon::level->visited[static_cast<size_t>(hero->pos) + 1] != 0,
		      "observe() always visits adjacent cells");
		step("1c observe re-alias");
		check(!hero->fieldOfView.empty(),
		      "observe() re-aliases hero.fieldOfView");
		checkEq(static_cast<long long>(hero->fieldOfView.size()),
		        static_cast<long long>(Dungeon::level->length()),
		        "hero.fieldOfView has one entry per level cell");
	}

	// -------------------------------------------- 2: Actor::init() seeds
	step("2 actor init section");
	{
		const spd::Ref<CountingHero> hero = installWorld();
		const spd::Ref<Rat> rat = spd::makeRef<Rat>();
		rat->pos = hero->pos + 2;
		Dungeon::level->mobs.add(rat);

		Actor::init();
		check(Actor::findChar(hero->pos) == hero.get(),
		      "Actor::init schedules Dungeon.hero");
		check(Actor::findChar(rat->pos) == rat.get(),
		      "Actor::init schedules the level's mobs");
		check(!Actor::processing(),
		      "Actor::init clears the current actor");
		Actor::clear();
	}

	// ------------------------------------- 3: one real turn through the scene
	step("3 scene turn section");
	{
		const spd::Ref<CountingHero> hero = installWorld();
		// The shell normally installs the bindings; bind the one key used here.
		KeyBindings::bind(HAL_ACT_W, SPDAction::W());

		step("3a game create");
		Game game(&GameScene::createScene, 480, 320);
		game.create();
		game.setFrameDelta(0.2f);
		// Boot, fade in, and let the first actor step park the hero.
		step("3b boot frames");
		for (int frame = 0; frame < 10 && !hero->ready_; ++frame) {
			game.render();
		}

		step("3c boot checks");
		check(GameScene::scene != nullptr, "GameScene boots");
		check(GameScene::cellSelector() != nullptr,
		      "GameScene installs the CellSelector");
		check(GameScene::scene != nullptr &&
		          GameScene::scene->mobs->length >= 2,
		      "GameScene installs the HeroSprite next to the marker");
		check(hero->ready_, "the hero parks waiting for input");

		const int startPos = hero->pos;
		const int target = startPos - 1;  // one step west
		check(Dungeon::level->passable[static_cast<size_t>(target)] != 0,
		      "the west neighbour is passable");

		step("3d press move key");
		sendKey(HAL_ACT_W, true);
		// The selector processes the held key, Hero::handle queues a Move and
		// the scene's actor pump executes it (then parks the hero again).
		step("3e move frames");
		for (int frame = 0; frame < 4 && hero->pos == startPos; ++frame) {
			std::fprintf(stderr, "[step] 3e frame %d\n", frame);
			std::fflush(stderr);
			game.render();
		}
		step("3f release move key");
		sendKey(HAL_ACT_W, false);
		// The actor pump parks while the move sprite animates (Java's actor
		// thread waits too), so render the animation out before asserting the
		// hero has parked again.
		for (int frame = 0; frame < 30 && !hero->ready_; ++frame) {
			game.render();
			if (frame < 10) {
				std::fprintf(stderr,
				             "[step] 3f park f%d ready=%d acts=%d moving=%d\n",
				             frame, hero->ready_ ? 1 : 0, hero->acts,
				             hero->sprite != nullptr && hero->sprite->isMoving
				                 ? 1
				                 : 0);
			}
		}
		if (!hero->ready_) {
			for (const spd::Ref<Actor>& a : Actor::chars()) {
				Char* const c = a->asChar();
				if (c != nullptr && c->sprite != nullptr &&
				    c->sprite->isMoving) {
					std::fprintf(stderr, "[step] stuck actor %s pos=%d\n",
					             c->javaClassName(), c->pos);
				}
			}
		}

		step("3g post-move checks");
		checkEq(hero->pos, target, "the move key moved the hero one step");
		checkNear(Actor::now(), 1.0f, "exactly one turn was spent");
		check(hero->ready_, "the hero parks again after the turn");
		checkEq(hero->acts, 3,
		        "act ran once to park, once to move, once to re-park");
		check(Dungeon::level->visited[static_cast<size_t>(target)] != 0,
		      "the turn refreshed the hero's sight");

		// A second frame while parked must not advance the clock.
		step("3h parked frame");
		game.render();
		checkNear(Actor::now(), 1.0f, "a parked hero spends no more time");

		step("3i destroy game");
		game.destroy();
		check(GameScene::scene == nullptr, "destroy clears the scene");
	}

	// ------------------------------------------- 4: Dungeon::switchLevel()
	step("4 switch level section");
	{
		step("4a install world");
		const spd::Ref<CountingHero> hero = installWorld();
		step("4b make next level");
		const spd::Ref<TestLevel> next = makeOpenLevel();
		const int dest = 6 * kSide + 6;

		// Bisect the switchLevel tail: switchLevel ends in saveAll(), so run
		// it once here. An abort now is the save stack; a later one at 4c is
		// the placement/observe part.
		step("4b2 saveAll smoke");
		Dungeon::saveAll();

		step("4c switchLevel");
		Dungeon::switchLevel(next, dest);
		step("4d switchLevel checks");
		check(Dungeon::level == next, "switchLevel installs the level");
		checkEq(hero->pos, dest, "switchLevel places the hero");
		check(Actor::findChar(dest) == hero.get(),
		      "switchLevel seeds the scheduler (Actor::init)");
		check(Dungeon::level->visited[static_cast<size_t>(dest)] != 0,
		      "switchLevel refreshes the sight (observe)");

		step("4e actor clear");
		Actor::clear();
	}

	step("5 reset run");
	Dungeon::resetRun();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave38_playable_loop: all %d checks passed\n", g_checks);
	return 0;
}
