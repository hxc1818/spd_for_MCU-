// Wave 46 lane A: stairs, transitions, pause/quicksave and game over.
//
// WHAT THIS PINS
//  1. Level::activateTransition(): a REGULAR_EXIT (and BRANCH_EXIT) transition
//     sets InterlevelScene.mode = DESCEND, every other type sets ASCEND, the
//     transition is recorded as InterlevelScene.curTransition, and a locked
//     level refuses without touching the mode.
//  2. Stepping on the exit: Hero::actTransition() on a cell covered by a
//     REGULAR_EXIT runs the same activateTransition() path.
//  3. Level::beforeTransition(): it detaches the buffs that do not persist
//     between floors and spends every actor's partial turn to a whole one.
//  4. GameScene::onPause() quicksaves the run: Dungeon::saveAll() writes
//     game.dat + depthN.dat through FileUtils (the HAL stub filesystem).
//  5. GameScene::gameOver() shows the GAME_OVER banner and the restart/menu
//     buttons; the restart button starts a fresh run (new empty slot) and the
//     menu button opens WndGame.
//  6. The run-end helpers: Dungeon::fail() submits a ranking record (unless a
//     resurrect window is pending) and Dungeon::deleteGame() drops the save.
//
// The Hero::reallyDie render-thread callback still lives in
// actors/hero/Hero.cpp (outside this lane): GameScene::gameOver() is the
// callback body it needs, and the port runs such callbacks synchronously.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Awareness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Ankh.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Banner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndResurrect.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/FileUtils.h"

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = game::levels;
namespace features = levels::features;
namespace scenes = game::scenes;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace items = game::items;
namespace ui = game::ui;
namespace windows = game::windows;
namespace watabou = spd::game::com::watabou;

using game::Dungeon;
using game::GamesInProgress;
using game::Rankings;
using game::Statistics;
using actors::Actor;
using hero::HeroAction;
using hero::HeroClass;
using levels::Level;
using watabou::noosa::Game;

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

long long modeValue(scenes::InterlevelScene::Mode mode) {
	return static_cast<long long>(mode);
}

// A plain actor: spent time is all beforeTransition() needs from the
// non-hero members of Actor.all().
class TestActor : public Actor {
public:
	bool act() override { return false; }
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.actors.TestActor";
	}
};

// Starts a fresh depth-1 run in `slot` (the same real newGame() the
// save/interlevel tests drive).
spd::Ref<levels::RegularLevel> installRun(int slot) {
	Dungeon::resetRun();
	GamesInProgress::slotStates.clear();
	GamesInProgress::curSlot = slot;
	GamesInProgress::selectedClass = HeroClass::WARRIOR;
	// The seed the full-run scene test uses: a starter floor already proven to
	// boot a live GameScene without hitting an unported branch.
	Dungeon::seed = 0x45C0DE;
	Dungeon::challenges = 0;
	return Dungeon::newGame(HeroClass::WARRIOR);
}

// One single-cell transition on the hero's cell, of the given type.
spd::Ref<features::LevelTransition> makeTransition(
    features::LevelTransition::Type type) {
	return spd::makeRef<features::LevelTransition>(
	    *Dungeon::level, Dungeon::hero->pos, type);
}

void sendPointer(int x, int y, int id,
                 watabou::input::PointerEvent::Type type, int button) {
	watabou::input::PointerEvent::addPointerEvent(
	    spd::makeRef<watabou::input::PointerEvent>(x, y, id, type, button));
	watabou::input::PointerEvent::processPointerEvents();
}

void clickPointer(int x, int y, int button) {
	sendPointer(x, y, 0, watabou::input::PointerEvent::Type::DOWN, button);
	sendPointer(x, y, 0, watabou::input::PointerEvent::Type::UP, button);
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// The save layer: every slot file lives under a fresh scratch directory.
	// The stub filesystem keeps the directory between runs, so wipe it first -
	// a leftover game.dat would fail the "no save before the pause" check and
	// a leftover ranking record would inflate the game-over count.
	{
		std::error_code ec;
		std::filesystem::remove_all("spd_wave46_transitions", ec);
	}
	hal_stub_files_reset("spd_wave46_transitions");
	watabou::utils::FileUtils::setDefaultFileProperties(
	    watabou::utils::FileUtils::FileType::Local, spd::String(""));

	// ------------------------------------ 1: Level::activateTransition()
	{
		installRun(1);
		Level& level = *Dungeon::level;
		const spd::Ref<hero::Hero> h = Dungeon::hero;

		scenes::InterlevelScene::mode =
		    scenes::InterlevelScene::Mode::NONE;
		scenes::InterlevelScene::curTransition = nullptr;

		const spd::Ref<features::LevelTransition> exitT =
		    makeTransition(features::LevelTransition::Type::REGULAR_EXIT);
		check(level.activateTransition(h, exitT),
		      "a REGULAR_EXIT activates the transition");
		checkEq(modeValue(scenes::InterlevelScene::mode),
		        modeValue(scenes::InterlevelScene::Mode::DESCEND),
		        "REGULAR_EXIT selects InterlevelScene DESCEND");
		check(scenes::InterlevelScene::curTransition == exitT,
		      "the transition is recorded as curTransition");

		const spd::Ref<features::LevelTransition> branchExit =
		    makeTransition(features::LevelTransition::Type::BRANCH_EXIT);
		check(level.activateTransition(h, branchExit),
		      "a BRANCH_EXIT activates the transition");
		checkEq(modeValue(scenes::InterlevelScene::mode),
		        modeValue(scenes::InterlevelScene::Mode::DESCEND),
		        "BRANCH_EXIT selects InterlevelScene DESCEND");

		const spd::Ref<features::LevelTransition> entranceT =
		    makeTransition(
		        features::LevelTransition::Type::REGULAR_ENTRANCE);
		check(level.activateTransition(h, entranceT),
		      "a REGULAR_ENTRANCE activates the transition");
		checkEq(modeValue(scenes::InterlevelScene::mode),
		        modeValue(scenes::InterlevelScene::Mode::ASCEND),
		        "REGULAR_ENTRANCE selects InterlevelScene ASCEND");
		check(scenes::InterlevelScene::curTransition == entranceT,
		      "curTransition follows the last transition");

		const spd::Ref<features::LevelTransition> surfaceT =
		    makeTransition(features::LevelTransition::Type::SURFACE);
		check(level.activateTransition(h, surfaceT),
		      "a SURFACE transition activates");
		checkEq(modeValue(scenes::InterlevelScene::mode),
		        modeValue(scenes::InterlevelScene::Mode::ASCEND),
		        "SURFACE selects InterlevelScene ASCEND");

		// A locked level refuses and leaves the mode alone.
		level.locked = true;
		scenes::InterlevelScene::mode =
		    scenes::InterlevelScene::Mode::NONE;
		check(!level.activateTransition(h, exitT),
		      "a locked level refuses the transition");
		checkEq(modeValue(scenes::InterlevelScene::mode),
		        modeValue(scenes::InterlevelScene::Mode::NONE),
		        "the refused transition does not set a mode");
		level.locked = false;
	}

	// ------------------------- 2: stepping on the exit (Hero::actTransition)
	{
		installRun(1);
		Level& level = *Dungeon::level;
		const spd::Ref<hero::Hero> h = Dungeon::hero;

		// The generated floor's own transitions would shadow the exit on the
		// hero's cell (getTransition(cell) returns the first match).
		level.transitions.clear();
		const spd::Ref<features::LevelTransition> exitT =
		    makeTransition(features::LevelTransition::Type::REGULAR_EXIT);
		level.transitions.add(exitT);

		scenes::InterlevelScene::mode =
		    scenes::InterlevelScene::Mode::NONE;
		scenes::InterlevelScene::curTransition = nullptr;

		h->curAction = spd::makeRef<HeroAction::LvlTransition>(h->pos);
		h->act();

		checkEq(modeValue(scenes::InterlevelScene::mode),
		        modeValue(scenes::InterlevelScene::Mode::DESCEND),
		        "stepping on a REGULAR_EXIT selects DESCEND");
		check(scenes::InterlevelScene::curTransition == exitT,
		      "stepping on a REGULAR_EXIT records the transition");
		check(h->curAction == nullptr,
		      "a successful transition clears the hero action");
	}

	// ------------------------------ 3: Level::beforeTransition()
	{
		installRun(1);
		const spd::Ref<hero::Hero> h = Dungeon::hero;

		// A partial turn for the hero and for one other actor: both must be
		// rounded up to a whole turn.
		Actor::clear();
		const spd::Ref<TestActor> other = spd::makeRef<TestActor>();
		Actor::addDelayed(h, 0.5f);
		Actor::addDelayed(other, 0.25f);
		checkNear(h->cooldown(), 0.5f, "the hero starts on a partial turn");
		checkNear(other->cooldown(), 0.25f, "the actor starts on a partial turn");

		// One of the buffs that must not persist between floors.
		const char* const awarenessName =
		    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Awareness";
		buffs::Buff::affect<buffs::Awareness>(
		    spd::Ref<actors::Char>(h), awarenessName);
		check(h->buff(awarenessName) != nullptr, "Awareness is attached");

		Level::beforeTransition();

		checkNear(h->cooldown(), 1.0f,
		          "beforeTransition spends the hero's partial turn");
		checkNear(other->cooldown(), 1.0f,
		          "beforeTransition spends the other actor's partial turn");
		check(h->buff(awarenessName) == nullptr,
		      "beforeTransition detaches the non-persistent buffs");
		Actor::clear();
	}

	// ------------------------------------- 4-6: the live GameScene
	{
		installRun(1);
		Game::realTime = 123456789;

		Game game(&scenes::GameScene::createScene, 480, 320);
		game.create();
		game.setFrameDelta(0.2f);
		game.render();
		check(scenes::GameScene::scene != nullptr, "GameScene boots");

		// ---------------------------- 4: onPause writes the quicksave
		check(!watabou::utils::FileUtils::fileExists(
		          GamesInProgress::gameFile(1)),
		      "no save exists before the pause");
		game.pause();
		check(watabou::utils::FileUtils::fileExists(
		          GamesInProgress::gameFile(1)),
		      "onPause wrote game1/game.dat");
		check(watabou::utils::FileUtils::fileExists(
		          GamesInProgress::depthFile(1, Dungeon::depth,
		                                     Dungeon::branch)),
		      "onPause wrote the depth file");

		// ------------------------------- 5: game over UI
		scenes::GameScene* const scene = scenes::GameScene::scene;
		const int membersBefore = scene->length;
		scenes::GameScene::gameOver();
		check(scene->gameOverShown(), "gameOver marks the overlay shown");
		check(scene->gameOverBanner() != nullptr,
		      "gameOver adds the GAME_OVER banner");
		check(scene->gameOverRestartButton() != nullptr,
		      "gameOver adds the restart button");
		check(scene->gameOverMenuButton() != nullptr,
		      "gameOver adds the menu button");
		checkEq(scene->length - membersBefore, 3,
		        "gameOver adds exactly banner + two buttons");

		// The restart button starts a fresh run: it keeps the run's class,
		// picks the first empty slot and asks for HeroSelectScene.
		const int emptySlot = GamesInProgress::firstEmpty();
		const hero::HeroClass classBefore = Dungeon::hero->heroClass;
		const spd::Ref<ui::StyledButton> restart =
		    scene->gameOverRestartButton();
		clickPointer(static_cast<int>(restart->centerX()),
		             static_cast<int>(restart->centerY()),
		             watabou::input::PointerEvent::LEFT);
		check(GamesInProgress::selectedClass.has_value() &&
		          *GamesInProgress::selectedClass == classBefore,
		      "restart keeps the hero's class for the next run");
		checkEq(GamesInProgress::curSlot, emptySlot,
		        "restart selects the first empty slot");
		check(Game::switchingScene(),
		      "restart requests the HeroSelectScene switch");

		// The menu button opens WndGame on the current scene.
		const spd::Ref<ui::StyledButton> menu = scene->gameOverMenuButton();
		clickPointer(static_cast<int>(menu->centerX()),
		             static_cast<int>(menu->centerY()),
		             watabou::input::PointerEvent::LEFT);
		check(scenes::GameScene::showingWindow(),
		      "the menu button opens WndGame");

		// ------------------------------ 6: run-end helpers
		// Put the slot back: the restart click moved curSlot.
		GamesInProgress::curSlot = 1;
		Rankings::INSTANCE.unload();
		Statistics::gameWon = true;
		const spd::Class* const cause = spd::findClass(
		    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero");
		check(cause != nullptr, "the death cause class is registered");
		Dungeon::fail(cause);
		check(!Statistics::gameWon, "Dungeon::fail marks the run lost");
		checkEq(Rankings::INSTANCE.records.size(), 1,
		        "Dungeon::fail submits one ranking record");
		if (Rankings::INSTANCE.records.size() == 1) {
			check(!Rankings::INSTANCE.records.get(0)->win,
			      "the record is a loss");
			check(Rankings::INSTANCE.records.get(0)->cause == cause,
			      "the record keeps the cause class");
		}

		// A pending resurrect window suppresses the ranking submit.
		Rankings::INSTANCE.unload();
		const spd::Ref<windows::WndResurrect> pending =
		    spd::makeRef<windows::WndResurrect>(
		        spd::makeRef<items::Ankh>());
		windows::WndResurrect::instance = pending;
		Dungeon::fail(cause);
		check(Rankings::INSTANCE.records.isEmpty(),
		      "a pending resurrect suppresses the ranking submit");
		windows::WndResurrect::instance = nullptr;
		Rankings::INSTANCE.unload();

		// The save is dropped with the run (Hero::reallyDie's last call).
		Dungeon::deleteGame(1, true);
		check(!GamesInProgress::gameExists(1),
		      "deleteGame drops the run's save");
		check(watabou::utils::FileUtils::fileLength(
		          GamesInProgress::gameFile(1)) <= 1,
		      "deleteGame truncates game1/game.dat");

		game.destroy();
		check(scenes::GameScene::scene == nullptr,
		      "destroy clears the scene");
	}

	// --------------------- 7: the resume path (a dead hero has no ankh)
	{
		installRun(1);
		Dungeon::hero->HP = 0;
		check(!Dungeon::hero->isAlive(), "the zero-HP hero is dead");

		Game game(&scenes::GameScene::createScene, 480, 320);
		game.create();
		game.setFrameDelta(0.2f);
		game.render();

		check(scenes::GameScene::scene != nullptr,
		      "GameScene boots for a dead hero");
		check(scenes::GameScene::scene != nullptr &&
		          scenes::GameScene::scene->gameOverShown(),
		      "resuming a dead hero without an ankh shows game over");

		game.destroy();
	}

	Dungeon::resetRun();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave46_transitions: all %d checks passed\n", g_checks);
	return 0;
}
