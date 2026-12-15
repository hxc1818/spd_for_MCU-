// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental
// and its nested FireElemental / NewbornFireElemental /
// AllyNewBornElemental / FrostElemental / ShockElemental / ChaosElemental.
//
// WHAT THIS PINS (Elemental.java v4.0.3, 619 lines)
//  1. The base initializer (:70-78): HP == HT == 60, defenseSkill 20, EXP 10,
//     maxLvl 20, flying, ENEMY alignment, and the rangedCooldown field
//     initializer NormalIntRange(3,5) (:115), replayed exactly.
//  2. Every subclass initializer: sprite names, loot classes/chances,
//     FIERY/ICY/ELECTRIC properties, Newborn's defenseSkill 12 + MINIBOSS,
//     Ally's Integer.MAX_VALUE cooldown and removed MINIBOSS.
//  3. damageRoll/attackSkill: 20-25 / 25 normally; 5*regionScale and
//     15*regionScale for a summoned ally, at depth 0 and depth 11 (:82-108).
//  4. drRoll(): Char::drRoll() FIRST, then NormalIntRange(0,5) (:110-113).
//  5. act(): the ranged cooldown ticks down only while HUNTING (:117-124).
//  6. canAttack(): melee reach or a MAGIC_BOLT line; Newborn's disjunct uses
//     STOP_SOLID|STOP_TARGET so a blocking char does not stop it (:132-139,
//     :295-302).
//  7. doAttack(): adjacent targets melee; a positive cooldown melees even at
//     range; a negative cooldown zaps and resets to NormalIntRange(3,5)
//     (:141-159, :169-183).
//  8. add(): each harmful buff class is rejected with
//     NormalIntRange(HT/2, HT*3/5) damage, a neutral buff attaches
//     (:190-198).
//  9. meleeProc/rangedProc: Fire ignites on Int(2)==0 (dry) and always on a
//     ranged hit; Frost freezes on Int(3)==0 or water; Shock spreads a
//     40%-damage arc and blinds on ranged (:241-255, :493-505, :519-555).
// 10. Newborn: the charged attack path (:304-353) spends the delay, then
//     act() seeds Fire and burns the target, with the quest score and the
//     targeting_pos/cooldown/summoned_ally bundle round-trip (:355-385).
// 11. random(): the RatSkull factor is 1f; Float thresholds 0.02/0.4/0.8 map
//     to Chaos/Fire/Frost/Shock (:604-618).
// 12. All six JVM binary names are registered and a bundle restores through
//     the FireElemental entry.
//
// FATAL PATHS, NOT RUN IN-PROCESS
//   * Elemental::doAttack(null) refuses with a NullPointerException.
//   * ChaosElemental's CursedWand proc refuses (CursedWand is unported).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Elemental.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
namespace blobs = actors::blobs;
namespace mobs = actors::mobs;
namespace hero = actors::hero;
namespace levels = game::levels;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestLevel;

const char* const kFireElementalName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"FireElemental";
const char* const kNewbornFireElementalName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"NewbornFireElemental";
const char* const kAllyNewBornElementalName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"AllyNewBornElemental";
const char* const kFrostElementalName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"FrostElemental";
const char* const kShockElementalName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"ShockElemental";
const char* const kChaosElementalName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"ChaosElemental";

const char* const kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kChillName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kFrostName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kFireBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";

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

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (got == nullptr || std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got %s, want %s)\n", what,
		             got == nullptr ? "<null>" : got, want);
		++g_failures;
	}
}

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, no limited drops, depth 0, the default RNG stack.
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

// The open 8x8 level, installed as Dungeon.level (same helper shape as
// tests/mobs/test_shaman.cpp).
spd::Ref<TestLevel> openLevel() {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;
	return level;
}

// Dungeon::heroChar() needs a provider whenever Dungeon::hero is set.
actors::Char* dungeonHeroAsChar() {
	return game::Dungeon::hero.get();
}

// First seed whose first Random draw is Int(bound) == want. The procs draw
// their coin flip first, so this is the exact seed search a Java replay would
// do by hand.
int64_t seedWithInt(int32_t bound, int32_t want) {
	for (int64_t seed = 1; seed < 100000; ++seed) {
		watabou::Random::pushGenerator(seed);
		const int32_t got = watabou::Random::Int(bound);
		watabou::Random::popGenerator();
		if (got == want) {
			return seed;
		}
	}
	return -1;
}

// ---------------------------------------------------------------------------
// Test subclasses: expose Java's protected surface the way a Java test
// subclass would.
// ---------------------------------------------------------------------------

class ExposedFireElemental : public mobs::Elemental::FireElemental {
public:
	using mobs::Elemental::FireElemental::meleeProc;
	using mobs::Elemental::FireElemental::rangedProc;

	int32_t cooldownValue() const { return rangedCooldown; }
	void setCooldown(int32_t value) { rangedCooldown = value; }
	bool summoned() const { return summonedALly; }
};

class ExposedFrostElemental : public mobs::Elemental::FrostElemental {
public:
	using mobs::Elemental::FrostElemental::meleeProc;
	using mobs::Elemental::FrostElemental::rangedProc;
};

class ExposedShockElemental : public mobs::Elemental::ShockElemental {
public:
	using mobs::Elemental::ShockElemental::meleeProc;
	using mobs::Elemental::ShockElemental::rangedProc;
};

class ExposedNewbornFireElemental
	: public mobs::Elemental::NewbornFireElemental {
public:
	using mobs::Elemental::NewbornFireElemental::meleeProc;
	using mobs::Elemental::NewbornFireElemental::zap;

	int32_t cooldownValue() const { return rangedCooldown; }
	void setCooldown(int32_t value) { rangedCooldown = value; }
	bool summoned() const { return summonedALly; }
};

class ExposedAllyNewBornElemental
	: public mobs::Elemental::AllyNewBornElemental {
public:
	int32_t cooldownValue() const { return rangedCooldown; }
};

class ExposedChaosElemental : public mobs::Elemental::ChaosElemental {
public:
	using mobs::Elemental::ChaosElemental::meleeProc;
	using mobs::Elemental::ChaosElemental::rangedProc;
};

bool hasProp(const actors::Char& ch, actors::Char::Property p) {
	return ch.properties().contains(p);
}

// ---------------------------------------------------------------------------
// 1-2. Constructor defaults
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const int64_t seed = 0xe1e3e11;
	watabou::Random::pushGenerator(seed);
	const auto fire = spd::makeRef<ExposedFireElemental>();
	const int32_t initialCooldown = fire->cooldownValue();
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t expectedCooldown = watabou::Random::NormalIntRange(3, 5);
	watabou::Random::popGenerator();
	checkEq(initialCooldown, expectedCooldown,
	        "Elemental rangedCooldown starts as NormalIntRange(3,5)");

	checkEq(fire->HP, 60, "Elemental HP");
	checkEq(fire->HT, 60, "Elemental HT");
	checkEq(fire->defenseSkill_, 20, "Elemental defenseSkill field");
	checkEq(fire->EXP, 10, "Elemental EXP");
	checkEq(fire->maxLvl, 20, "Elemental maxLvl");
	check(fire->flying, "Elemental is flying");
	check(fire->alignment == actors::Char::Alignment::ENEMY,
	      "Elemental alignment ENEMY (Mob's constructor)");
	check(!fire->summoned(), "summonedALly starts false");

	checkStr(fire->spriteClass,
	         "com.shatteredpixel.shatteredpixeldungeon.sprites."
	         "ElementalSprite$Fire",
	         "FireElemental spriteClass");
	checkStr(fire->loot,
	         "com.shatteredpixel.shatteredpixeldungeon.items.potions."
	         "PotionOfLiquidFlame",
	         "FireElemental loot");
	check(fire->lootChance_ == 0.125f, "FireElemental lootChance 1/8");
	check(hasProp(*fire, actors::Char::Property::FIERY),
	      "FireElemental has FIERY");

	resetWorld();
	const auto frost = spd::makeRef<mobs::Elemental::FrostElemental>();
	checkStr(frost->spriteClass,
	         "com.shatteredpixel.shatteredpixeldungeon.sprites."
	         "ElementalSprite$Frost",
	         "FrostElemental spriteClass");
	checkStr(frost->loot,
	         "com.shatteredpixel.shatteredpixeldungeon.items.potions."
	         "PotionOfFrost",
	         "FrostElemental loot");
	check(frost->lootChance_ == 0.125f, "FrostElemental lootChance 1/8");
	check(hasProp(*frost, actors::Char::Property::ICY),
	      "FrostElemental has ICY");

	resetWorld();
	const auto shock = spd::makeRef<mobs::Elemental::ShockElemental>();
	checkStr(shock->spriteClass,
	         "com.shatteredpixel.shatteredpixeldungeon.sprites."
	         "ElementalSprite$Shock",
	         "ShockElemental spriteClass");
	checkStr(shock->loot,
	         "com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	         "ScrollOfRecharging",
	         "ShockElemental loot (unported class name kept)");
	check(shock->lootChance_ == 0.25f, "ShockElemental lootChance 1/4");
	check(hasProp(*shock, actors::Char::Property::ELECTRIC),
	      "ShockElemental has ELECTRIC");

	resetWorld();
	const auto chaos = spd::makeRef<mobs::Elemental::ChaosElemental>();
	checkStr(chaos->spriteClass,
	         "com.shatteredpixel.shatteredpixeldungeon.sprites."
	         "ElementalSprite$Chaos",
	         "ChaosElemental spriteClass");
	checkStr(chaos->loot,
	         "com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	         "ScrollOfTransmutation",
	         "ChaosElemental loot (unported class name kept)");
	check(chaos->lootChance_ == 1.0f, "ChaosElemental lootChance 1");

	resetWorld();
	const auto newborn = spd::makeRef<ExposedNewbornFireElemental>();
	checkEq(newborn->defenseSkill_, 12, "NewbornFireElemental defenseSkill");
	check(hasProp(*newborn, actors::Char::Property::MINIBOSS),
	      "NewbornFireElemental has MINIBOSS");
	checkStr(newborn->spriteClass,
	         "com.shatteredpixel.shatteredpixeldungeon.sprites."
	         "ElementalSprite$NewbornFire",
	         "NewbornFireElemental spriteClass");
	checkEq(newborn->attackSkill(nullptr), 15,
	        "NewbornFireElemental attackSkill is 15");
	{
		const int64_t rollSeed = 0x9e8b011;
		watabou::Random::pushGenerator(rollSeed);
		const std::vector<int32_t> got = {newborn->damageRoll(),
		                                 newborn->damageRoll()};
		watabou::Random::popGenerator();
		watabou::Random::pushGenerator(rollSeed);
		const std::vector<int32_t> want = {
			watabou::Random::NormalIntRange(10, 12),
			watabou::Random::NormalIntRange(10, 12)};
		watabou::Random::popGenerator();
		check(got == want,
		      "NewbornFireElemental damageRoll is NormalIntRange(10,12)");
	}

	resetWorld();
	const auto ally = spd::makeRef<ExposedAllyNewBornElemental>();
	checkEq(ally->cooldownValue(), INT_MAX,
	        "AllyNewBornElemental rangedCooldown is Integer.MAX_VALUE");
	check(!hasProp(*ally, actors::Char::Property::MINIBOSS),
	      "AllyNewBornElemental removed MINIBOSS");
}

// ---------------------------------------------------------------------------
// 3-4. damageRoll / attackSkill / drRoll
// ---------------------------------------------------------------------------

void testDamageRollAndSkills() {
	resetWorld();
	const auto fire = spd::makeRef<ExposedFireElemental>();

	const int64_t seed = 0xe1da4a1;
	constexpr int kDraws = 200;
	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) first.push_back(fire->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(20, 25));
	}
	watabou::Random::popGenerator();
	check(first == expected, "damageRoll is exactly NormalIntRange(20,25)");

	checkEq(fire->attackSkill(nullptr), 25, "attackSkill(null) is 25");

	// drRoll: Char::drRoll() first, then NormalIntRange(0,5).
	const int64_t drSeed = 0xe1d401;
	watabou::Random::pushGenerator(drSeed);
	const int32_t base = fire->Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 5);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 6);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(drSeed);
	const int32_t got = fire->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 6);
	watabou::Random::popGenerator();
	checkEq(got, base + extra,
	        "drRoll = Char::drRoll() then NormalIntRange(0,5)");
	checkEq(nextGot, nextExpected,
	        "drRoll consumes exactly the base and extra draws");

	// Summoned ally scaling.
	game::Dungeon::depth = 0;
	fire->setSummonedALly();
	checkEq(fire->HT, 30, "summoned ally HT at depth 0 is 15*2");
	checkEq(fire->defenseSkill_, 10, "summoned ally defenseSkill at depth 0");
	checkEq(fire->attackSkill(nullptr), 15,
	        "summoned ally attackSkill at depth 0");
	{
		watabou::Random::pushGenerator(seed);
		const std::vector<int32_t> gotAlly = {fire->damageRoll(),
		                                     fire->damageRoll()};
		watabou::Random::popGenerator();
		watabou::Random::pushGenerator(seed);
		const std::vector<int32_t> wantAlly = {
			watabou::Random::NormalIntRange(10, 15),
			watabou::Random::NormalIntRange(10, 15)};
		watabou::Random::popGenerator();
		check(gotAlly == wantAlly,
		      "summoned ally damageRoll is NormalIntRange(10,15) at depth 0");
	}

	game::Dungeon::depth = 11;
	fire->setSummonedALly();
	checkEq(fire->HT, 45, "summoned ally HT at depth 11 is 15*3");
	checkEq(fire->defenseSkill_, 15,
	        "summoned ally defenseSkill at depth 11");
	checkEq(fire->attackSkill(nullptr), 20,
	        "summoned ally attackSkill at depth 11");
	{
		watabou::Random::pushGenerator(seed);
		const std::vector<int32_t> gotAlly = {fire->damageRoll(),
		                                     fire->damageRoll()};
		watabou::Random::popGenerator();
		watabou::Random::pushGenerator(seed);
		const std::vector<int32_t> wantAlly = {
			watabou::Random::NormalIntRange(15, 20),
			watabou::Random::NormalIntRange(15, 20)};
		watabou::Random::popGenerator();
		check(gotAlly == wantAlly,
		      "summoned ally damageRoll is NormalIntRange(15,20) at depth 11");
	}
	game::Dungeon::depth = 0;
}

// ---------------------------------------------------------------------------
// 5. act(): the HUNTING-only cooldown tick
// ---------------------------------------------------------------------------

void testActCooldownTick() {
	openLevel();
	const auto fire = spd::makeRef<ExposedFireElemental>();
	fire->paralysed = 1;

	fire->setCooldown(2);
	fire->state = fire->HUNTING;
	check(fire->act(), "HUNTING act returns true (paralysed short path)");
	checkEq(fire->cooldownValue(), 1, "HUNTING act decrements rangedCooldown");

	fire->setCooldown(2);
	fire->state = fire->SLEEPING;
	check(fire->act(), "SLEEPING act returns true (paralysed short path)");
	checkEq(fire->cooldownValue(), 2,
	        "a non-HUNTING act leaves rangedCooldown alone");
}

// ---------------------------------------------------------------------------
// 6. canAttack: melee reach or a bolt line (base vs Newborn flags)
// ---------------------------------------------------------------------------

void testCanAttack() {
	openLevel();
	const auto fire = spd::makeRef<ExposedFireElemental>();
	fire->pos = 9;  // (1,1): interior

	const auto adjacent = spd::makeRef<TestEnemy>();
	adjacent->pos = 10;
	check(fire->canAttack(adjacent.get()),
	      "adjacent enemy is attackable via Mob::canAttack");

	const auto farEnemy = spd::makeRef<TestEnemy>();
	farEnemy->pos = 14;  // (6,1): clear MAGIC_BOLT line
	actors::Actor::add(farEnemy);
	check(fire->canAttack(farEnemy.get()),
	      "non-adjacent enemy on a clear MAGIC_BOLT line is attackable");

	const auto blocker = spd::makeRef<TestEnemy>();
	blocker->pos = 11;  // (3,1), between
	actors::Actor::add(blocker);
	check(!fire->canAttack(farEnemy.get()),
	      "a char between fire elemental and enemy blocks MAGIC_BOLT");

	// Newborn uses STOP_SOLID | STOP_TARGET: chars do not stop it.
	const auto newborn = spd::makeRef<ExposedNewbornFireElemental>();
	newborn->pos = 9;
	newborn->setCooldown(-1);
	check(newborn->canAttack(farEnemy.get()),
	      "Newborn's bolt ignores the blocking char (no STOP_CHARS)");

	newborn->setCooldown(0);
	check(!newborn->canAttack(farEnemy.get()),
	      "Newborn's extra-reach disjunct needs a negative cooldown");
}

// ---------------------------------------------------------------------------
// 7. doAttack: melee vs zap, and the cooldown reset
// ---------------------------------------------------------------------------

void testDoAttackMelee() {
	openLevel();
	const auto fire = spd::makeRef<ExposedFireElemental>();
	fire->pos = 9;  // (1,1)
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 10;  // adjacent
	enemy->HP = 100;
	enemy->HT = 100;

	watabou::Random::pushGenerator(0xe1a7e11);
	const bool returned = fire->doAttack(enemy.get());
	watabou::Random::popGenerator();

	check(returned, "adjacent doAttack returns Mob::doAttack's true");
	check(enemy->isAlive(), "adjacent enemy survives the melee hit");
	check(enemy->HP >= 75 && enemy->HP <= 80,
	      "adjacent enemy lost NormalIntRange(20,25) melee HP");
	check(fire->cooldown() == 1.0f,
	      "doAttack spends attackDelay() (1f with no Adrenaline)");
}

void testDoAttackZap() {
	openLevel();
	const auto fire = spd::makeRef<ExposedFireElemental>();
	fire->pos = 9;
	fire->setCooldown(-1);
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 14;  // five cells away, clear line
	enemy->HP = 100;
	enemy->HT = 100;
	actors::Actor::add(enemy);
	fire->aggro(enemy.get());

	const int64_t seed = 0xe1a7e22;
	watabou::Random::pushGenerator(seed);
	(void)watabou::Random::Float();  // hit: accuracy roll
	(void)watabou::Random::Float();  // hit: evasion roll
	const int32_t expectedCooldown = watabou::Random::NormalIntRange(3, 5);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const bool returned = fire->doAttack(enemy.get());
	watabou::Random::popGenerator();

	check(returned, "bolt doAttack returns true (headless zap branch)");
	checkEq(enemy->HP, 100, "Elemental::zap deals no direct HP damage");
	checkEq(fire->cooldownValue(), expectedCooldown,
	        "zap resets rangedCooldown to NormalIntRange(3,5)");

	// A positive cooldown falls back to the melee attack even at range.
	resetWorld();
	openLevel();
	const auto fire2 = spd::makeRef<ExposedFireElemental>();
	fire2->pos = 9;
	fire2->setCooldown(2);
	const auto enemy2 = spd::makeRef<TestEnemy>();
	enemy2->pos = 14;
	enemy2->HP = 100;
	enemy2->HT = 100;
	actors::Actor::add(enemy2);
	fire2->aggro(enemy2.get());

	watabou::Random::pushGenerator(0xe1a7e33);
	const bool meleed = fire2->doAttack(enemy2.get());
	watabou::Random::popGenerator();
	check(meleed, "positive-cooldown doAttack returns the melee result");
	check(enemy2->HP >= 75 && enemy2->HP <= 80,
	      "positive cooldown melees instead of zapping");
}

// ---------------------------------------------------------------------------
// 8. add(): harmful buffs damage instead of attaching
// ---------------------------------------------------------------------------

void testAddHarmful() {
	resetWorld();
	{
		const auto fire = spd::makeRef<ExposedFireElemental>();
		const int32_t hp0 = fire->HP;
		const int64_t seed = 0xe1add01;
		watabou::Random::pushGenerator(seed);
		const int32_t expected =
			watabou::Random::NormalIntRange(fire->HT / 2, fire->HT * 3 / 5);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		const spd::Ref<buffs::Buff> chill =
			buffs::Buff::affect<buffs::Chill>(fire, kChillName);
		watabou::Random::popGenerator();

		check(chill != nullptr, "Chill instance was constructed");
		check(fire->buff(kChillName) == nullptr,
		      "FireElemental rejects Chill (harmfulBuffs)");
		checkEq(fire->HP, hp0 - expected,
		        "rejecting Chill deals NormalIntRange(HT/2, HT*3/5)");
	}
	resetWorld();
	{
		const auto fire = spd::makeRef<ExposedFireElemental>();
		const int32_t hp0 = fire->HP;
		const int64_t seed = 0xe1add02;
		watabou::Random::pushGenerator(seed);
		const int32_t expected =
			watabou::Random::NormalIntRange(fire->HT / 2, fire->HT * 3 / 5);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		const spd::Ref<buffs::Buff> frost =
			buffs::Buff::affect<buffs::Frost>(fire, kFrostName);
		watabou::Random::popGenerator();

		check(frost != nullptr, "Frost instance was constructed");
		check(fire->buff(kFrostName) == nullptr,
		      "FireElemental rejects Frost (harmfulBuffs)");
		checkEq(fire->HP, hp0 - expected,
		        "rejecting Frost deals NormalIntRange(HT/2, HT*3/5)");
	}
	resetWorld();
	{
		const auto frost = spd::makeRef<ExposedFrostElemental>();
		const int32_t hp0 = frost->HP;
		const int64_t seed = 0xe1add03;
		watabou::Random::pushGenerator(seed);
		const int32_t expected =
			watabou::Random::NormalIntRange(frost->HT / 2, frost->HT * 3 / 5);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		const spd::Ref<buffs::Buff> burning =
			buffs::Buff::affect<buffs::Burning>(frost, kBurningName);
		watabou::Random::popGenerator();

		check(burning != nullptr, "Burning instance was constructed");
		check(frost->buff(kBurningName) == nullptr,
		      "FrostElemental rejects Burning (harmfulBuffs)");
		checkEq(frost->HP, hp0 - expected,
		        "rejecting Burning deals NormalIntRange(HT/2, HT*3/5)");
	}
	resetWorld();
	{
		const auto fire = spd::makeRef<ExposedFireElemental>();
		const auto neutral =
			spd::makeRef<testmobs::bufftest::NamedBuff>(
				"com.testmobs.NeutralBuff");
		check(neutral->attachTo(*fire), "a non-harmful buff attaches");
		check(fire->buff("com.testmobs.NeutralBuff") != nullptr,
		      "the neutral buff is present on the elemental");
		neutral->detach();
		check(fire->buff("com.testmobs.NeutralBuff") == nullptr,
		      "the neutral buff detaches");
	}
}

// ---------------------------------------------------------------------------
// 9. FireElemental procs
// ---------------------------------------------------------------------------

void testFireProcs() {
	{
		openLevel();
		const auto fire = spd::makeRef<ExposedFireElemental>();
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->HP = 100;
		enemy->HT = 100;

		const int64_t seed = seedWithInt(2, 0);
		check(seed != -1, "found an Int(2)==0 seed");
		if (seed != -1) {
			watabou::Random::pushGenerator(seed);
			fire->meleeProc(enemy.get(), 5);
			watabou::Random::popGenerator();
			check(enemy->buff(kBurningName) != nullptr,
			      "FireElemental melee ignites on Int(2)==0 (dry)");
		}
	}
	{
		openLevel();
		const auto fire = spd::makeRef<ExposedFireElemental>();
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = 10;
		enemy->HP = 100;
		enemy->HT = 100;
		(*game::Dungeon::level)
			.water[static_cast<std::size_t>(enemy->pos)] = 1;

		const int64_t seed = seedWithInt(2, 0);
		check(seed != -1, "found an Int(2)==0 seed (water)");
		if (seed != -1) {
			watabou::Random::pushGenerator(seed);
			fire->meleeProc(enemy.get(), 5);
			watabou::Random::popGenerator();
			check(enemy->buff(kBurningName) == nullptr,
			      "water stops the melee ignition even on Int(2)==0");
		}
	}
	{
		openLevel();
		const auto fire = spd::makeRef<ExposedFireElemental>();
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->HP = 100;
		enemy->HT = 100;

		fire->rangedProc(enemy.get());
		check(enemy->buff(kBurningName) != nullptr,
		      "FireElemental ranged always ignites (dry)");
	}
}

// ---------------------------------------------------------------------------
// 9. FrostElemental procs
// ---------------------------------------------------------------------------

void testFrostProcs() {
	{
		openLevel();
		const auto frost = spd::makeRef<ExposedFrostElemental>();
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = 10;
		enemy->HP = 100;
		enemy->HT = 100;
		actors::Actor::add(enemy);

		const int64_t seed = seedWithInt(3, 0);
		check(seed != -1, "found an Int(3)==0 seed");
		if (seed != -1) {
			watabou::Random::pushGenerator(seed);
			frost->meleeProc(enemy.get(), 5);
			watabou::Random::popGenerator();
			const spd::Ref<buffs::Buff> chill = enemy->buff(kChillName);
			check(chill != nullptr,
			      "FrostElemental melee freezes on Int(3)==0");
			if (chill != nullptr) {
				check(chill->cooldown() == 3.0f,
				      "dry melee Chill lasts 3 turns");
			}
		}
	}
	{
		openLevel();
		const auto frost = spd::makeRef<ExposedFrostElemental>();
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = 10;
		enemy->HP = 100;
		enemy->HT = 100;
		actors::Actor::add(enemy);
		(*game::Dungeon::level)
			.water[static_cast<std::size_t>(enemy->pos)] = 1;

		const int64_t seed = seedWithInt(3, 1);
		check(seed != -1, "found an Int(3)!=0 seed");
		if (seed != -1) {
			watabou::Random::pushGenerator(seed);
			frost->meleeProc(enemy.get(), 5);
			watabou::Random::popGenerator();
			const spd::Ref<buffs::Buff> chill = enemy->buff(kChillName);
			check(chill != nullptr,
			      "water freezes even when Int(3)!=0");
			if (chill != nullptr) {
				check(chill->cooldown() == 5.0f,
				      "water melee Chill lasts 5 turns");
			}
		}
	}
	{
		openLevel();
		const auto frost = spd::makeRef<ExposedFrostElemental>();
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = 10;
		enemy->HP = 100;
		enemy->HT = 100;
		actors::Actor::add(enemy);

		frost->rangedProc(enemy.get());
		check(enemy->buff(kChillName) != nullptr,
		      "FrostElemental ranged always freezes");
	}
}

// ---------------------------------------------------------------------------
// 9. ShockElemental procs
// ---------------------------------------------------------------------------

void testShockProcs() {
	{
		openLevel();
		const auto shock = spd::makeRef<ExposedShockElemental>();
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = 10;
		enemy->HP = 100;
		enemy->HT = 100;
		actors::Actor::add(enemy);
		const auto other = spd::makeRef<TestEnemy>();
		other->pos = 11;
		other->HP = 100;
		other->HT = 100;
		actors::Actor::add(other);

		shock->meleeProc(enemy.get(), 10);
		checkEq(other->HP, 96,
		        "the shocking arc deals round(10*0.4) to a nearby char");
		checkEq(enemy->HP, 100,
		        "the defender is removed from the arc on dry land");
	}
	{
		openLevel();
		const auto shock = spd::makeRef<ExposedShockElemental>();
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = 10;
		enemy->HP = 100;
		enemy->HT = 100;
		actors::Actor::add(enemy);
		const auto other = spd::makeRef<TestEnemy>();
		other->pos = 11;
		other->HP = 100;
		other->HT = 100;
		actors::Actor::add(other);
		(*game::Dungeon::level)
			.water[static_cast<std::size_t>(enemy->pos)] = 1;

		shock->meleeProc(enemy.get(), 10);
		checkEq(other->HP, 96,
		        "water keeps the nearby char in the shocking arc");
		checkEq(enemy->HP, 96,
		        "water keeps the defender in the shocking arc");
	}
	{
		openLevel();
		const auto shock = spd::makeRef<ExposedShockElemental>();
		// Not scheduled: Blindness::detach is an unported refusal, so this
		// char must die with its buff instead of being detached by a reset.
		const auto target = spd::makeRef<TestEnemy>();
		target->HP = 100;
		target->HT = 100;

		shock->rangedProc(target.get());
		const spd::Ref<buffs::Buff> blind = target->buff(kBlindnessName);
		check(blind != nullptr,
		      "ShockElemental ranged applies Blindness");
		if (blind != nullptr) {
			check(blind->cooldown() == buffs::Blindness::DURATION / 2.0f,
			      "Blindness is applied for half its DURATION");
		}
	}
}

// ---------------------------------------------------------------------------
// 10. NewbornFireElemental: charged attack, zap, bundle
// ---------------------------------------------------------------------------

void testNewbornMeleeProc() {
	openLevel();
	const auto newborn = spd::makeRef<ExposedNewbornFireElemental>();
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->HP = 100;
	enemy->HT = 100;

	const int64_t seed = seedWithInt(2, 0);
	check(seed != -1, "found an Int(2)==0 seed for Newborn");
	if (seed == -1) return;

	watabou::Random::pushGenerator(seed);
	newborn->meleeProc(enemy.get(), 5);
	watabou::Random::popGenerator();
	check(enemy->buff(kBurningName) == nullptr,
	      "Newborn melee does not ignite unless summoned");

	newborn->setSummonedALly();
	watabou::Random::pushGenerator(seed);
	newborn->meleeProc(enemy.get(), 5);
	watabou::Random::popGenerator();
	check(enemy->buff(kBurningName) != nullptr,
	      "summoned Newborn melee runs FireElemental's ignite");
}

void testNewbornChargedAttack() {
	openLevel();
	game::Dungeon::depth = 0;
	const auto hero = spd::makeRef<hero::Hero>();
	hero->pos = 14;  // (6,1)
	hero->HP = 100;
	hero->HT = 100;
	game::Dungeon::hero = hero;
	game::Dungeon::setHeroCharProvider(&dungeonHeroAsChar);
	actors::Actor::add(hero);

	const auto newborn = spd::makeRef<ExposedNewbornFireElemental>();
	newborn->pos = 9;  // (1,1)
	newborn->setCooldown(0);
	newborn->state = newborn->HUNTING;

	const int32_t savedScore = game::Statistics::questScores[1];
	game::Statistics::questScores[1] = 0;

	const bool charged = newborn->doAttack(hero.get());
	check(charged, "Newborn doAttack sets up the charged attack");
	check(newborn->cooldown() > 0.0f,
	      "the charged setup spends the gated delay");
	check(hero->buff(kBurningName) == nullptr,
	      "the charged setup does not burn yet");

	const bool acted = newborn->act();
	check(acted, "Newborn act fires the charged zap");
	check(hero->buff(kBurningName) != nullptr,
	      "the charged zap burns the target");
	checkEq(game::Statistics::questScores[1], -200,
	        "burning the hero costs 200 quest score");

	const spd::Class* const fireClass = spd::findClass(kFireBlobName);
	check(fireClass != nullptr, "Fire is registered (kLinkFire anchor)");
	if (fireClass != nullptr) {
		check(blobs::Blob::volumeAt(hero->pos, fireClass) > 0,
		      "the charged zap seeds a Fire blob on the target cell");
	}

	game::Statistics::questScores[1] = savedScore;
}

void testNewbornBundle() {
	resetWorld();
	const auto a = spd::makeRef<ExposedNewbornFireElemental>();
	spd::Bundle bundle;
	a->storeInBundle(bundle);
	bundle.putInt("cooldown", 7);
	bundle.putInt("targeting_pos", 13);
	bundle.putBool("summoned_ally", true);

	const auto b = spd::makeRef<ExposedNewbornFireElemental>();
	b->restoreFromBundle(bundle);
	checkEq(b->cooldownValue(), 7, "cooldown restores");
	check(b->summoned(), "summoned_ally restores");
	checkEq(b->HT, 30, "a restored summoned ally recomputes HT");

	spd::Bundle out;
	b->storeInBundle(out);
	checkEq(out.getInt("cooldown"), 7, "cooldown round-trips");
	checkEq(out.getInt("targeting_pos"), 13, "targeting_pos round-trips");
	check(out.getBoolean("summoned_ally"), "summoned_ally round-trips");
}

// ---------------------------------------------------------------------------
// 11. random(): the RatSkull factor and 0.02/0.4/0.8 thresholds
// ---------------------------------------------------------------------------

void testRandom() {
	resetWorld();
	const int64_t seed = 0xe1a4d0;
	constexpr int kCalls = 512;

	std::vector<float> rolls;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kCalls * 2; i++) {
		rolls.push_back(watabou::Random::Float());
	}
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	std::size_t idx = 0;
	bool mappingOk = true;
	for (int i = 0; i < kCalls; i++) {
		const float alt = rolls[idx++];
		const spd::Class* const cls = mobs::Elemental::random();
		const char* expected;
		if (alt < 0.02f) {
			expected = kChaosElementalName;
		} else {
			const float roll = rolls[idx++];
			expected = roll < 0.4f
			               ? kFireElementalName
			               : (roll < 0.8f ? kFrostElementalName
			                             : kShockElementalName);
		}
		mappingOk = mappingOk && cls != nullptr &&
		            std::strcmp(cls->name, expected) == 0;
	}
	watabou::Random::popGenerator();
	check(mappingOk,
	      "Elemental::random maps Float 0.02/0.4/0.8 to "
	      "Chaos/Fire/Frost/Shock");
}

// ---------------------------------------------------------------------------
// 12. Registry round-trips
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force this TU into the link: its registrations live here.
	const auto probe = spd::makeRef<ExposedFireElemental>();
	(void)probe;

	const char* const names[] = {
		kFireElementalName,   kNewbornFireElementalName,
		kAllyNewBornElementalName, kFrostElementalName,
		kShockElementalName,  kChaosElementalName,
	};
	for (const char* name : names) {
		spd::Bundlable* const raw = spd::newInstance(name);
		check(raw != nullptr, "Elemental subclass is registered");
		if (raw == nullptr) continue;
		auto* const mob = static_cast<mobs::Mob*>(raw);
		checkStr(mob->javaClassName(), name,
		         "registry built the Elemental subclass");
		delete raw;
	}

	spd::Bundlable* const raw = spd::newInstance(kFireElementalName);
	if (raw == nullptr) return;
	auto* const fire = static_cast<mobs::Mob*>(raw);
	fire->maxLvl = 42;

	spd::Bundle parent;
	parent.putBundlable("mob", fire);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "FireElemental registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	checkEq(static_cast<mobs::Mob*>(raw2)->maxLvl, 42,
	        "FireElemental bundle field round-trips");
	checkEq(static_cast<mobs::Mob*>(raw2)->HT, 60,
	        "FireElemental bundle HT");
}

// ---------------------------------------------------------------------------
// Fatal cases: refusals (re-exec)
// ---------------------------------------------------------------------------

void caseDoAttackNullEnemy() {
	openLevel();
	const auto fire = spd::makeRef<ExposedFireElemental>();
	fire->doAttack(nullptr);
}

void caseChaosMeleeProc() {
	openLevel();
	const auto chaos = spd::makeRef<ExposedChaosElemental>();
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 10;
	chaos->pos = 9;
	chaos->meleeProc(enemy.get(), 3);
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"do-attack-null-enemy", caseDoAttackNullEnemy},
	{"chaos-melee-proc", caseChaosMeleeProc},
};

// -- re-exec plumbing (same shape as tests/mobs/test_dm100.cpp) --------------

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
	return std::string(buf, static_cast<std::size_t>(n));
#endif
}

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

int runParent(const std::string& exe) {
	int failures = 0;
	for (const Case& c : kCases) {
		const std::string cmd = "\"" + exe + "\" " + c.name;
		const int rc = std::system(cmd.c_str());
		// Never rc > 0: Windows aborts can return negative NTSTATUS values.
		const bool died =
			rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-24s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testDefaults();
	testDamageRollAndSkills();
	testActCooldownTick();
	testCanAttack();
	testDoAttackMelee();
	testDoAttackZap();
	testAddHarmful();
	testFireProcs();
	testFrostProcs();
	testShockProcs();
	testNewbornMeleeProc();
	testNewbornChargedAttack();
	testNewbornBundle();
	testRandom();
	testRegistryRoundTrip();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	g_failures += runParent(exe);

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
