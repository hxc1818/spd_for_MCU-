// Wave 47 lane A: the endgame and victory path.
//
// WHAT THIS PINS
//  1. AmuletScene's two choices: STAY returns to the dungeon
//     (InterlevelScene CONTINUE) and EXIT runs Dungeon::win(Amulet.class).
//  2. The win tail: Dungeon::win identifies the belongings, marks the run won,
//     submits a winning Rankings record (cause = items.Amulet, the run's depth,
//     class, level and a positive score) and AmuletScene then deletes the run
//     save and saves the global badges.
//  3. The victory flow: the exit delay lands on RankingsScene, which consumes
//     the victory nag flag and shows WndVictoryCongrats; a ranking row's
//     WndRanking restores the record's saved hero and recalculates the score.
//  4. A lost run: Dungeon::fail submits a losing record (and marks the run
//     lost).
//  5. A daily replay: Rankings::submit keeps it in memory only
//     (latestDailyReplay) and a real daily writes latestDaily + the per-date
//     score history, which WndDailies renders.
//
// SEAMS (outside this lane's files)
//  * items/Amulet.cpp's showAmuletScene() is still a loud stub: it owns the
//    scene entry and the afterCreate callback (Badges::validateVictory,
//    Badges::validateChampion, Dungeon::saveAll, Badges::saveGlobal). The test
//    enters AmuletScene directly, as the scene test must.
//  * Badges::displayBadge() refuses (loud) when a badge first unlocks while a
//    scene exists; a first win unlocks GAMES_PLAYED_1 there, so the test
//    pre-unlocks it (Badges.cpp is outside this lane).
//  * WndRanking's quickslot row / EscapeCrystal vault button stay TODOs (the
//    Item quickslotpos restore key is not a port flag yet).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/AmuletScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/RankingsScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndDailies.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndRanking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndVictoryCongrats.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/FileUtils.h"

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace scenes = game::scenes;
namespace windows = game::windows;
namespace levels = game::levels;
namespace watabou = spd::game::com::watabou;

using game::Badges;
using game::Dungeon;
using game::GamesInProgress;
using game::Rankings;
using game::SPDSettings;
using game::Statistics;
using game::actors::hero::HeroClass;
using watabou::input::PointerEvent;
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

void checkStr(const std::string& got, const char* want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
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

void clickButton(const spd::Ref<game::ui::Button>& btn) {
	if (!btn) return;
	clickPointer(static_cast<int>(btn->centerX()),
	             static_cast<int>(btn->centerY()), PointerEvent::LEFT);
}

// Two 0.2s frames consume PixelScene::Fader's 0.25s fade.
void settle(Game& game, int frames = 4) {
	for (int i = 0; i < frames; ++i) {
		game.render();
	}
}

// Keep Rat's TU (and its SPD_REGISTER_CLASS initializer) linked: the loss
// record below names the class only by string through spd::findClass. Never
// called, the kLink pattern of the other registry-by-name tests.
spd::Ref<game::actors::mobs::Rat> (*volatile const kLinkRat)() = []() {
	return spd::makeRef<game::actors::mobs::Rat>();
};

// Starts a fresh depth-1 run in `slot` (the real newGame() the save tests
// drive).
spd::Ref<levels::RegularLevel> installRun(int slot) {
	Dungeon::resetRun();
	GamesInProgress::slotStates.clear();
	GamesInProgress::curSlot = slot;
	GamesInProgress::selectedClass = HeroClass::WARRIOR;
	// The seed the full-run scene test uses: a starter floor already proven
	// to boot without hitting an unported branch.
	Dungeon::seed = 0x45C0DE;
	Dungeon::challenges = 0;
	return Dungeon::newGame(HeroClass::WARRIOR);
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// The save layer: every slot/rankings file lives under a scratch dir.
	const std::filesystem::path saveDir =
	    std::filesystem::temp_directory_path() / "spd_wave47_endgame";
	std::filesystem::remove_all(saveDir);
	hal_stub_files_reset(saveDir.string().c_str());
	watabou::utils::FileUtils::setDefaultFileProperties(
	    watabou::utils::FileUtils::FileType::Local, spd::String(""));

	Dungeon::resetRun();
	GamesInProgress::slotStates.clear();
	Rankings::INSTANCE.unload();
	Badges::unload();
	SPDSettings::victoryNagged(false);
	SPDSettings::customSeed("");
	Dungeon::customSeedText = spd::String("");
	Dungeon::daily = Dungeon::dailyReplay = false;

	Game game(&scenes::TitleScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(0.2f);
	game.render();
	Game::realTime = 1700000000000LL;  // 2023-11-14 UTC

	// ============================================= 1: a lost run
	{
		installRun(1);
		(void)kLinkRat;
		const spd::Class* const cause = spd::findClass(
		    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat");
		check(cause != nullptr, "the death cause class is registered");

		Statistics::gameWon = true;
		Dungeon::fail(cause);
		check(!Statistics::gameWon, "Dungeon::fail marks the run lost");
		checkEq(Rankings::INSTANCE.records.size(), 1,
		        "Dungeon::fail submits one ranking record");
		if (Rankings::INSTANCE.records.size() == 1) {
			const spd::Ref<Rankings::Record> rec =
			    Rankings::INSTANCE.records.get(0);
			check(!rec->win, "the death record is a loss");
			check(rec->cause == cause, "the record keeps the cause class");
			check(rec->gameData.has_value(),
			      "the record saved the run's game data");
			checkStr(rec->date.value_or(spd::String()).str(),
			         "2023-11-14", "the record is dated by realTime");
		}
	}

	// ======================= 2: AmuletScene STAY (keep playing)
	{
		installRun(2);
		Game::switchScene(&scenes::AmuletScene::createScene);
		game.render();
		auto* const amulet =
		    static_cast<scenes::AmuletScene*>(Game::scene());
		check(amulet != nullptr, "AmuletScene boots");
		settle(game);
		check(amulet != nullptr && amulet->stayButton() != nullptr,
		      "the STAY button exists");
		check(amulet != nullptr && amulet->exitButton() != nullptr &&
		          amulet->exitButton()->active,
		      "the EXIT button starts active");

		scenes::InterlevelScene::mode = scenes::InterlevelScene::Mode::NONE;
		if (amulet != nullptr) clickButton(amulet->stayButton());
		checkEq(static_cast<int>(scenes::InterlevelScene::mode),
		        static_cast<int>(scenes::InterlevelScene::Mode::CONTINUE),
		        "STAY returns to the dungeon with CONTINUE");
		check(Game::switchingScene(),
		      "STAY requests the InterlevelScene switch");

		// Cancel the pending switch before the loading scene runs.
		Game::switchScene(&scenes::TitleScene::createScene);
		game.render();
		scenes::InterlevelScene::mode = scenes::InterlevelScene::Mode::NONE;
	}

	// ======================= 3: AmuletScene EXIT (the win tail)
	{
		installRun(3);
		Statistics::deepestFloor = 3;
		Statistics::goldCollected = 100;
		// A pre-computed held item value: calculateScore() keeps it instead
		// of walking the belongings (Java's reused-stat field).
		Statistics::heldItemValue = 10;

		Badges::unlock(Badges::Badge::VICTORY);
		// displayBadge() refuses when a badge first unlocks in a live scene;
		// the first win unlocks GAMES_PLAYED_1 there (Badges.cpp, outside
		// this lane).
		Badges::unlock(Badges::Badge::GAMES_PLAYED_1);

		Game::switchScene(&scenes::AmuletScene::createScene);
		game.render();
		auto* const amulet =
		    static_cast<scenes::AmuletScene*>(Game::scene());
		check(amulet != nullptr, "AmuletScene reboots for the win");
		settle(game);

		const int recordsBefore = Rankings::INSTANCE.records.size();
		// Persist the run first so the delete below is observable.
		check(Dungeon::hero != nullptr && Dungeon::hero->isAlive(),
		      "the hero is alive before the win");
		Dungeon::saveAll();
		check(Dungeon::saveLoadError.empty(),
		      "the pre-win quicksave succeeded");
		check(GamesInProgress::gameExists(3),
		      "the run is on disk before the win");

		if (amulet != nullptr) clickButton(amulet->exitButton());

		check(Statistics::gameWon, "EXIT marks the run won");
		checkEq(Rankings::INSTANCE.records.size(), recordsBefore + 1,
		        "EXIT submits one ranking record");
		const spd::Ref<Rankings::Record> rec =
		    Rankings::INSTANCE.records.get(Rankings::INSTANCE.lastRecord);
		check(rec->win, "the record is a win");
		check(rec->cause != nullptr &&
		          std::strcmp(rec->cause->name,
		                      "com.shatteredpixel.shatteredpixeldungeon.items."
		                      "Amulet") == 0,
		      "the win cause is items.Amulet");
		checkEq(rec->depth, 3, "the record keeps the deepest floor");
		checkEq(rec->herolevel, Dungeon::hero ? Dungeon::hero->lvl : -1,
		        "the record keeps the hero level");
		check(rec->heroClass.has_value() &&
		          *rec->heroClass == HeroClass::WARRIOR,
		      "the record keeps the hero class");
		check(rec->score > 0, "the winning record has a score");
		check(rec->gameData.has_value(),
		      "the winning record saved the game data");

		check(!GamesInProgress::gameExists(3),
		      "EXIT deletes the run's save");
		check(amulet != nullptr && amulet->exitButton() != nullptr &&
		          !amulet->exitButton()->active,
		      "EXIT disables the buttons");

		// ----------------------------------------------------------------
		// The victory flow: the delay lands on RankingsScene, which shows
		// WndVictoryCongrats once and consumes the nag flag.
		check(!SPDSettings::victoryNagged(),
		      "the victory nag starts unset");
		for (int i = 0; i < 60 && !SPDSettings::victoryNagged(); ++i) {
			game.render();
		}
		check(SPDSettings::victoryNagged(),
		      "the win lands on RankingsScene and shows the victory window");

		// A ranking row opens its detail window: WndRanking restores the
		// record's saved hero and recalculates the score.
		const auto* const heroBefore = Dungeon::hero.get();
		auto wnd = spd::makeRef<windows::WndRanking>(*rec);
		if (Game::scene() != nullptr) Game::scene()->add(wnd);
		checkEq(wnd->width(), 115, "the ranking window is WIDTH wide");
		checkEq(wnd->height(), 144, "the ranking window is HEIGHT tall");
		check(Dungeon::hero != nullptr &&
		          Dungeon::hero.get() != heroBefore,
		      "opening the record restores its own hero");
		check(Statistics::totalScore > 0,
		      "the restored record recalculates a score");
		wnd->hide();

		auto congrats = spd::makeRef<windows::WndVictoryCongrats>();
		if (Game::scene() != nullptr) Game::scene()->add(congrats);
		check(congrats->width() > 0 && congrats->height() > 0,
		      "the victory congrats window lays out");
		congrats->hide();
	}

	// ============================================= 4: a daily replay
	{
		Game::switchScene(&scenes::TitleScene::createScene);
		game.render();

		installRun(4);
		Rankings::INSTANCE.unload();
		Rankings::INSTANCE.load();
		const int tableBefore = Rankings::INSTANCE.records.size();

		const spd::Class* const cause = spd::findClass(
		    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat");

		Dungeon::daily = true;
		Dungeon::dailyReplay = true;
		Dungeon::seed = 424242;
		Rankings::INSTANCE.submit(true, cause);

		check(Rankings::INSTANCE.latestDailyReplay != nullptr,
		      "a daily replay is kept in memory");
		check(Rankings::INSTANCE.latestDailyReplay != nullptr &&
		          Rankings::INSTANCE.latestDailyReplay->daily,
		      "the replay record is marked daily");
		check(Rankings::INSTANCE.latestDaily == nullptr,
		      "a replay does not replace the latest daily");
		checkEq(Rankings::INSTANCE.records.size(), tableBefore,
		        "a replay does not enter the main table");

		// A real daily: latestDaily and the per-date history, persisted.
		Dungeon::dailyReplay = false;
		Rankings::INSTANCE.submit(true, cause);
		check(Rankings::INSTANCE.latestDaily != nullptr,
		      "a daily replaces the latest daily");
		check(Rankings::INSTANCE.dailyScoreHistory.containsKey(
		          Dungeon::seed),
		      "the daily score lands in the per-date history");
		checkEq(Rankings::INSTANCE.records.size(), tableBefore,
		        "a daily does not enter the main table");

		Rankings::INSTANCE.unload();
		Rankings::INSTANCE.load();
		check(Rankings::INSTANCE.latestDaily != nullptr,
		      "rankings.dat round-trips the latest daily");
		check(Rankings::INSTANCE.dailyScoreHistory.containsKey(
		          Dungeon::seed),
		      "rankings.dat round-trips the daily history");

		auto wnd = spd::makeRef<windows::WndDailies>();
		if (Game::scene() != nullptr) Game::scene()->add(wnd);
		checkEq(wnd->width(), 115, "the dailies window is WIDTH wide");
		checkEq(wnd->height(), 144, "the dailies window is HEIGHT tall");
		wnd->hide();
	}

	Dungeon::daily = Dungeon::dailyReplay = false;
	Dungeon::resetRun();
	game.destroy();
	Rankings::INSTANCE.unload();
	Badges::unload();
	std::filesystem::remove_all(saveDir);

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("wave47_endgame: all %d checks passed\n", g_checks);
	return 0;
}
