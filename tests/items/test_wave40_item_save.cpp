// Wave 40 lane B: the identification handler save/restore of Scroll, Potion
// and Ring, the item save tails, and Rankings scoring.
//
// WHAT THIS PINS
//  1. Scroll: the <SimpleName>_label/_known handler keys, a known-flag
//     round-trip through Scroll::saveSelectively/restore (with clearLabels()
//     in between), and an item Bundle round-trip (quantity, upgrade level,
//     cursed/cursedKnown).
//  2. Potion: the same handler round-trip through saveSelectively/restore,
//     plus an item Bundle round-trip.
//  3. Ring: the same handler round-trip, plus the Ring item Bundle
//     round-trip with the `levels_to_ID` key.
//  4. Rankings.Record: every field through storeInBundle/restoreFromBundle,
//     including the nullable cause, enum class, optional date/version and
//     the nested gameData Bundle.
//  5. Rankings::calculateScore: the 1.3.0+ formula (progress/treasure/
//     explore/boss/quest, win and ascend multipliers) and the pre-1.3.0
//     formula, against hand-computed values.
//  6. Rankings::saveGameData/loadGameData: the gameData keys, the handler
//     bundle carrying a quickslotted potion, and the hero/seed/score
//     round-trip.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfUpgrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace scrolls = items::scrolls;
namespace potions = items::potions;
namespace rings = items::rings;
namespace hero = spdn::actors::hero;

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

void checkStr(const spd::String& got, const char* want, const char* what) {
	++g_checks;
	if (got != spd::String(want)) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

// Adopts the registry's raw pointer the way the existing item tests do.
template <class T>
spd::Ref<T> restoreThroughBundle(spd::Bundle& itemBundle,
                                 const char* className) {
	itemBundle.putString("__className", className);
	spd::Bundle parent;
	parent.putBundle("it", itemBundle);
	spd::Bundlable* const raw = parent.get("it");
	check(raw != nullptr, "Bundle.get restores through the registry");
	if (raw == nullptr) return nullptr;
	return spd::Ref<T>(static_cast<T*>(raw));
}

// The shared-owner seam Dungeon::loadGame also installs while a hero is
// restored (Buff::attachTo -> Char::add -> selfRefAsActor).
spdn::actors::Char* testHeroAsChar() {
	return spdn::Dungeon::hero.get();
}

// ---------------------------------------------------------------------------
// 1. Scroll
// ---------------------------------------------------------------------------
void testScroll() {
	scrolls::Scroll::initLabels();
	scrolls::ScrollOfUpgrade unknown;
	check(!unknown.isKnown(), "scroll starts unknown after initLabels");

	unknown.identify(true);
	check(unknown.isKnown(), "identify() marks the scroll class known");

	spd::ArrayList<spd::Ref<items::Item>> owned;
	owned.add(spd::makeRef<scrolls::ScrollOfUpgrade>());
	spd::Bundle handler;
	scrolls::Scroll::saveSelectively(handler, owned);
	check(handler.contains("ScrollOfUpgrade_label"),
	      "handler writes <SimpleName>_label");
	check(handler.contains("ScrollOfUpgrade_known"),
	      "handler writes <SimpleName>_known");
	check(handler.getBoolean("ScrollOfUpgrade_known"),
	      "the known flag is true after identify()");

	scrolls::Scroll::clearLabels();
	scrolls::ScrollOfUpgrade fresh;
	check(!fresh.isKnown(), "clearLabels() drops the handler state");

	scrolls::Scroll::restore(handler);
	check(fresh.isKnown(), "restore() brings the known flag back");

	// The item's own Bundle block: quantity, upgrade level, curse flags.
	scrolls::ScrollOfUpgrade scroll;
	scroll.quantity(3);
	scroll.level(2);
	scroll.levelKnown = true;
	scroll.cursed = true;
	scroll.cursedKnown = true;
	spd::Bundle b;
	scroll.storeInBundle(b);
	const spd::Ref<scrolls::ScrollOfUpgrade> restored = restoreThroughBundle<
		scrolls::ScrollOfUpgrade>(
		b, "com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		   "ScrollOfUpgrade");
	check(restored != nullptr, "scroll restored");
	if (restored != nullptr) {
		checkEq(restored->quantity(), 3, "scroll quantity round-trip");
		checkEq(restored->level(), 2, "scroll upgrade level round-trip");
		check(restored->levelKnown, "scroll levelKnown round-trip");
		check(restored->cursed, "scroll cursed round-trip");
		check(restored->cursedKnown, "scroll cursedKnown round-trip");
	}
}

// ---------------------------------------------------------------------------
// 2. Potion
// ---------------------------------------------------------------------------
void testPotion() {
	potions::Potion::initColors();
	potions::PotionOfHealing unknown;
	check(!unknown.isKnown(), "potion starts unknown after initColors");

	unknown.identify(true);
	check(unknown.isKnown(), "identify() marks the potion class known");

	spd::ArrayList<spd::Ref<items::Item>> owned;
	owned.add(spd::makeRef<potions::PotionOfHealing>());
	spd::Bundle handler;
	potions::Potion::saveSelectively(handler, owned);
	check(handler.contains("PotionOfHealing_label"),
	      "potion handler writes <SimpleName>_label");
	check(handler.getBoolean("PotionOfHealing_known"),
	      "potion known flag is true after identify()");

	potions::Potion::clearColors();
	potions::PotionOfHealing fresh;
	check(!fresh.isKnown(), "clearColors() drops the handler state");

	potions::Potion::restore(handler);
	check(fresh.isKnown(), "potion restore() brings the known flag back");

	potions::PotionOfHealing potion;
	potion.quantity(2);
	potion.level(1);
	potion.levelKnown = true;
	potion.cursed = true;
	potion.cursedKnown = true;
	spd::Bundle b;
	potion.storeInBundle(b);
	const spd::Ref<potions::PotionOfHealing> restored = restoreThroughBundle<
		potions::PotionOfHealing>(
		b, "com.shatteredpixel.shatteredpixeldungeon.items.potions."
		   "PotionOfHealing");
	check(restored != nullptr, "potion restored");
	if (restored != nullptr) {
		checkEq(restored->quantity(), 2, "potion quantity round-trip");
		checkEq(restored->level(), 1, "potion upgrade level round-trip");
		check(restored->cursed, "potion cursed round-trip");
		check(restored->cursedKnown, "potion cursedKnown round-trip");
	}
}

// ---------------------------------------------------------------------------
// 3. Ring
// ---------------------------------------------------------------------------
void testRing() {
	rings::Ring::initGems();
	const spd::Ref<rings::RingOfHaste> unknown = spd::makeRef<rings::RingOfHaste>();
	check(!unknown->isKnown(), "ring starts unknown after initGems");

	unknown->identify();
	check(unknown->isKnown(), "identify() marks the ring class known");

	spd::ArrayList<spd::Ref<items::Item>> owned;
	owned.add(spd::makeRef<rings::RingOfHaste>());
	spd::Bundle handler;
	rings::Ring::saveSelectively(handler, owned);
	check(handler.contains("RingOfHaste_label"),
	      "ring handler writes <SimpleName>_label");
	check(handler.getBoolean("RingOfHaste_known"),
	      "ring known flag is true after identify()");

	rings::Ring::clearGems();
	const spd::Ref<rings::RingOfHaste> fresh = spd::makeRef<rings::RingOfHaste>();
	check(!fresh->isKnown(), "clearGems() drops the handler state");

	rings::Ring::restore(handler);
	check(fresh->isKnown(), "ring restore() brings the known flag back");

	// The Ring item Bundle block: level, curse flags and `levels_to_ID`.
	const spd::Ref<rings::RingOfHaste> ring = spd::makeRef<rings::RingOfHaste>();
	ring->level(2);
	ring->levelKnown = true;
	ring->cursed = true;
	ring->cursedKnown = true;
	ring->setIDReady();  // levels_to_ID = -1
	spd::Bundle b;
	ring->storeInBundle(b);
	checkEq(b.getFloat("levels_to_ID") == -1.0f ? -1 : 0, -1,
	        "ring writes levels_to_ID");
	const spd::Ref<rings::RingOfHaste> restored = restoreThroughBundle<
		rings::RingOfHaste>(
		b, "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfHaste");
	check(restored != nullptr, "ring restored");
	if (restored != nullptr) {
		checkEq(restored->level(), 2, "ring upgrade level round-trip");
		check(restored->cursed, "ring cursed round-trip");
		check(restored->cursedKnown, "ring cursedKnown round-trip");
	}
}

// ---------------------------------------------------------------------------
// 4. Rankings.Record
// ---------------------------------------------------------------------------
void testRankingsRecord() {
	spdn::Rankings::Record rec;
	rec.win = true;
	rec.ascending = true;
	rec.score = 4321;
	rec.heroClass = hero::HeroClass::MAGE;
	rec.armorTier = 3;
	rec.herolevel = 8;
	rec.depth = 14;
	rec.customSeed = spd::String("WAVE-40");
	rec.daily = true;
	rec.gameID = spd::String("wave40-record-id");
	rec.date = spd::String("2026-12-16");
	rec.version = spd::String("v4.0.3");
	rec.cause = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat");
	spd::Bundle gameData;
	gameData.putInt("probe", 42);
	rec.gameData = gameData;

	spd::Bundle b;
	rec.storeInBundle(b);
	const spd::Ref<spdn::Rankings::Record> restored =
		restoreThroughBundle<spdn::Rankings::Record>(
			b,
			"com.shatteredpixel.shatteredpixeldungeon.Rankings$Record");
	check(restored != nullptr, "ranking record restored");
	if (restored == nullptr) return;

	check(restored->win, "record win round-trip");
	check(restored->ascending, "record ascending round-trip");
	checkEq(restored->score, 4321, "record score round-trip");
	check(restored->heroClass.has_value() &&
	          *restored->heroClass == hero::HeroClass::MAGE,
	      "record hero class round-trip");
	checkEq(restored->armorTier, 3, "record armor tier round-trip");
	checkEq(restored->herolevel, 8, "record hero level round-trip");
	checkEq(restored->depth, 14, "record depth round-trip");
	checkStr(restored->customSeed, "WAVE-40", "record custom seed");
	check(restored->daily, "record daily round-trip");
	checkStr(restored->gameID, "wave40-record-id", "record game id");
	check(restored->date.has_value(), "record date present");
	check(restored->version.has_value(), "record version present");
	check(restored->cause != nullptr, "record cause round-trip");
	check(restored->gameData.has_value(), "record game data present");
	if (restored->gameData.has_value()) {
		checkEq(restored->gameData->getInt("probe"), 42,
		        "record game data round-trip");
	}
	check(!restored->desc().isEmpty(), "record desc() still resolves");
}

// ---------------------------------------------------------------------------
// 5. Rankings::calculateScore
// ---------------------------------------------------------------------------
void testCalculateScore() {
	spdn::Dungeon::hero = spd::makeRef<hero::Hero>();
	spdn::Dungeon::hero->lvl = 5;
	spdn::Dungeon::challenges = 0;
	spdn::Dungeon::initialVersion = spdn::levels::Level::GAME_VERSION_CODE;

	spdn::Statistics::deepestFloor = 10;
	spdn::Statistics::goldCollected = 1000;
	spdn::Statistics::heldItemValue = 100;  // skips the belongings sweep
	spdn::Statistics::floorsExplored.clear();
	spdn::Statistics::floorsExplored.put(1, 0.5f);
	spdn::Statistics::bossScores = {0, 10, 20, 0, 0};
	spdn::Statistics::questScores = {5, 0, 0, 0, 0};
	spdn::Statistics::gameWon = false;
	spdn::Statistics::ascended = false;

	// progress = 5*10*65 = 3250; treasure = 1000+100 = 1100;
	// explore = round(0.5*50) = 25; boss = 30; quest = 5 -> 4410.
	checkEq(spdn::Rankings::INSTANCE.calculateScore(), 4410,
	        "1.3.0+ score formula");

	spdn::Statistics::gameWon = true;
	spdn::Statistics::ascended = true;
	// winMultiplier = 1 + 1 + 0.5 = 2.5 -> 4410 * 2.5 = 11025.
	checkEq(spdn::Rankings::INSTANCE.calculateScore(), 11025,
	        "1.3.0+ score with win+ascend multipliers");

	// Pre-1.3.0: progress = 5*10*100 = 5000; treasure = min(1000, 30000);
	// winMultiplier = 2 -> (5000+1000)*2 = 12000.
	spdn::Dungeon::initialVersion = spdn::ShatteredPixelDungeon::v1_2_3;
	spdn::Statistics::gameWon = true;
	spdn::Statistics::ascended = false;
	checkEq(spdn::Rankings::INSTANCE.calculateScore(), 12000,
	        "pre-1.3.0 score formula");

	spdn::Dungeon::hero = nullptr;
}

// ---------------------------------------------------------------------------
// 6. Rankings::saveGameData / loadGameData
// ---------------------------------------------------------------------------
void testRankingsGameData() {
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::quickslot.reset();
	spdn::Dungeon::LimitedDrops::reset();
	spdn::actors::Actor::clear();
	spdn::Dungeon::hero = spd::makeRef<hero::Hero>();
	spdn::Dungeon::setHeroCharProvider(&testHeroAsChar);
	hero::initHero(hero::HeroClass::WARRIOR, *spdn::Dungeon::hero);
	spdn::Dungeon::hero->lvl = 4;

	// A quickslotted potion in the backpack exercises the handler save (items
	// outside the quickslot are trimmed from the ranking data, like Java).
	const spd::Ref<potions::PotionOfHealing> potion =
		spd::makeRef<potions::PotionOfHealing>();
	potion->collect();
	spdn::Dungeon::quickslot.setSlot(2, potion);

	spdn::Dungeon::challenges = 0;
	spdn::Dungeon::initialVersion = spdn::levels::Level::GAME_VERSION_CODE;
	spdn::Dungeon::seed = 12345;
	spdn::Dungeon::customSeedText = spd::String("SEED-1");
	spdn::Dungeon::daily = false;
	spdn::Dungeon::dailyReplay = false;
	spdn::Statistics::deepestFloor = 3;
	spdn::Statistics::highestAscent = 0;
	spdn::Statistics::goldCollected = 0;
	spdn::Statistics::heldItemValue = 1;  // keeps calculateScore off the crystal
	spdn::Statistics::floorsExplored.clear();
	spdn::Statistics::bossScores = {0, 0, 0, 0, 0};
	spdn::Statistics::questScores = {0, 0, 0, 0, 0};
	spdn::Statistics::gameWon = false;
	spdn::Statistics::ascended = false;
	spdn::Rankings::INSTANCE.records.clear();
	spdn::Rankings::INSTANCE.recordsLoaded = true;

	spdn::Rankings::Record rec;
	rec.win = false;
	spdn::Rankings::INSTANCE.saveGameData(rec);
	check(rec.gameData.has_value(), "saveGameData writes gameData");
	if (rec.gameData.has_value()) {
		check(rec.gameData->contains("hero"), "gameData has hero");
		check(rec.gameData->contains("stats"), "gameData has stats");
		check(rec.gameData->contains("badges"), "gameData has badges");
		check(rec.gameData->contains("handlers"), "gameData has handlers");
		check(rec.gameData->contains("challenges"),
		      "gameData has challenges");
		check(rec.gameData->contains("game_version"),
		      "gameData has game_version");
		check(rec.gameData->contains("seed"), "gameData has seed");
		checkEq(rec.gameData->getLong("seed"), 12345, "gameData seed value");
		spd::Bundle handlers = rec.gameData->getBundle("handlers");
		check(handlers.contains("PotionOfHealing_label"),
		      "handlers saved the backpack potion");
	}

	spdn::Dungeon::hero = nullptr;
	spdn::Rankings::INSTANCE.loadGameData(rec);
	check(spdn::Dungeon::hero != nullptr, "loadGameData restores the hero");
	if (spdn::Dungeon::hero != nullptr) {
		checkEq(spdn::Dungeon::hero->lvl, 4, "hero level round-trip");
		check(spdn::Dungeon::hero->heroClass == hero::HeroClass::WARRIOR,
		      "hero class round-trip");
		check(!spdn::Dungeon::hero->belongings.backpack.items.isEmpty(),
		      "hero backpack round-trips");
	}
	checkEq(spdn::Dungeon::seed, 12345, "seed round-trip");
	// progress 4*3*65 = 780, treasure 0+1 -> 781 with both multipliers 1.
	checkEq(rec.score, 781, "loadGameData recalculates the score");

	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::quickslot.reset();
	spdn::Dungeon::LimitedDrops::reset();
	spdn::actors::Actor::clear();
}

}  // namespace

int main() {
	testScroll();
	testPotion();
	testRing();
	testRankingsRecord();
	testCalculateScore();
	testRankingsGameData();

	if (g_failures == 0) {
		std::printf("test_wave40_item_save: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave40_item_save: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
