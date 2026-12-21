// Unit tests for the Mimic variants (GoldenMimic, CrystalMimic) and
// TormentedSpirit (Mimic.java/GoldenMimic.java/CrystalMimic.java/
// TormentedSpirit.java v4.0.3).
//
// WHAT THIS PINS
//  1. GoldenMimic: the MimicSprite$Golden name, the NEUTRAL chest text, and
//     setLevel()'s Math.round(level*1.33f) scaling.
//  2. GoldenMimic::spawnAt through Mimic::spawnAt: the class name constructs
//     the subclass and the virtual setLevel()/generatePrize() dispatch (the
//     prize is seeded to the ported Gold case).
//  3. CrystalMimic: the MimicSprite$Crystal name, damageRoll()'s temporary
//     ENEMY alignment around super.damageRoll(), stopHiding()'s FLEEING state
//     plus 2-turn (attacking) / 1-turn Haste, generatePrize()'s uncursing
//     without a super prize, and attackProc()'s ENEMY -> FLEEING when there is
//     nowhere to teleport.
//  4. TormentedSpirit: 50% more damage/accuracy scaling than Wraith (exact
//     ranges replayed against the seeded RNG), the level save key re-applying
//     the overridden attackSkill through Wraith::adjustStats, and cleanse()
//     generating/inscribing a prize, dropping it and destroying the spirit.
//  5. The three classes round-trip their inherited bundle keys and are
//     registered in the class registry.
//
// FATAL PATHS (re-exec'd child only -- spd::throwJavaException aborts):
//   * golden-desc-hero -- MimicTooth.stealthyMimics() with a hero;
//   * crystal-steal    -- Belongings::randomUnequipped is unported.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CrystalMimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GoldenMimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/TormentedSpirit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Wraith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace items = game::items;
namespace messages = game::messages;
namespace mobs = actors::mobs;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestLevel;

const char* const kGoldenMimicName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic";
const char* const kCrystalMimicName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic";
const char* const kTormentedSpiritName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.TormentedSpirit";
const char* const kHasteName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste";
const char* const kGoldName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Gold";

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

// Every test starts from a blank world (same reset as test_mimic.cpp).
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::LimitedDrops::reset();
	game::Dungeon::depth = 0;
	watabou::Random::resetGenerators();
}

spd::Ref<TestLevel> openLevel(int w = 9, int h = 9) {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, w, h);
	game::Dungeon::level = level;
	return level;
}

actors::Char* heroProvider() {
	return game::Dungeon::hero.get();
}

// Finds a seed whose first Random.Int(5) is `wanted` (Mimic's prize switch is
// the first draw), so the seeded prize is the ported Gold case.
int64_t seedForFirstInt5(int wanted) {
	for (int64_t seed = 0;; ++seed) {
		watabou::Random::pushGenerator(seed);
		const int32_t got = watabou::Random::Int(5);
		watabou::Random::popGenerator();
		if (got == wanted) return seed;
	}
}

// ---------------------------------------------------------------------------
// 1. GoldenMimic defaults / level scaling / text
// ---------------------------------------------------------------------------

void testGoldenDefaults() {
	resetWorld();
	const auto golden = spd::makeRef<mobs::GoldenMimic>();

	checkEq(golden->HP, 0, "GoldenMimic starts with HP 0 (no setLevel yet)");
	checkEq(golden->EXP, 0, "GoldenMimic keeps Mimic's EXP 0");
	check(golden->alignment == actors::Char::Alignment::NEUTRAL,
	      "GoldenMimic starts NEUTRAL");
	check(golden->state == golden->PASSIVE, "GoldenMimic starts PASSIVE");
	check(golden->spriteClass != nullptr &&
	          std::strcmp(golden->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "MimicSprite$Golden") == 0,
	      "GoldenMimic spriteClass is MimicSprite$Golden");
	check(std::strcmp(golden->javaClassName(), kGoldenMimicName) == 0,
	      "GoldenMimic javaClassName");
}

void testGoldenSetLevel() {
	resetWorld();
	const auto golden = spd::makeRef<mobs::GoldenMimic>();

	// Math.round(3 * 1.33f) = Math.round(3.99f) = 4.
	golden->setLevel(3);
	checkEq(golden->level, 4, "GoldenMimic setLevel scales by 1.33");
	checkEq(golden->HP, 30, "GoldenMimic level 4 HP");
	checkEq(golden->HT, 30, "GoldenMimic level 4 HT");
	checkEq(golden->defenseSkill_, 4, "GoldenMimic level 4 defenseSkill");

	golden->setLevel(0);
	checkEq(golden->level, 0, "GoldenMimic setLevel(0)");
	checkEq(golden->HP, 6, "GoldenMimic level 0 HP");
}

void testGoldenNameAndDescription() {
	resetWorld();
	const auto golden = spd::makeRef<mobs::GoldenMimic>();
	items::Heap heap;

	const spd::String chest =
		messages::Messages::get(heap.messageClass(), "locked_chest");
	const spd::String chestDesc =
		messages::Messages::get(heap.messageClass(), "locked_chest_desc");

	check(golden->name() == chest,
	      "a disguised GoldenMimic is a locked chest");
	const spd::String desc = golden->description();
	check(desc.startsWith(chestDesc),
	      "a disguised GoldenMimic describes a locked chest");
	check(desc.byteLength() > chestDesc.byteLength(),
	      "without a hero it appends the hidden hint");

	golden->alignment = actors::Char::Alignment::ENEMY;
	const spd::String hostileName = golden->name();
	check(hostileName.byteLength() > 0 && hostileName != chest,
	      "a hostile GoldenMimic uses Mimic's name");
}

// ---------------------------------------------------------------------------
// 2. spawnAt constructs the subclass and dispatches its overrides
// ---------------------------------------------------------------------------

void testGoldenSpawnAt() {
	resetWorld();
	const auto level = openLevel();
	(void)level;
	game::Dungeon::depth = 5;

	const int64_t seed = seedForFirstInt5(0);  // prize switch case 0: Gold

	watabou::Random::pushGenerator(seed);
	const spd::Ref<mobs::Mimic> mimic =
		mobs::Mimic::spawnAt(40, kGoldenMimicName, {});
	watabou::Random::popGenerator();

	check(std::strcmp(mimic->javaClassName(), kGoldenMimicName) == 0,
	      "spawnAt builds a GoldenMimic from the class name");
	checkEq(mimic->pos, 40, "the GoldenMimic is placed");
	// Math.round(5 * 1.33f) = 7, so the virtual setLevel() ran.
	checkEq(mimic->level, 7, "GoldenMimic's setLevel scales the spawn level");
	checkEq(mimic->HP, 48, "GoldenMimic spawn HP");
	check(mimic->items_.has_value() && mimic->items_->size() == 1,
	      "the GoldenMimic prize was generated");
	if (mimic->items_.has_value() && mimic->items_->size() == 1) {
		check(mimic->items_->get(0)->isInstanceOf(kGoldName),
		      "the seeded GoldenMimic prize is Gold");
	}
}

// ---------------------------------------------------------------------------
// 3. CrystalMimic
// ---------------------------------------------------------------------------

void testCrystalDefaults() {
	resetWorld();
	const auto crystal = spd::makeRef<mobs::CrystalMimic>();

	check(crystal->alignment == actors::Char::Alignment::NEUTRAL,
	      "CrystalMimic starts NEUTRAL");
	check(crystal->state == crystal->PASSIVE, "CrystalMimic starts PASSIVE");
	check(crystal->spriteClass != nullptr &&
	          std::strcmp(crystal->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "MimicSprite$Crystal") == 0,
	      "CrystalMimic spriteClass is MimicSprite$Crystal");
	check(std::strcmp(crystal->javaClassName(), kCrystalMimicName) == 0,
	      "CrystalMimic javaClassName");
}

void testCrystalDamageRoll() {
	resetWorld();
	const int64_t seed = 0x51ee7;

	const auto mimic = spd::makeRef<mobs::Mimic>();
	mimic->setLevel(3);
	mimic->alignment = actors::Char::Alignment::ENEMY;
	watabou::Random::pushGenerator(seed);
	const int32_t expected = mimic->damageRoll();
	watabou::Random::popGenerator();

	const auto crystal = spd::makeRef<mobs::CrystalMimic>();
	crystal->setLevel(3);
	watabou::Random::pushGenerator(seed);
	const int32_t got = crystal->damageRoll();
	watabou::Random::popGenerator();

	checkEq(got, expected,
	        "a disguised CrystalMimic rolls the hostile Mimic damage");
	check(crystal->alignment == actors::Char::Alignment::NEUTRAL,
	      "damageRoll restores the disguise");
}

void testCrystalStopHiding() {
	resetWorld();
	const auto crystal = spd::makeRef<mobs::CrystalMimic>();
	crystal->stopHiding();

	check(crystal->state == crystal->FLEEING,
	      "CrystalMimic stopHiding enters FLEEING");
	check(crystal->alignment == actors::Char::Alignment::NEUTRAL,
	      "stopHiding leaves the alignment alone");
	const spd::Ref<buffs::Buff> haste = crystal->buff(kHasteName);
	check(haste != nullptr, "stopHiding applies Haste");
	if (haste != nullptr) {
		check(haste->cooldown() > 1.9f && haste->cooldown() <= 2.0f,
		      "attacking (NEUTRAL) grants 2 turns of Haste");
	}

	// Hostile: only 1 turn of Haste.
	resetWorld();
	const auto hostile = spd::makeRef<mobs::CrystalMimic>();
	hostile->alignment = actors::Char::Alignment::ENEMY;
	hostile->stopHiding();
	const spd::Ref<buffs::Buff> haste1 = hostile->buff(kHasteName);
	check(haste1 != nullptr, "a hostile stopHiding applies Haste too");
	if (haste1 != nullptr) {
		check(haste1->cooldown() > 0.9f && haste1->cooldown() <= 1.0f,
		      "a hostile reveal grants 1 turn of Haste");
	}
}

// generatePrize() is protected (Java's override is protected too), so the
// test drives it through a probe that re-exposes it publicly.
struct ProbeCrystalMimic : mobs::CrystalMimic {
	using mobs::CrystalMimic::generatePrize;
};

void testCrystalGeneratePrize() {
	resetWorld();
	const auto crystal = spd::makeRef<ProbeCrystalMimic>();
	crystal->items_.emplace();
	const auto first = spd::makeRef<items::Gold>();
	const auto second = spd::makeRef<items::Gold>();
	first->cursed = true;
	first->cursedKnown = false;
	second->cursed = true;
	crystal->items_->add(first);
	crystal->items_->add(second);

	crystal->generatePrize(true);

	check(crystal->items_.has_value() && crystal->items_->size() == 2,
	      "CrystalMimic generatePrize adds no extra prize");
	check(!first->cursed && first->cursedKnown,
	      "the first stored item is uncursed and identified");
	check(!second->cursed && second->cursedKnown,
	      "the second stored item is uncursed and identified");
}

void testCrystalAttackProc() {
	resetWorld();
	const auto level = openLevel();
	// Wall off all eight neighbours of 40: the candidate list stays empty,
	// so the (unported) teleport is skipped and the flee state is set.
	testmobs::paint(*level, 3, 3, 5, 5,
	                game::levels::Terrain::WALL);
	level->map[static_cast<std::size_t>(40)] =
		game::levels::Terrain::EMPTY;
	level->buildFlagMaps();

	const auto crystal = spd::makeRef<mobs::CrystalMimic>();
	crystal->pos = 40;
	crystal->alignment = actors::Char::Alignment::ENEMY;
	crystal->state = crystal->HUNTING;

	TestEnemy enemy;
	enemy.pos = 60;
	checkEq(crystal->attackProc(&enemy, 7), 7,
	        "attackProc returns Char's damage");
	check(crystal->state == crystal->FLEEING,
	      "a hostile attackProc with nowhere to teleport flees");
}

void testCrystalBundle() {
	resetWorld();
	const auto crystal = spd::makeRef<mobs::CrystalMimic>();
	crystal->setLevel(2);
	crystal->items_.emplace();
	crystal->items_->add(spd::makeRef<items::Gold>());
	crystal->stealthy_ = true;
	crystal->state = crystal->WANDERING;

	spd::Bundle bundle;
	crystal->storeInBundle(bundle);

	const auto restored = spd::makeRef<mobs::CrystalMimic>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->level, 2, "CrystalMimic level round-trips");
	checkEq(restored->HP, 18, "CrystalMimic HP round-trips");
	check(restored->stealthy(), "CrystalMimic stealthy round-trips");
	check(restored->items_.has_value() && restored->items_->size() == 1,
	      "CrystalMimic items round-trip");
	check(restored->state == restored->WANDERING,
	      "CrystalMimic AI state round-trips");
}

// ---------------------------------------------------------------------------
// 4. TormentedSpirit
// ---------------------------------------------------------------------------

void testTormentedStats() {
	resetWorld();
	const int64_t seed = 0x7a11;

	const auto wraith = spd::makeRef<mobs::Wraith>();
	wraith->adjustStats(4);
	const auto spirit = spd::makeRef<mobs::TormentedSpirit>();
	spirit->adjustStats(4);

	checkEq(wraith->attackSkill(nullptr), 14, "Wraith attackSkill at 4");
	checkEq(spirit->attackSkill(nullptr), 16,
	        "TormentedSpirit attackSkill is 10 + round(1.5*level)");
	checkEq(wraith->defenseSkill_, 70, "Wraith defenseSkill at 4");
	checkEq(spirit->defenseSkill_, 80,
	        "TormentedSpirit adjustStats uses its attackSkill");

	watabou::Random::pushGenerator(seed);
	const int32_t expectedWraith = watabou::Random::NormalIntRange(3, 6);
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(seed);
	const int32_t gotWraith = wraith->damageRoll();
	watabou::Random::popGenerator();
	checkEq(gotWraith, expectedWraith,
	        "Wraith damageRoll is NormalIntRange(1+level/2, 2+level)");

	watabou::Random::pushGenerator(seed);
	const int32_t expectedSpirit = watabou::Random::NormalIntRange(4, 8);
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(seed);
	const int32_t gotSpirit = spirit->damageRoll();
	watabou::Random::popGenerator();
	checkEq(gotSpirit, expectedSpirit,
	        "TormentedSpirit damageRoll has 1.5x scaling");

	check(std::strcmp(spirit->javaClassName(), kTormentedSpiritName) == 0,
	      "TormentedSpirit javaClassName");
	check(spirit->spriteClass != nullptr &&
	          std::strcmp(spirit->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "TormentedSpiritSprite") == 0,
	      "TormentedSpirit spriteClass");
}

void testTormentedBundle() {
	resetWorld();
	const auto spirit = spd::makeRef<mobs::TormentedSpirit>();
	spirit->adjustStats(4);
	checkEq(spirit->defenseSkill_, 80, "TormentedSpirit defenseSkill at 4");

	spd::Bundle bundle;
	spirit->storeInBundle(bundle);

	const auto restored = spd::makeRef<mobs::TormentedSpirit>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->level, 4, "TormentedSpirit level round-trips");
	checkEq(restored->defenseSkill_, 80,
	        "restore re-applies the overridden attackSkill");
	checkEq(restored->HP, 1, "TormentedSpirit keeps Wraith's 1 HP");
}

// ---------------------------------------------------------------------------
// 5. GoldenMimic bundle + registry
// ---------------------------------------------------------------------------

void testGoldenBundle() {
	resetWorld();
	const auto golden = spd::makeRef<mobs::GoldenMimic>();
	golden->setLevel(3);  // stored as 4
	golden->items_.emplace();
	golden->items_->add(spd::makeRef<items::Gold>());
	golden->stealthy_ = true;
	golden->state = golden->WANDERING;

	spd::Bundle bundle;
	golden->storeInBundle(bundle);

	const auto restored = spd::makeRef<mobs::GoldenMimic>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->level, 4, "GoldenMimic level round-trips");
	checkEq(restored->HP, 30, "GoldenMimic HP round-trips");
	check(restored->stealthy(), "GoldenMimic stealthy round-trips");
	check(restored->items_.has_value() && restored->items_->size() == 1,
	      "GoldenMimic items round-trip");
}

void testRegistryRoundTrip() {
	resetWorld();
	// Force every TU into this link through a direct construction first.
	const auto golden = spd::makeRef<mobs::GoldenMimic>();
	const auto crystal = spd::makeRef<mobs::CrystalMimic>();
	const auto spirit = spd::makeRef<mobs::TormentedSpirit>();
	(void)golden;
	(void)crystal;
	(void)spirit;

	const char* const names[] = {kGoldenMimicName, kCrystalMimicName,
	                             kTormentedSpiritName};
	for (const char* const name : names) {
		spd::Bundlable* const raw = spd::newInstance(name);
		check(raw != nullptr, "the class is registered");
		if (raw == nullptr) continue;
		check(std::strcmp(raw->javaClassName(), name) == 0,
		      "the registry rebuilt the right class");
	}
}

// ---------------------------------------------------------------------------
// Fatal paths -- re-exec'd child only
// ---------------------------------------------------------------------------

void caseGoldenDescHero() {
	resetWorld();
	game::Dungeon::hero = spd::makeRef<hero::Hero>();
	game::Dungeon::setHeroCharProvider(&heroProvider);
	const auto golden = spd::makeRef<mobs::GoldenMimic>();
	golden->description();  // MimicTooth.stealthyMimics() is unported
}

void caseCrystalSteal() {
	resetWorld();
	const auto level = openLevel();
	(void)level;
	game::Dungeon::hero = spd::makeRef<hero::Hero>();
	game::Dungeon::setHeroCharProvider(&heroProvider);
	const auto crystal = spd::makeRef<mobs::CrystalMimic>();
	crystal->pos = 40;
	crystal->attackProc(game::Dungeon::hero.get(), 0);
}

// cleanse() (TormentedSpirit.java:56-84) is a positive case now that Armor's
// random()/inscribe() are ported: the spirit generates a prize (weapon or
// armor), enchants/inscribes it, drops it on the level and destroys itself.
void testCleanse() {
	resetWorld();
	const auto level = openLevel();
	const auto spirit = spd::makeRef<mobs::TormentedSpirit>();
	spirit->pos = 40;
	spirit->cleanse();

	checkEq(spirit->HP, 0, "cleanse destroys the spirit");
	check(!level->mobs.contains(spirit),
	      "the destroyed spirit leaves level.mobs");
	const spd::Ref<items::Heap> heap = level->heaps.get(40);
	check(heap != nullptr, "cleanse drops the prize on the level");
	check(heap != nullptr && !heap->items.isEmpty(),
	      "the dropped heap holds the prize");
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"golden-desc-hero", caseGoldenDescHero},
	{"crystal-steal", caseCrystalSteal},
};

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

int runChild(const char* name) {
	for (const Case& c : kCases) {
		if (std::string(c.name) == name) {
			std::fprintf(stderr, "fatal-case %s: entering\n", name);
			c.fn();
			std::fprintf(stderr, "fatal-case %s: SURVIVED, expected abort\n",
			             name);
			return kSurvived;
		}
	}
	std::fprintf(stderr, "fatal-case: no such case '%s'\n", name);
	return kBadCase;
}

std::string selfExePath() {
#if defined(_WIN32)
	char buf[MAX_PATH];
	DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
	if (n == 0 || n >= MAX_PATH) return std::string();
	return std::string(buf, n);
#else
	char buf[4096];
	ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
	if (n <= 0) return std::string();
	buf[n] = '\0';
	return std::string(buf, static_cast<size_t>(n));
#endif
}

int runParent(const std::string& exe) {
	int failures = 0;
	for (const Case& c : kCases) {
		const std::string cmd = "\"" + exe + "\" " + c.name;
		const int rc = std::system(cmd.c_str());
		// Never rc > 0: Windows aborts can return negative NTSTATUS values.
		const bool died =
			rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-20s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testGoldenDefaults();
	testGoldenSetLevel();
	testGoldenNameAndDescription();
	testGoldenSpawnAt();
	testCrystalDefaults();
	testCrystalDamageRoll();
	testCrystalStopHiding();
	testCrystalGeneratePrize();
	testCrystalAttackProc();
	testCrystalBundle();
	testTormentedStats();
	testTormentedBundle();
	testCleanse();
	testGoldenBundle();
	testRegistryRoundTrip();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		++g_failures;
	} else {
		g_failures += runParent(exe);
	}

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
