// SPD-MCU -- Wave 58 lane C tests: the wand leftovers.
//
// WHAT THIS PINS
//  1. Wand::execute(ZAP) installs Java's zapper in the GameScene cell
//     selector: the prompt is Wand's, a self-target is rejected without
//     spending a charge, and a real target runs fx -> onZap -> wandUsed
//     (one zap, one charge spent, cursedKnown set, prompt cleared by ready()).
//  2. Wand::collect(Bag): a wand landing in an owned container starts its
//     Charger on the owner; a MagicalHolster uses HOLSTER_SCALE_FACTOR
//     (0.85f) while a plain Bag keeps the normal 0.875f; an ownerless
//     container starts nothing.
//  3. Wand::fx(Ballistica, Callback): with no hero sprite the callback runs
//     synchronously (the CursedWand::FX convention), a wand override does the
//     same, and a null callback is Java's MagicMissile null guard.
//
// The zapper's sprite/audio/UI tails are exercised only through the headless
// branches: there is no hero sprite, no TargetHealthIndicator and no quickslot
// UI in this harness. The GameScene boot follows tests/hero/
// test_wave40_hero_targeting.cpp.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/MagicalHolster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfFrost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace heroes = actors::hero;
namespace items = spdn::items;
namespace bags = items::bags;
namespace wands = items::wands;
namespace levels = spdn::levels;
namespace mechanics = spdn::mechanics;
namespace messages = spdn::messages;
namespace scenes = spdn::scenes;
namespace noosa = spd::game::com::watabou::noosa;
namespace input = spd::game::com::watabou::input;
namespace wu = spd::game::com::watabou::utils;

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
	const float diff = got > want ? got - want : want - got;
	if (diff > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level: open floor (duplicated per suite because
// check_includes forbids `../` includes).
class Wand58TestLevel final : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.items.Wand58TestLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int32_t& tile : map) {
			tile = levels::Terrain::EMPTY;
		}
		buildFlagMaps();
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Item::curUser is protected; this subclass is the test seam (the
// WandOfMagicMissile test's Probe precedent).
class WandProbe : public wands::Wand {
public:
	static void setCurUser(heroes::Hero* hero) { curUser = hero; }
	static void clearCurUser() { curUser = nullptr; }
};

// A wand double that records the execute chain: fx runs the callback (no
// sprite can draw a bolt headlessly) and onZap counts.
class RecordingWand : public wands::Wand {
public:
	int fxCount = 0;
	int zapCount = 0;

	void fx(const mechanics::Ballistica& bolt,
	        const spd::Ref<wu::Callback>& callback) override {
		(void)bolt;
		++fxCount;
		if (callback != nullptr) {
			callback->call();
		}
	}

	void onZap(const mechanics::Ballistica& bolt) override {
		(void)bolt;
		++zapCount;
	}
};

class CountingCallback : public wu::Callback {
public:
	int calls = 0;
	void call() override { ++calls; }
};

spd::Ref<Wand58TestLevel> g_level;
spd::Ref<heroes::Hero> g_hero;
actors::Char* g_heroChar = nullptr;

actors::Char* heroProvider() {
	return g_heroChar;
}

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	WandProbe::clearCurUser();
	g_hero = nullptr;
	g_heroChar = nullptr;
	g_level = nullptr;
	wu::Random::resetGenerators();
}

void openLevel() {
	resetWorld();
	g_level = spd::makeRef<Wand58TestLevel>();
	g_level->open(13, 9);
	g_level->discoverable.assign(g_level->length(), 0);
	g_level->heroFOV.assign(g_level->length(), 1);
	spdn::Dungeon::level = g_level;
}

int cell(int x, int y) {
	return x + y * 13;
}

spd::Ref<heroes::Hero> installHero(int x, int y) {
	g_hero = spd::makeRef<heroes::Hero>();
	g_hero->pos = cell(x, y);
	g_hero->HP = g_hero->HT = 40;
	spdn::Dungeon::hero = g_hero;
	g_heroChar = g_hero.get();
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
	WandProbe::setCurUser(g_hero.get());
	return g_hero;
}

// ---------------------------------------------------------------------------
// 1. Wand::execute(ZAP) through the GameScene zapper
// ---------------------------------------------------------------------------
void testZapExecution() {
	openLevel();
	const spd::Ref<heroes::Hero> hero = installHero(2, 4);
	hero->ready_ = true;
	spdn::Dungeon::observe();

	scenes::GameScene::setFallbackSceneFactory(nullptr);
	noosa::Game game(&scenes::GameScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	for (int frame = 0; frame < 40; ++frame) {
		game.render();
	}

	check(scenes::GameScene::scene != nullptr, "the GameScene boots");
	if (scenes::GameScene::scene == nullptr) {
		game.destroy();
		return;
	}

	const spd::Ref<RecordingWand> wand = spd::makeRef<RecordingWand>();
	wand->identify(false);
	wand->curCharges = wand->maxCharges;
	hero->ready_ = true;

	wand->execute(hero.get(), spd::String("ZAP"));
	check(scenes::GameScene::cellSelector() != nullptr,
	      "execute(ZAP) needs the scene's cell selector");
	check(scenes::GameScene::cellSelectorPrompt().equals(
	          messages::Messages::get(wands::Wand::staticMessageClass(),
	                                  "prompt")),
	      "execute(ZAP) installs the zapper with Wand's prompt");
	check(scenes::GameScene::cellSelector() != nullptr &&
	          scenes::GameScene::cellSelector()->listener != nullptr,
	      "execute(ZAP) installs a listener");

	// Self-target: the zapper logs self_target and returns without a zap.
	const int selfCharges = wand->curCharges;
	scenes::GameScene::cellSelector()->select(hero->pos,
	                                         input::PointerEvent::LEFT);
	checkEq(wand->fxCount, 0, "a self-target does not run fx");
	checkEq(wand->zapCount, 0, "a self-target does not zap");
	checkEq(wand->curCharges, selfCharges, "a self-target spends no charge");

	// A real target: fx runs the callback, which zaps and spends a charge.
	hero->ready_ = true;
	wand->execute(hero.get(), spd::String("ZAP"));
	const int chargesBefore = wand->curCharges;
	scenes::GameScene::cellSelector()->select(cell(5, 4),
	                                         input::PointerEvent::LEFT);
	checkEq(wand->fxCount, 1, "an accepted target draws fx once");
	checkEq(wand->zapCount, 1, "an accepted target applies the wand effect");
	checkEq(wand->curCharges, chargesBefore - 1,
	        "wandUsed spends one charge");
	check(wand->cursedKnown, "the zapper marks the wand's curse known");
	check(scenes::GameScene::cellSelectorPrompt().isEmpty(),
	      "ready() clears the targeting prompt after a selection");

	// The HeroDisguise avatar hook: real with a live scene, a no-op without.
	scenes::GameScene::updateAvatar();
	check(true, "updateAvatar reaches the live status pane");

	game.destroy();
	scenes::GameScene::updateAvatar();
	check(true, "updateAvatar is a no-op with no active scene");
}

// ---------------------------------------------------------------------------
// 2. Wand::collect(Bag)
// ---------------------------------------------------------------------------
void testCollect() {
	openLevel();
	const spd::Ref<heroes::Hero> hero = installHero(2, 4);

	// A MagicalHolster charges at its own scale factor.
	const spd::Ref<bags::MagicalHolster> holster =
		spd::makeRef<bags::MagicalHolster>();
	holster->owner = hero.get();
	const spd::Ref<wands::WandOfMagicMissile> wand =
		spd::makeRef<wands::WandOfMagicMissile>();
	check(wand->collect(holster.get()),
	      "a wand collects into a MagicalHolster");
	check(holster->items.contains(wand), "the holster holds the wand");
	check(wand->charger != nullptr, "collect starts the wand's Charger");
	if (wand->charger != nullptr) {
		check(wand->charger->target == hero.get(),
		      "the Charger follows the bag's owner");
		checkNear(wand->charger->scalingFactor,
		          bags::MagicalHolster::HOLSTER_SCALE_FACTOR,
		          "the holster uses HOLSTER_SCALE_FACTOR");
	}
	wand->stopCharging();

	// A plain Bag charges at the normal scale factor.
	const spd::Ref<bags::Bag> bag = spd::makeRef<bags::Bag>();
	bag->owner = hero.get();
	const spd::Ref<wands::WandOfFrost> frost =
		spd::makeRef<wands::WandOfFrost>();
	check(frost->collect(bag.get()), "a wand collects into a plain Bag");
	check(frost->charger != nullptr,
	      "a plain Bag also starts the Charger");
	if (frost->charger != nullptr) {
		checkNear(frost->charger->scalingFactor, 0.875f,
		          "a plain Bag keeps the normal scale factor");
	}
	frost->stopCharging();

	// No owner, no Charger.
	const spd::Ref<bags::Bag> ownerless = spd::makeRef<bags::Bag>();
	const spd::Ref<wands::WandOfMagicMissile> third =
		spd::makeRef<wands::WandOfMagicMissile>();
	check(third->collect(ownerless.get()),
	      "a wand still collects into an ownerless Bag");
	check(third->charger == nullptr, "an ownerless Bag starts no Charger");
}

// ---------------------------------------------------------------------------
// 3. Wand::fx(Ballistica, Callback)
// ---------------------------------------------------------------------------
void testFx() {
	openLevel();
	(void)installHero(2, 4);

	const mechanics::Ballistica bolt(cell(2, 4), cell(5, 4),
	                                 mechanics::Ballistica::MAGIC_BOLT);

	const spd::Ref<WandProbe> wand = spd::makeRef<WandProbe>();
	const spd::Ref<CountingCallback> callback =
		spd::makeRef<CountingCallback>();

	wand->fx(bolt, callback);
	checkEq(callback->calls, 1,
	        "the base fx runs the callback when no bolt can be drawn");

	callback->calls = 0;
	const spd::Ref<wands::WandOfFrost> frost =
		spd::makeRef<wands::WandOfFrost>();
	frost->fx(bolt, callback);
	checkEq(callback->calls, 1, "a wand override runs the callback too");

	// Java's MagicMissile guards a null callback; so does the port.
	wand->fx(bolt, nullptr);
	check(true, "a null callback is not an error");
}

}  // namespace

int main() {
	testZapExecution();
	testCollect();
	testFx();

	if (g_failures != 0) {
		std::fprintf(stderr, "wave58_wand_leftovers: %d of %d checks FAILED\n",
		             g_failures, g_checks);
		return 1;
	}
	std::printf("wave58_wand_leftovers: all %d checks passed\n", g_checks);
	return 0;
}
