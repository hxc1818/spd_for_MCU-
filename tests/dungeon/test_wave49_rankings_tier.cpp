// Wave 49 lane D: Rankings::submit pins the record's armor tier from
// Hero::tier() (Java Rankings.java:113: rec.armorTier = Dungeon.hero.tier()).
//
// WHAT THIS PINS
//  1. No armor: the submitted record's armorTier is 0 and Hero::tier() is 0.
//  2. Plain armor: the record keeps the armor's tier - ClothArmor 1,
//     LeatherArmor 2 - and each submit reads the hero's armor at submit time,
//     so the older record keeps its own value.
//  3. ClassArmor: the record is 6 even though WarriorArmor's base Armor is
//     tier 5 (Hero.java:464-473 returns 6 for ClassArmor).
//
// WHY A NEW FILE: no existing rankings test reads submit()'s armorTier.
// tests/items/test_wave40_item_save.cpp pins the Record bundle round-trip (a
// hand-set armorTier), and tests/scenes/test_wave47_endgame.cpp /
// tests/scenes/test_wave45_full_run.cpp pin the win/loss submit flows without
// the tier.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <filesystem>

#include "hal/hal.h"
#include "hal_stub.h"

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/LeatherArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/WarriorArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/FileUtils.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace armor = spdn::items::armor;
namespace hero = spdn::actors::hero;
namespace watabou = spd::game::com::watabou;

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

// The shared-owner seam Dungeon::loadGame also installs while a hero is
// restored (Buff::attachTo -> Char::add -> selfRefAsActor).
spdn::actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

// Submits one losing record and returns the record submit() just filed
// (nullptr if submit did not add exactly one).
spd::Ref<spdn::Rankings::Record> submitRecord(const spd::Class* cause) {
	const int before = spdn::Rankings::INSTANCE.records.size();
	spdn::Rankings::INSTANCE.submit(false, cause);
	if (spdn::Rankings::INSTANCE.records.size() != before + 1) {
		return nullptr;
	}
	return spdn::Rankings::INSTANCE.records.get(
		spdn::Rankings::INSTANCE.lastRecord);
}

// The static state submit() reads, kept minimal and deterministic: held item
// value is pre-computed so calculateScore() skips the belongings sweep.
void prepareSubmitState() {
	spdn::Dungeon::hero->lvl = 5;
	spdn::Dungeon::challenges = 0;
	spdn::Dungeon::initialVersion = spdn::levels::Level::GAME_VERSION_CODE;
	spdn::Dungeon::seed = 12345;
	spdn::Dungeon::customSeedText = spd::String("");
	spdn::Dungeon::daily = false;
	spdn::Dungeon::dailyReplay = false;
	spdn::Statistics::deepestFloor = 3;
	spdn::Statistics::highestAscent = 0;
	spdn::Statistics::goldCollected = 0;
	spdn::Statistics::heldItemValue = 1;
	spdn::Statistics::floorsExplored.clear();
	spdn::Statistics::bossScores = {0, 0, 0, 0, 0};
	spdn::Statistics::questScores = {0, 0, 0, 0, 0};
	spdn::Statistics::gameWon = false;
	spdn::Statistics::ascended = false;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// Rankings::save() writes rankings.dat through the HAL file stub.
	const std::filesystem::path saveDir =
		std::filesystem::temp_directory_path() /
		"spd_wave49_rankings_tier";
	std::filesystem::remove_all(saveDir);
	hal_stub_files_reset(saveDir.string().c_str());
	watabou::utils::FileUtils::setDefaultFileProperties(
		watabou::utils::FileUtils::FileType::Local, spd::String(""));

	spdn::Dungeon::resetRun();
	spdn::Dungeon::quickslot.reset();
	spdn::Dungeon::LimitedDrops::reset();
	spdn::actors::Actor::clear();
	spdn::Rankings::INSTANCE.unload();

	// A real run's hero, not a bare constructed one: HeroClass::initHero()
	// establishes the invariants Hero::storeInBundle() relies on - the four
	// talent tiers storeTalentsInBundle() indexes - plus the starting gear
	// and the shared-owner seam (tests/items/test_wave40_item_save.cpp uses
	// the same recipe for Rankings::saveGameData).
	spdn::Dungeon::hero = spd::makeRef<hero::Hero>();
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	hero::initHero(hero::HeroClass::WARRIOR, *spdn::Dungeon::hero);

	const spd::Class* const cause = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.ClothArmor");
	check(cause != nullptr, "the record cause class is registered");

	// 1. No armor -> tier 0.
	{
		spdn::Dungeon::hero->belongings.armor_ = nullptr;
		prepareSubmitState();
		checkEq(spdn::Dungeon::hero->tier(), 0, "Hero::tier() without armor");
		const spd::Ref<spdn::Rankings::Record> rec = submitRecord(cause);
		check(rec != nullptr, "the no-armor record was submitted");
		if (rec != nullptr) {
			checkEq(rec->armorTier, 0, "no armor submits armorTier 0");
		}
	}

	// 2. Plain armor -> the armor's own tier, read at submit time.
	spdn::Dungeon::hero->belongings.armor_ =
		spd::makeRef<armor::ClothArmor>();
	prepareSubmitState();
	checkEq(spdn::Dungeon::hero->tier(), 1, "Hero::tier() is ClothArmor's 1");
	const spd::Ref<spdn::Rankings::Record> clothRec = submitRecord(cause);
	check(clothRec != nullptr, "the ClothArmor record was submitted");
	if (clothRec != nullptr) {
		checkEq(clothRec->armorTier, 1, "ClothArmor submits armorTier 1");
	}

	spdn::Dungeon::hero->belongings.armor_ =
		spd::makeRef<armor::LeatherArmor>();
	prepareSubmitState();
	const spd::Ref<spdn::Rankings::Record> leatherRec = submitRecord(cause);
	check(leatherRec != nullptr, "the LeatherArmor record was submitted");
	if (leatherRec != nullptr) {
		checkEq(leatherRec->armorTier, 2, "LeatherArmor submits armorTier 2");
	}
	if (clothRec != nullptr) {
		checkEq(clothRec->armorTier, 1,
		        "the earlier record keeps its own tier");
	}

	// 3. ClassArmor -> 6, not the base Armor(5) tier.
	spdn::Dungeon::hero->belongings.armor_ =
		spd::makeRef<armor::WarriorArmor>();
	prepareSubmitState();
	checkEq(spdn::Dungeon::hero->belongings.armor()->tier, 5,
	        "WarriorArmor's base Armor is tier 5");
	checkEq(spdn::Dungeon::hero->tier(), 6, "Hero::tier() is 6 for ClassArmor");
	const spd::Ref<spdn::Rankings::Record> classRec = submitRecord(cause);
	check(classRec != nullptr, "the WarriorArmor record was submitted");
	if (classRec != nullptr) {
		checkEq(classRec->armorTier, 6, "ClassArmor submits armorTier 6");
	}

	// 4. Rankings::Record::desc() chains base package MessageClasses.
	if (clothRec != nullptr) {
		check(clothRec->desc() == spd::String("Killed by: cloth armor"),
		      "item cause resolves via Item rankings_desc");
	}
	spdn::Rankings::Record nullCauseRec;
	nullCauseRec.win = false;
	nullCauseRec.cause = nullptr;
	check(nullCauseRec.desc() == spd::String("Killed by Something"),
	      "null cause falls back to Killed by Something");

	spdn::Rankings::INSTANCE.unload();
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::quickslot.reset();
	spdn::Dungeon::LimitedDrops::reset();
	spdn::actors::Actor::clear();

	if (g_failures == 0) {
		std::printf("test_wave49_rankings_tier: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave49_rankings_tier: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
