// SPD-MCU -- Wave 48 lane D: bosses' Doom debuff, death-cause plumbing, key
// display and menu pickup.
//
// WHAT THIS PINS
//  1. Doom (actors.buffs.Doom): NEGATIVE + announced, BuffIndicator.CORRUPT,
//     its JVM name registered in the class registry, and the +67% incoming
//     damage Char::damage applies while it is attached.
//  2. Hero's death-cause plumbing: damage() records its DamageSource, so a
//     direct die() after a damage() still resolves the right Hero.Doom and
//     runs onDeath exactly once; a non-Doom source resolves to no cause, a
//     detached buff source is not resolved, and a bare die() with no prior
//     damage() has no cause at all.
//  3. GameScene::updateKeyDisplay() -> MenuPane::updateKeys() -> the journal
//     button's key display follows Notes' key records, and
//     GameScene::pickUpJournal() -> MenuPane::pickup() shows the picked-up
//     indicator. Both are no-ops with no active scene.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Doom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Ankh.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/MenuPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TargetHealthIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndResurrect.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero_ns = actors::hero;
namespace ui = game::ui;
namespace windows = game::windows;
namespace noosa = spd::game::com::watabou::noosa;

using hero_ns::Hero;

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

const char* const kDoomName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Doom";

// The smallest concrete Level (Level is abstract), as tests/scenes uses it.
class TestLevel : public game::levels::Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevel";
	}
};

actors::Char* heroAsChar() {
	return game::Dungeon::hero.get();
}

// A Poison that is a Hero.Doom with an observable onDeath body: the cause
// plumbing can be pinned without entering the real onDeath tail (Badges,
// Dungeon.fail, GLog).
class ProbePoison : public buffs::Poison {
public:
	int onDeathCalls = 0;
	void onDeath() override { ++onDeathCalls; }
};

// A headless hero: talents initialised (the death path reads them), no sprite,
// installed as Dungeon.hero.
spd::Ref<Hero> makeHero() {
	const spd::Ref<Hero> h = spd::makeRef<Hero>();
	hero_ns::talent::initClassTalents(*h);
	game::Dungeon::hero = h;
	return h;
}

// ---------------------------------------------------------------------------
// 1. Doom -- the buff itself
// ---------------------------------------------------------------------------
void testDoomBuff() {
	const spd::Ref<buffs::Doom> doom = spd::makeRef<buffs::Doom>();

	// Constructing it links Doom.cpp, so its SPD_REGISTER_CLASS initializer
	// has run by the time the registry is queried.
	check(spd::findClass(kDoomName) != nullptr, "Doom is registered");
	check(doom->isInstanceOf(kDoomName), "Doom answers its JVM name");
	check(doom->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff"),
	      "Doom is a Buff");

	check(doom->type == buffs::Buff::buffType::NEGATIVE,
	      "Doom is a NEGATIVE buff");
	check(doom->announced, "Doom is announced");
	checkEq(doom->icon(), ui::BuffIndicator::CORRUPT, "Doom icon is CORRUPT");

	// fx(true)/fx(false) with the headless null sprite are no-ops (Java would
	// NPE); a real sprite queues CharSprite.State.DARKENED (see Doom.cpp).
	const spd::Ref<Hero> h = makeHero();
	doom->attachTo(*h);
	check(h->buff(kDoomName) != nullptr, "Doom attaches to a hero");
	doom->fx(true);
	doom->fx(false);
	doom->detach();
	check(h->buff(kDoomName) == nullptr, "Doom detaches");
}

// ---------------------------------------------------------------------------
// 2. Doom's effect -- Char::damage's +67% amplification
// ---------------------------------------------------------------------------
void testDoomAmplifiesDamage() {
	const spd::Ref<Hero> h = makeHero();
	h->HP = h->HT = 100;

	const spd::Ref<buffs::Doom> doom = spd::makeRef<buffs::Doom>();
	doom->attachTo(*h);
	// 10 * 1.67 = 16.7 -> round = 17.
	h->damage(10, actors::Char::DamageSource("com.spdtest.wave48.Hit"));
	checkEq(h->HP, 83, "Doom multiplies incoming damage by 1.67");

	doom->detach();
	h->HP = 100;
	h->damage(10, actors::Char::DamageSource("com.spdtest.wave48.Hit"));
	checkEq(h->HP, 90, "without Doom the hit is unamplified");
}

// ---------------------------------------------------------------------------
// 3. Death-cause plumbing -- damage() records, a direct die() resolves
// ---------------------------------------------------------------------------
void testDirectDieAfterDamage() {
	windows::WndResurrect::instance = nullptr;
	const spd::Ref<Hero> h = makeHero();
	h->HP = h->HT = 20;
	h->belongings.backpack.items.add(spd::makeRef<game::items::Ankh>());

	const spd::Ref<ProbePoison> probe = spd::makeRef<ProbePoison>();
	probe->attachTo(*h);

	// A non-lethal hit records its source and runs nothing.
	h->damage(1, actors::Char::DamageSource(*probe));
	check(h->HP < 20, "the probe hit lands");
	checkEq(probe->onDeathCalls, 0, "a non-lethal hit runs no onDeath");

	// A later direct die() still sees the recorded source: the unblessed-ankh
	// branch calls the Doom cause's onDeath exactly like Java.
	h->die();
	checkEq(probe->onDeathCalls, 1,
	        "a direct die() after damage() runs onDeath once");
	check(windows::WndResurrect::instance != nullptr,
	      "the ankh branch owns the death");

	// The cause is consumed: a second die() runs nothing again.
	h->die();
	checkEq(probe->onDeathCalls, 1, "the recorded cause is consumed");

	windows::WndResurrect::instance = nullptr;
}

void testNonDoomSource() {
	windows::WndResurrect::instance = nullptr;
	const spd::Ref<Hero> h = makeHero();
	h->HP = h->HT = 20;
	h->belongings.backpack.items.add(spd::makeRef<game::items::Ankh>());

	const spd::Ref<ProbePoison> probe = spd::makeRef<ProbePoison>();
	probe->attachTo(*h);

	// The attached Poison is not the recorded source, and Haste is no Doom.
	h->damage(1, actors::Char::DamageSource(
	                 "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	                 "Haste"));
	h->die();
	checkEq(probe->onDeathCalls, 0,
	        "a non-Doom source does not run another buff's onDeath");

	windows::WndResurrect::instance = nullptr;
}

void testDetachedSource() {
	windows::WndResurrect::instance = nullptr;
	const spd::Ref<Hero> h = makeHero();
	h->HP = h->HT = 20;
	h->belongings.backpack.items.add(spd::makeRef<game::items::Ankh>());

	const spd::Ref<ProbePoison> probe = spd::makeRef<ProbePoison>();
	probe->attachTo(*h);
	h->damage(1, actors::Char::DamageSource(*probe));
	// The buff left the hero between the hit and the bare die(): the recorded
	// non-owning pointer is not followed (Hero::die documents the guard).
	probe->detach();
	h->die();
	checkEq(probe->onDeathCalls, 0, "a detached buff source is not resolved");

	windows::WndResurrect::instance = nullptr;
}

void testBareDieHasNoCause() {
	windows::WndResurrect::instance = nullptr;
	const spd::Ref<Hero> h = makeHero();
	h->HP = h->HT = 20;
	h->belongings.backpack.items.add(spd::makeRef<game::items::Ankh>());

	const spd::Ref<ProbePoison> probe = spd::makeRef<ProbePoison>();
	probe->attachTo(*h);

	// No damage() before die(): Java's die(Object cause) has a cause, the
	// port's parameterless die() has none (the documented limitation).
	h->die();
	checkEq(probe->onDeathCalls, 0, "a bare die() has no cause");
	check(windows::WndResurrect::instance != nullptr,
	      "the ankh branch still runs");

	windows::WndResurrect::instance = nullptr;
}

// ---------------------------------------------------------------------------
// 4. Key display and menu pickup -- GameScene -> MenuPane wiring
// ---------------------------------------------------------------------------
void testKeyDisplayAndPickup() {
	check(game::scenes::GameScene::scene != nullptr, "GameScene is live");
	if (game::scenes::GameScene::scene == nullptr) return;
	ui::MenuPane* const menu = game::scenes::GameScene::scene->menuPane();
	check(menu != nullptr, "GameScene owns a MenuPane");
	if (menu == nullptr) return;

	// Java (:376): add( new TargetHealthIndicator() ) -- the singleton
	// QuickSlotButton targets is installed by the live scene.
	check(ui::TargetHealthIndicator::instance != nullptr,
	      "GameScene constructs the TargetHealthIndicator");

	game::journal::Notes::reset();

	// The key display is recomputed from Notes' key records.
	game::scenes::GameScene::updateKeyDisplay();
	checkEq(menu->keyDisplayCount(), 0, "no recorded keys -> empty display");

	game::journal::Notes::add(
		spd::makeRef<game::items::keys::IronKey>(game::Dungeon::depth));
	game::scenes::GameScene::updateKeyDisplay();
	checkEq(menu->keyDisplayCount(), 1, "updateKeyDisplay shows one key");

	// A second key of the same depth merges into the same record's quantity.
	game::journal::Notes::add(
		spd::makeRef<game::items::keys::IronKey>(game::Dungeon::depth));
	game::scenes::GameScene::updateKeyDisplay();
	checkEq(menu->keyDisplayCount(), 2, "a merged key record counts twice");

	game::journal::Notes::reset();
	game::scenes::GameScene::updateKeyDisplay();
	checkEq(menu->keyDisplayCount(), 0, "cleared keys -> empty display");

	// pickUpJournal routes the item to the menu's picked-up indicator.
	check(!menu->pickedUpVisible(), "the picked-up indicator starts hidden");
	const spd::Ref<game::items::keys::IronKey> key =
		spd::makeRef<game::items::keys::IronKey>(game::Dungeon::depth);
	game::scenes::GameScene::pickUpJournal(key, 45);
	check(menu->pickedUpVisible(),
	      "pickUpJournal shows the menu's picked-up indicator");
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	const int savedInterfaceSize = game::SPDSettings::interfaceSize();
	game::SPDSettings::interfaceSize(2);

	// A live world for the scene: a walled level with an open interior.
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(10, 10);
	for (int y = 0; y < 10; ++y) {
		for (int x = 0; x < 10; ++x) {
			const bool border = x == 0 || y == 0 || x == 9 || y == 9;
			level->map[static_cast<size_t>(y * 10 + x)] =
				border ? game::levels::Terrain::WALL
				       : game::levels::Terrain::EMPTY;
		}
	}
	level->map[static_cast<size_t>(1 * 10 + 1)] =
		game::levels::Terrain::ENTRANCE;
	level->map[static_cast<size_t>(8 * 10 + 8)] =
		game::levels::Terrain::EXIT;
	level->buildFlagMaps();

	// The scene's hero stays alive for the whole run; the death tests install
	// their own sprite-less heroes on top of Dungeon.hero.
	const spd::Ref<Hero> sceneHero = spd::makeRef<Hero>();
	sceneHero->pos = 4 * 10 + 5;
	game::Dungeon::hero = sceneHero;
	game::Dungeon::level = level;
	game::Dungeon::setHeroCharProvider(&heroAsChar);
	game::Dungeon::depth = 1;
	game::Dungeon::branch = 0;
	game::Dungeon::observe();

	noosa::Game game(&game::scenes::GameScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	for (int frame = 0; frame < 40; ++frame) {
		game.render();
	}

	testDoomBuff();
	testDoomAmplifiesDamage();
	testDirectDieAfterDamage();
	testNonDoomSource();
	testDetachedSource();
	testBareDieHasNoCause();
	testKeyDisplayAndPickup();

	// With no active scene both entry points are Java's null-scene no-ops.
	game.destroy();
	check(game::scenes::GameScene::scene == nullptr,
	      "destroy() clears GameScene::scene");
	game::scenes::GameScene::updateKeyDisplay();
	game::scenes::GameScene::pickUpJournal(
		spd::makeRef<game::items::keys::IronKey>(game::Dungeon::depth), 0);
	check(true, "both entry points survive a null scene");
	check(ui::TargetHealthIndicator::instance == nullptr,
	      "destroy() unregisters the target health indicator");

	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	game::Dungeon::level = nullptr;
	game::SPDSettings::interfaceSize(savedInterfaceSize);

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
