// Wave 37 end-to-end headless playable loop.
//
// WHAT THIS PINS
//  1. TitleScene boots in a headless Game (the pinned PLAY/ABOUT surface).
//  2. TitleScene -> StartScene -> HeroSelectScene all boot as real scenes.
//  3. HeroSelectScene with a selected class starts a run: Dungeon::newGame()
//     installs the hero and a depth-1 level, and the start button lands on a
//     live GameScene (the real HUD + scene lifecycle).
//  4. A hero turn runs through the Actor scheduler and parks again.
//  5. The GameScene window helpers open and close WndBag, WndGame and
//     WndSettings through the modal lifecycle.
//
// No SDL, no real audio, deterministic: the stub HAL and a fixed seed.
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdio>
#include <filesystem>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/HeroSelectScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/StartScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/FileUtils.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::GamesInProgress;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Actor;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::HeroClass;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::HeroSelectScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::StartScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::TitleScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::StyledButton;
using spd::game::com::watabou::input::KeyEvent;
using spd::game::com::watabou::input::PointerEvent;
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

// Two 0.2s frames consume PixelScene::Fader's 0.25s fade.
void settle(Game& game, int frames = 4) {
	for (int i = 0; i < frames; ++i) {
		game.render();
	}
}

}  // namespace

int main() {
	// Save-file layer: the profile scenes now read/write badges.dat and
	// journal.dat. Point both the HAL file root and FileUtils at a scratch
	// directory under the system temp dir so the repository stays clean.
	const std::filesystem::path saveDir =
	    std::filesystem::temp_directory_path() / "spd_wave37_playable_flow";
	std::filesystem::remove_all(saveDir);
	hal_stub_files_reset(saveDir.string().c_str());
	spd::game::com::watabou::utils::FileUtils::setDefaultFileProperties(
	    spd::game::com::watabou::utils::FileUtils::FileType::Local,
	    spd::String(""));

	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	Dungeon::resetRun();
	Dungeon::seed = 0x37CEED;
	GamesInProgress::selectedClass.reset();

	Game game(&TitleScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(0.2f);
	settle(game);

	// ------------------------------------------------ 1: title scene
	TitleScene* title = static_cast<TitleScene*>(Game::scene());
	check(title != nullptr, "TitleScene boots");
	if (title != nullptr) {
		check(title->playButton() != nullptr, "TitleScene has PLAY");
		check(title->aboutButton() != nullptr, "TitleScene has ABOUT");
		check(title->titleText() != nullptr, "TitleScene has the title text");
	}

	// ------------------------------- 2: title -> start -> hero select
	Game::switchScene(&StartScene::createScene);
	game.render();
	StartScene* start = static_cast<StartScene*>(Game::scene());
	check(start != nullptr, "StartScene boots from the title path");

	Game::switchScene(&HeroSelectScene::createScene);
	game.render();
	HeroSelectScene* select = static_cast<HeroSelectScene*>(Game::scene());
	check(select != nullptr, "HeroSelectScene boots from the start path");

	// --------------------------- 3: hero select starts a real run
	settle(game, 10);  // finish the select screen's UI fade-in
	check(Dungeon::hero == nullptr, "no run exists before the start click");
	if (select != nullptr && select->heroButtonCount() > 0) {
		spd::Ref<StyledButton> warrior = select->heroButton(0);
		check(warrior != nullptr, "the first hero button exists");
		if (warrior != nullptr) {
			clickPointer(static_cast<int>(warrior->centerX()),
			             static_cast<int>(warrior->centerY()),
			             PointerEvent::LEFT);
			check(GamesInProgress::selectedClass.has_value(),
			      "clicking a hero selects a class");
			check(GamesInProgress::selectedClass.has_value() &&
			          *GamesInProgress::selectedClass == HeroClass::WARRIOR,
			      "the first hero button is the warrior");

			game.render();  // layout the now-visible start button
			StyledButton* startBtn = select->startButton().get();
			check(startBtn != nullptr, "the start button exists");
			check(startBtn != nullptr && startBtn->active,
			      "the start button is active with a class");

			if (startBtn != nullptr) {
				clickPointer(static_cast<int>(startBtn->centerX()),
				             static_cast<int>(startBtn->centerY()),
				             PointerEvent::LEFT);
				check(Game::switchingScene(),
				      "the start click requests the game scene");

				game.render();  // step(): the HeroSelect factory runs
				check(GameScene::scene != nullptr,
				      "the start click lands on GameScene");
				check(Dungeon::hero != nullptr, "the run has a hero");
				check(Dungeon::level != nullptr, "the run has a level");
				checkEq(Dungeon::depth, 1, "the run starts at depth 1");
				if (Dungeon::hero != nullptr) {
					check(Dungeon::hero->heroClass == HeroClass::WARRIOR,
					      "the selected class is the run's hero");
				}
			}
		}
	}
	settle(game);  // past the GameScene fade-in

	// ------------------------------------------- 4: one hero turn
	if (Dungeon::hero != nullptr) {
		// GameScene::create() now seeds the scheduler with Actor::init()
		// (the hero and its buffs); this add is the explicit Java
		// add(Dungeon.hero) and a no-op for an already scheduled actor.
		Actor::add(Dungeon::hero);

		// A full rest spends TIME_TO_REST and pushes the hero's next turn
		// forward; the loop then runs whichever actor is earliest.
		const float before = Dungeon::hero->cooldown();
		Dungeon::hero->rest(true);
		const float heroTime = Actor::now() + Dungeon::hero->cooldown();

		// GameScene::update() drives the real actor loop and create()
		// installs the hero-alive seam, so one processOne() step is the
		// loop's next step, not necessarily the hero's: the rest pushed the
		// hero to TIME_TO_REST, while its shield buff (scheduled with the
		// hero) still sits at time 0.
		const bool stepped = Actor::processOne();
		check(Dungeon::hero->cooldown() > before,
		      "the rest consumed the hero's turn");
		check(stepped, "the loop keeps processing after the hero's rest");
		check(Actor::processing(), "the step kept the next actor current");
		check(Actor::curActorPriority() < Actor::HERO_PRIO,
		      "the step ran the hero's shield buff, not the hero");
		check(Actor::now() + Dungeon::hero->cooldown() == heroTime,
		      "the step did not consume the hero's rest twice");
	}

	// ------------------------------------- 5: bag / game / settings windows
	// WndBag lays out the equipped items, and MeleeWeapon::status() plus
	// Weapon::name()/Armor::name() are loud stubs whenever a hero exists
	// (their Charger/HolyWard/HeroSubClass dependencies are unported).
	// Detach the equipped slots around these window-lifecycle checks and put
	// them back afterwards: this section pins the windows, not item text.
	if (Dungeon::hero != nullptr) {
		// The equipped weapon's status used to abort (MeleeWeapon::status's
		// unported Charger branch); it now resolves through the ported buff.
		// A non-Duelist has no Charger, so this is the plain Item status.
		if (Dungeon::hero->belongings.weapon_ != nullptr) {
			check(Dungeon::hero->belongings.weapon_->status().empty(),
			      "the equipped weapon's status resolves");
		}

		auto equippedWeapon = Dungeon::hero->belongings.weapon_;
		auto equippedArmor = Dungeon::hero->belongings.armor_;
		auto secondWeapon = Dungeon::hero->belongings.secondWep_;
		auto backpackItems = Dungeon::hero->belongings.backpack.items;
		Dungeon::hero->belongings.weapon_ = nullptr;
		Dungeon::hero->belongings.armor_ = nullptr;
		Dungeon::hero->belongings.secondWep_ = nullptr;
		Dungeon::hero->belongings.backpack.items.clear();

		GameScene::openBagWindow();
		check(GameScene::showingWindow(), "the bag window opens");
		sendKey(HAL_ACT_BACK, true);
		check(!GameScene::showingWindow(), "BACK closes the bag window");

		Dungeon::hero->belongings.backpack.items = backpackItems;
		Dungeon::hero->belongings.weapon_ = equippedWeapon;
		Dungeon::hero->belongings.armor_ = equippedArmor;
		Dungeon::hero->belongings.secondWep_ = secondWeapon;
	} else {
		GameScene::openBagWindow();
		check(!GameScene::showingWindow(),
		      "no hero means no bag window");
	}

	GameScene::openGameWindow();
	check(GameScene::showingWindow(), "the game menu opens");
	sendKey(HAL_ACT_BACK, true);
	check(!GameScene::showingWindow(), "BACK closes the game menu");

	GameScene::openSettingsWindow();
	check(GameScene::showingWindow(), "the settings window opens");
	sendKey(HAL_ACT_BACK, true);
	check(!GameScene::showingWindow(), "BACK closes the settings window");

	game.destroy();
	Dungeon::resetRun();
	GamesInProgress::selectedClass.reset();

	std::filesystem::remove_all(saveDir);

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave37_playable_flow: all %d checks passed\n", g_checks);
	return 0;
}
