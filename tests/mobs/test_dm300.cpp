// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM300.
//
// WHAT THIS PINS (DM300.java v4.0.3, 707 lines)
//  1. The instance initializer (:81-91): HP == HT == 300 (400 under
//     STRONGER_BOSSES), EXP 30, defenseSkill 15, the DM300Sprite dotted name
//     and the BOSS/INORGANIC/LARGE properties; the ability fields (:108-121)
//     including MAX_COOLDOWN 9 (7 under the challenge) and the exact
//     NormalIntRange(5, MAX) constructor draw; totalPylonsToActivate 2 (3).
//  2. damageRoll (:94-96) is exactly NormalIntRange(15,25), attackSkill
//     (:99-101) is 20 and drRoll (:104-106) is Char::drRoll() first then
//     NormalIntRange(0,10).
//  3. The immunity/resistance initializer (:674-685): Sleep is immune;
//     Terror/Charm/Vertigo/Cripple/Chill/Frost/Roots/Slow each halve incoming
//     damage (resist 0.5) and an unrelated class does neither.
//  4. Supercharge (:523-535, :541-565): the flag, pylonsActivated++, the
//     challenge-aware spend (3 / 2 turns), doubled speed, invulnerability,
//     isAlive() staying true at 0 HP while pylons remain, and
//     loseSupercharge()'s turnsSinceLastAbility clamp to MIN_COOLDOWN-3.
//  5. damage (:476-508): the LockedFloor credit (dmgTaken without the
//     challenge, dmgTaken/2 with it), the threshold clamp and the transition
//     into supercharge; supercharged damage is ignored and credits nothing.
//  6. The normal-phase act() ability: with an adjacent visible enemy and the
//     cooldown elapsed, Int(2)==0 selects GAS, resets the counter, redraws the
//     cooldown and schedules the delayed vent, which seeds ToxicGas along the
//     Ballistica path plus the target cell when driven.
//  7. ventGas (:373-402): the delayed VFX-priority actor, the path/target
//     seeding, the 250-volume supplement around the source and the
//     STRONGER_BOSSES gasMulti 2.
//  8. dropRocks (:409-471): the adjacent knockback through
//     WandOfBlastWave.throwChar, the FallingRockBuff append with non-empty
//     rock cells, the 6-12 rock damage (10-20 under the challenge) with
//     Paralysis prolong, the DM300/Pylon exclusion, and the "positions"
//     save key.
//  9. move (:322-346): stepping onto an INACTIVE_TRAP in HUNTING grants a
//     Barrier with shield 30 + (HT-HP)/10.
// 10. storeInBundle/restoreFromBundle (:133-157): every key round-trips and
//     a non-negative turnsSinceLastAbility marks the boss bar assigned.
// 11. The DM300 and DM300$FallingRockBuff registry entries resolve, and both
//     round-trip through spd::Bundle.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM300.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Pylon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace blobs = actors::blobs;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace levels = game::levels;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestHero;
using testmobs::TestLevel;

const char* const kDM300Name =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM300";
const char* const kFallingRockName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM300$"
	"FallingRockBuff";
const char* const kToxicGasName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kBarrierName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kParalysisName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kSleepName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Sleep";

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

int32_t bits(float f) {
	int32_t b;
	std::memcpy(&b, &f, sizeof(b));
	return b;
}

void checkBits(float got, float want, const char* what) {
	++g_checks;
	if (bits(got) != bits(want)) {
		std::fprintf(stderr, "FAIL: %s (got %#010x, want %#010x)\n", what,
		             static_cast<unsigned>(bits(got)),
		             static_cast<unsigned>(bits(want)));
		++g_failures;
	}
}

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, no limited drops, no challenges, a fresh scoreboard and the
// default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::LimitedDrops::reset();
	game::Dungeon::challenges = 0;
	game::Statistics::reset();
	watabou::Random::resetGenerators();
}

// The open 9x9 level, installed as Dungeon.level. Every actor below sits on an
// interior cell.
spd::Ref<TestLevel> openLevel(int w = 9, int h = 9) {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, w, h);
	game::Dungeon::level = level;
	return level;
}

spd::Ref<TestHero> installHero(int pos = 14) {
	const auto hero = spd::makeRef<TestHero>();
	hero->pos = pos;
	hero->HP = 100;
	hero->HT = 100;
	actors::Actor::add(hero);
	testmobs::heroSlot() = hero.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);
	return hero;
}

spd::Ref<buffs::LockedFloor> attachLock(const spd::Ref<TestHero>& hero) {
	const auto lock = spd::makeRef<buffs::LockedFloor>();
	const bool attached = lock->attachTo(*hero);
	check(attached, "LockedFloor attaches to the hero stand-in");
	return lock;
}

// LockedFloor.left is private; its own save key is the observable.
float lockLeft(const spd::Ref<buffs::LockedFloor>& lock) {
	spd::Bundle bundle;
	lock->storeInBundle(bundle);
	return bundle.getFloat("left");
}

// Finds the first seed in [1, limit) for which `pred` (evaluated with that
// seed pushed) is true, and leaves the RNG stack popped.
template <class Pred>
int64_t findSeed(int64_t limit, Pred pred) {
	for (int64_t seed = 1; seed < limit; ++seed) {
		watabou::Random::pushGenerator(seed);
		const bool ok = pred();
		watabou::Random::popGenerator();
		if (ok) return seed;
	}
	return -1;
}

// processOne() returns Java's doNext, and Actor.process() forces that to false
// when Dungeon.hero is null or dead (Actor.java:315-318). Actors that return
// true from act() -- like the delayed vent actor -- therefore report false from
// processOne() in the default test world, even though they did run. A living
// hero seam keeps doNext observable; the gas assertions that follow prove the
// actor really ran.
bool heroAliveForProcess() { return true; }

bool runOneActor() {
	actors::Actor::setHeroAliveCheck(&heroAliveForProcess);
	const bool doNext = actors::Actor::processOne();
	actors::Actor::setHeroAliveCheck(nullptr);
	return doNext;
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults and the ability-field draws
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM300>();

	checkEq(dm->HP, 300, "DM300 HP");
	checkEq(dm->HT, 300, "DM300 HT");
	checkEq(dm->EXP, 30, "DM300 EXP");
	checkEq(dm->defenseSkill_, 15, "DM300 defenseSkill field");
	checkEq(dm->pylonsActivated, 0, "no pylon activated yet");
	check(!dm->supercharged, "DM300 starts not supercharged");
	check(!dm->chargeAnnounced, "charge not announced yet");
	checkEq(dm->turnsSinceLastAbility, -1, "turnsSinceLastAbility starts -1");
	checkEq(dm->lastAbility, mobs::DM300::NONE, "lastAbility starts NONE");
	checkEq(dm->maxCooldown, 9, "MAX_COOLDOWN is 9 without the challenge");
	checkEq(dm->totalPylonsToActivate(), 2, "2 pylons without the challenge");
	check(dm->properties().contains(actors::Char::Property::BOSS),
	      "DM300 has the BOSS property");
	check(dm->properties().contains(actors::Char::Property::INORGANIC),
	      "DM300 has the INORGANIC property");
	check(dm->properties().contains(actors::Char::Property::LARGE),
	      "DM300 has the LARGE property");
	check(std::strcmp(dm->javaClassName(), kDM300Name) == 0,
	      "DM300 javaClassName");
	check(dm->spriteClass != nullptr &&
	          std::strcmp(dm->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "DM300Sprite") == 0,
	      "DM300 spriteClass is DM300Sprite");
	check(dm->alignment == actors::Char::Alignment::ENEMY,
	      "DM300 alignment ENEMY (Mob's constructor)");

	resetWorld();
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	const auto strong = spd::makeRef<mobs::DM300>();
	checkEq(strong->HP, 400, "STRONGER_BOSSES DM300 HP");
	checkEq(strong->HT, 400, "STRONGER_BOSSES DM300 HT");
	checkEq(strong->maxCooldown, 7, "STRONGER_BOSSES MAX_COOLDOWN is 7");
	checkEq(strong->totalPylonsToActivate(), 3,
	        "STRONGER_BOSSES needs 3 pylons");
}

void testInitialCooldownDraw() {
	const int64_t seed = 0x0d300001;

	watabou::Random::pushGenerator(seed);
	const int32_t expected = watabou::Random::NormalIntRange(5, 9);
	const int32_t nextExpected = watabou::Random::Int(1000);
	watabou::Random::popGenerator();

	resetWorld();
	watabou::Random::pushGenerator(seed);
	const auto dm = spd::makeRef<mobs::DM300>();
	const int32_t nextGot = watabou::Random::Int(1000);
	watabou::Random::popGenerator();

	checkEq(dm->abilityCooldown, expected,
	        "abilityCooldown is exactly NormalIntRange(5, MAX_COOLDOWN)");
	checkEq(nextGot, nextExpected,
	        "the constructor consumes exactly that one draw");
}

// ---------------------------------------------------------------------------
// 2. damageRoll / attackSkill / drRoll
// ---------------------------------------------------------------------------

void testCombatStats() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM300>();
	const int64_t seed = 0x0d300002;
	constexpr int kDraws = 200;

	std::vector<int32_t> got;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) got.push_back(dm->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> want;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		want.push_back(watabou::Random::NormalIntRange(15, 25));
	}
	watabou::Random::popGenerator();
	check(got == want, "damageRoll is exactly NormalIntRange(15,25)");

	checkEq(dm->attackSkill(nullptr), 20, "attackSkill(null) is 20");

	watabou::Random::pushGenerator(seed);
	const int32_t base = dm->Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 10);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t gotDr = dm->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	checkEq(gotDr, base + extra,
	        "drRoll = Char::drRoll() then NormalIntRange(0,10)");
	checkEq(nextGot, nextExpected, "drRoll consumes exactly those draws");
}

// ---------------------------------------------------------------------------
// 3. Immunities and resistances
// ---------------------------------------------------------------------------

void testImmunitiesAndResistances() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM300>();

	check(dm->isImmune(actors::Char::DamageSource(kSleepName)),
	      "DM300 is immune to Sleep");

	const char* const resisted[] = {
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror",
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm",
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo",
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple",
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill",
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost",
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots",
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow",
	};
	for (const char* const name : resisted) {
		checkBits(dm->resist(actors::Char::DamageSource(name)), 0.5f,
		          "each listed resistance halves the damage");
	}

	const char* const unrelated =
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
	checkBits(dm->resist(actors::Char::DamageSource(unrelated)), 1.0f,
	          "an unlisted class is not resisted");
	check(!dm->isImmune(actors::Char::DamageSource(unrelated)),
	      "an unlisted class is not immune");
}

// ---------------------------------------------------------------------------
// 4. Supercharge phases
// ---------------------------------------------------------------------------

void testSupercharge() {
	openLevel();
	const auto dm = spd::makeRef<mobs::DM300>();
	dm->pos = 40;
	dm->HP = dm->HT = 300;

	const float baseSpeed = dm->Mob::speed();

	dm->supercharge();

	check(dm->supercharged, "supercharge() sets the flag");
	check(dm->isSupercharged(), "isSupercharged() reports it");
	checkEq(dm->pylonsActivated, 1, "supercharge() activates one pylon");
	check(!dm->chargeAnnounced, "supercharge() resets chargeAnnounced");
	checkBits(dm->cooldown(), 3.0f,
	          "supercharge() spends 3 turns without the challenge");
	checkBits(dm->speed(), baseSpeed * 2.0f,
	          "supercharged speed is doubled");
	check(dm->isInvulnerable("com.test.Dm300Hit"),
	      "supercharged DM300 is invulnerable");

	dm->HP = 0;
	check(dm->isAlive(), "0 HP is still alive while a pylon remains");
	dm->pylonsActivated = 2;
	check(!dm->isAlive(), "0 HP is dead once every pylon is destroyed");

	dm->turnsSinceLastAbility = 100;
	dm->loseSupercharge();
	check(!dm->supercharged, "loseSupercharge() clears the flag");
	checkEq(dm->turnsSinceLastAbility, mobs::DM300::MIN_COOLDOWN - 3,
	        "loseSupercharge() clamps turnsSinceLastAbility");

	// Under the challenge the charge costs 2 turns and needs 3 pylons.
	resetWorld();
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	const auto strong = spd::makeRef<mobs::DM300>();
	strong->pos = 40;
	strong->supercharge();
	checkBits(strong->cooldown(), 2.0f,
	          "STRONGER_BOSSES supercharge spends 2 turns");
	strong->HP = 0;
	strong->pylonsActivated = 2;
	check(strong->isAlive(),
	      "under the challenge 0 HP survives two destroyed pylons");
	strong->pylonsActivated = 3;
	check(!strong->isAlive(), "and dies once the third pylon is destroyed");
}

void testSuperchargedDamageIgnored() {
	const auto level = openLevel();
	(void)level;
	const auto hero = installHero();
	const auto lock = attachLock(hero);
	lock->removeTime(20.0f);
	const float before = lockLeft(lock);

	const auto dm = spd::makeRef<mobs::DM300>();
	dm->pos = 40;
	dm->HP = dm->HT = 300;
	dm->supercharged = true;

	dm->damage(10, actors::Char::DamageSource("com.test.Dm300Hit"));

	checkEq(dm->HP, 300, "supercharged DM300 takes no damage");
	checkBits(lockLeft(lock), before,
	          "supercharged DM300 credits no LockedFloor time");
}

// ---------------------------------------------------------------------------
// 5. damage: LockedFloor credit and the threshold clamp
// ---------------------------------------------------------------------------

void testDamageThresholdAndLockedFloor() {
	openLevel(9, 9);
	const auto hero = installHero();
	const auto lock = attachLock(hero);
	lock->removeTime(20.0f);  // start at 30 so the credit is visible

	const auto dm = spd::makeRef<mobs::DM300>();
	dm->pos = 40;
	dm->HP = 205;
	dm->HT = 300;

	dm->damage(10, actors::Char::DamageSource("com.test.Dm300Hit"));

	checkEq(dm->HP, 200,
	        "crossing HT/3 clamps HP to the threshold (Java raises it back)");
	check(dm->supercharged, "crossing the threshold supercharges");
	checkEq(dm->pylonsActivated, 1, "the threshold activates a pylon");
	checkBits(lockLeft(lock), 40.0f,
	          "10 damage credits exactly 10 LockedFloor time");

	// Second threshold at HT/3*(2-1) = 100.
	dm->supercharged = false;
	dm->HP = 105;
	dm->damage(10, actors::Char::DamageSource("com.test.Dm300Hit"));
	checkEq(dm->HP, 100, "the second threshold clamps to 100");
	checkEq(dm->pylonsActivated, 2, "the second threshold activates a pylon");

	// The challenge halves the LockedFloor credit and moves the thresholds.
	resetWorld();
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	const auto hero2 = installHero();
	const auto lock2 = attachLock(hero2);
	lock2->removeTime(10.0f);  // challenge start is 20

	const auto strong = spd::makeRef<mobs::DM300>();
	strong->pos = 40;
	strong->HP = 305;
	strong->HT = 400;
	strong->damage(10, actors::Char::DamageSource("com.test.Dm300Hit"));
	checkEq(strong->HP, 300, "challenge threshold is HT/4*(3-pylons)");
	check(strong->supercharged, "the challenge threshold supercharges too");
	checkBits(lockLeft(lock2), 15.0f,
	          "the challenge credits dmgTaken/2 LockedFloor time");
}

// ---------------------------------------------------------------------------
// 6. Normal-phase act(): the weighted ability choice and its gas branch
// ---------------------------------------------------------------------------

void testActNormalPhaseGas() {
	const auto level = openLevel(11, 11);
	const auto dm = spd::makeRef<mobs::DM300>();
	dm->pos = 5 + 5 * 11;
	dm->HP = dm->HT = 300;
	dm->fieldOfView.assign(static_cast<size_t>(level->length()), 1);
	dm->state = dm->HUNTING;

	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = dm->pos + 1;
	enemy->HP = enemy->HT = 1000;
	dm->enemy = enemy.get();
	dm->turnsSinceLastAbility = dm->abilityCooldown + 1;
	dm->lastAbility = mobs::DM300::NONE;

	const int64_t seed = findSeed(100000, []() {
		return watabou::Random::Int(2) == 0;
	});
	check(seed >= 0, "found a seed whose Int(2) is 0 (GAS)");

	watabou::Random::pushGenerator(seed);
	const bool acted = dm->act();
	watabou::Random::popGenerator();

	check(acted, "the ability turn returns true");
	checkEq(dm->lastAbility, mobs::DM300::GAS, "Int(2)==0 selects GAS");
	checkEq(dm->turnsSinceLastAbility, 0, "using an ability resets the turns");
	check(dm->abilityCooldown >= mobs::DM300::MIN_COOLDOWN &&
	          dm->abilityCooldown <= dm->maxCooldown,
	      "the ability redraws its cooldown in range");

	// The delayed vent actor is the only scheduled actor; drive it.
	check(runOneActor(), "the delayed vent actor runs");
	spd::Class* const gasType = spd::findClass(kToxicGasName);
	check(gasType != nullptr, "ToxicGas is registered");
	if (gasType == nullptr) return;
	const spd::Ref<blobs::Blob> gas = level->blobs.get(gasType);
	check(gas != nullptr, "the act() gas branch seeded ToxicGas");
	if (gas == nullptr) return;
	checkEq(gas->cur[enemy->pos], 147,
	        "the target cell holds path 20 + collision 100 + supplement 27");
}

// ---------------------------------------------------------------------------
// 7. ventGas: the delayed actor and the 250-volume supplement
// ---------------------------------------------------------------------------

void testVentGas() {
	// A 17x3 floor: source (1,1) and target (15,1) are 14 cells apart, so the
	// path seeds 15*20 = 300 >= 250 and no supplement is needed.
	const auto level = openLevel(17, 3);
	const auto dm = spd::makeRef<mobs::DM300>();
	dm->pos = 1 + 1 * 17;
	const auto target = spd::makeRef<TestEnemy>();
	target->pos = 15 + 1 * 17;

	dm->ventGas(target.get());
	check(runOneActor(), "the delayed vent actor runs");

	spd::Class* const gasType = spd::findClass(kToxicGasName);
	check(gasType != nullptr, "ToxicGas is registered");
	if (gasType == nullptr) return;
	const spd::Ref<blobs::Blob> gas = level->blobs.get(gasType);
	check(gas != nullptr, "ventGas seeded a ToxicGas blob");
	if (gas == nullptr) return;

	checkEq(gas->cur[dm->pos], 20, "the source cell holds 20");
	checkEq(gas->cur[dm->pos + 7], 20, "a mid-path cell holds 20");
	checkEq(gas->cur[target->pos], 120,
	        "the target cell holds path 20 + collision 100");
	checkEq(gas->volume, 15 * 20 + 100,
	        "a long path needs no 250-volume supplement");

	// A short path triggers the supplement: every neighbour of the source
	// gains ceil((250 - vented)/8).
	resetWorld();
	const auto shortLevel = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*shortLevel, 9, 9);
	game::Dungeon::level = shortLevel;
	const auto dm2 = spd::makeRef<mobs::DM300>();
	dm2->pos = 4 + 4 * 9;
	const auto closeFoe = spd::makeRef<TestEnemy>();
	closeFoe->pos = dm2->pos + 1;
	dm2->ventGas(closeFoe.get());
	check(runOneActor(), "the short-path vent actor runs");
	const spd::Ref<blobs::Blob> gas2 = shortLevel->blobs.get(gasType);
	check(gas2 != nullptr, "the short path seeded ToxicGas");
	if (gas2 == nullptr) return;
	// dist 1 -> 2 path cells * 20 = 40 vented; supplement
	// ceil((250-40)/8) = 27 per neighbour.
	checkEq(gas2->cur[dm2->pos + watabou::PathFinder::NEIGHBOURS8[0]], 27,
	        "the short path supplements every source neighbour");
	checkEq(gas2->volume, 2 * 20 + 100 + 8 * 27,
	        "short-path volume = path + target + supplement");

	// STRONGER_BOSSES doubles every seed (gasMulti 2).
	resetWorld();
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	const auto strongLevel = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*strongLevel, 17, 3);
	game::Dungeon::level = strongLevel;
	const auto dm3 = spd::makeRef<mobs::DM300>();
	dm3->pos = 1 + 1 * 17;
	const auto farFoe = spd::makeRef<TestEnemy>();
	farFoe->pos = 15 + 1 * 17;
	dm3->ventGas(farFoe.get());
	check(runOneActor(), "the challenge vent actor runs");
	const spd::Ref<blobs::Blob> gas3 = strongLevel->blobs.get(gasType);
	check(gas3 != nullptr, "the challenge path seeded ToxicGas");
	if (gas3 == nullptr) return;
	checkEq(gas3->cur[farFoe->pos], 240,
	        "gasMulti 2 doubles the target cell (40 path + 200 collision)");
	checkEq(gas3->volume, 15 * 40 + 200,
	        "gasMulti 2 doubles the whole volume");
}

// ---------------------------------------------------------------------------
// 8. dropRocks: knockback, the buff and its damage
// ---------------------------------------------------------------------------

void testDropRocks() {
	const auto level = openLevel(9, 9);
	const auto dm = spd::makeRef<mobs::DM300>();
	dm->pos = 4 + 4 * 9;
	dm->HP = dm->HT = 300;
	dm->fieldOfView.assign(static_cast<size_t>(level->length()), 1);

	const auto target = spd::makeRef<TestEnemy>();
	target->pos = dm->pos + 1;
	target->HP = target->HT = 1000;
	actors::Actor::add(target);

	dm->dropRocks(target.get());

	// dropRocks() calls throwChar with power 2 for an adjacent target, and
	// MAGIC_BOLT does not stop at the opposite-adjacent cell, so the target
	// travels the full two cells (the same power-2 push pinned by
	// test_wand_blastwave.cpp).
	checkEq(target->pos, dm->pos + 3,
	        "adjacent target is knocked two tiles along the opposite "
	        "trajectory");

	const spd::Ref<buffs::Buff> rockRaw = dm->buff(kFallingRockName);
	check(rockRaw != nullptr, "dropRocks appends a FallingRockBuff");
	if (rockRaw == nullptr) return;
	auto* const rock =
		static_cast<mobs::DM300::FallingRockBuff*>(rockRaw.get());
	check(rock->rockPositions.has_value() && !rock->rockPositions->empty(),
	      "the rock cell list is non-empty");

	// The "positions" save key round-trips.
	spd::Bundle saved;
	rock->storeInBundle(saved);
	check(saved.contains("positions"),
	      "FallingRockBuff writes the positions key");

	// Drive the fall onto the target: 6-12 damage and Paralysis.
	rock->rockPositions = std::vector<int32_t>{target->pos};
	const int32_t before = target->HP;
	const bool acted = rock->act();
	check(acted, "FallingRockBuff::act reports the turn continues");
	const int32_t lost = before - target->HP;
	check(lost >= 6 && lost <= 12,
	      "rock damage is NormalIntRange(6,12) without the challenge");
	check(target->buff(kParalysisName) != nullptr,
	      "rocks prolong Paralysis on the survivor");
	check(dm->buff(kFallingRockName) == nullptr,
	      "the rock buff detached after acting");

	// The challenge raises the damage and the exclusion still holds.
	resetWorld();
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	const auto level2 = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level2, 9, 9);
	game::Dungeon::level = level2;
	const auto dm2 = spd::makeRef<mobs::DM300>();
	dm2->pos = 40;
	const auto target2 = spd::makeRef<TestEnemy>();
	target2->pos = 50;
	target2->HP = target2->HT = 1000;
	actors::Actor::add(target2);
	const auto rock2 = spd::makeRef<mobs::DM300::FallingRockBuff>();
	check(rock2->attachTo(*dm2), "the rock buff attaches to DM300");
	rock2->rockPositions = std::vector<int32_t>{target2->pos};
	const int32_t before2 = target2->HP;
	(void)rock2->act();
	const int32_t lost2 = before2 - target2->HP;
	check(lost2 >= 10 && lost2 <= 20,
	      "challenge rock damage is NormalIntRange(10,20)");

	// DM300 and Pylon are excluded from the rockfall.
	const auto rock3 = spd::makeRef<mobs::DM300::FallingRockBuff>();
	check(rock3->attachTo(*dm2), "a second rock buff attaches");
	const int32_t dmHp = dm2->HP;
	rock3->affectChar(dm2.get());
	checkEq(dm2->HP, dmHp, "DM300 is excluded from its own rockfall");
	const auto pylon = spd::makeRef<mobs::Pylon>();
	const int32_t pylonHp = pylon->HP;
	rock3->affectChar(pylon.get());
	checkEq(pylon->HP, pylonHp, "Pylon is excluded from the rockfall");
	rock3->detach();
}

// ---------------------------------------------------------------------------
// 9. move: the INACTIVE_TRAP Barrier
// ---------------------------------------------------------------------------

void testMoveBarrier() {
	const auto level = openLevel(9, 9);
	const auto dm = spd::makeRef<mobs::DM300>();
	dm->pos = 40;
	dm->HP = 250;
	dm->HT = 300;
	dm->state = dm->HUNTING;

	level->map[41] = levels::Terrain::INACTIVE_TRAP;
	dm->move(41, false);

	checkEq(dm->pos, 41, "DM300 moved onto the trap cell");
	const spd::Ref<buffs::Buff> barrierRaw = dm->buff(kBarrierName);
	check(barrierRaw != nullptr, "the trap grants a Barrier");
	if (barrierRaw != nullptr) {
		auto* const barrier = static_cast<buffs::Barrier*>(barrierRaw.get());
		checkEq(barrier->shielding(), 35,
		        "shield is 30 + (HT-HP)/10 = 35");
	}

	// Not in HUNTING: no barrier.
	resetWorld();
	const auto level2 = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level2, 9, 9);
	game::Dungeon::level = level2;
	const auto dm2 = spd::makeRef<mobs::DM300>();
	dm2->pos = 40;
	dm2->state = dm2->PASSIVE;
	level2->map[41] = levels::Terrain::INACTIVE_TRAP;
	dm2->move(41, false);
	check(dm2->buff(kBarrierName) == nullptr,
	      "a non-HUNTING DM300 gains no barrier");
}

// ---------------------------------------------------------------------------
// 10. Bundle round-trip
// ---------------------------------------------------------------------------

void testBundleRoundTrip() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM300>();
	dm->pylonsActivated = 1;
	dm->supercharged = true;
	dm->chargeAnnounced = true;
	dm->turnsSinceLastAbility = 4;
	dm->abilityCooldown = 7;
	dm->lastAbility = mobs::DM300::GAS;
	dm->HP = 123;
	dm->HT = 300;
	dm->state = dm->HUNTING;

	spd::Bundle bundle;
	dm->storeInBundle(bundle);

	check(bundle.contains("pylons_activated"), "writes pylons_activated");
	check(bundle.contains("supercharged"), "writes supercharged");
	check(bundle.contains("charge_announced"), "writes charge_announced");
	check(bundle.contains("turns_since_last_ability"),
	      "writes turns_since_last_ability");
	check(bundle.contains("ability_cooldown"), "writes ability_cooldown");
	check(bundle.contains("last_ability"), "writes last_ability");

	const auto restored = spd::makeRef<mobs::DM300>();
	restored->restoreFromBundle(bundle);

	checkEq(restored->pylonsActivated, 1, "pylonsActivated round-trips");
	check(restored->supercharged, "supercharged round-trips");
	check(restored->chargeAnnounced, "chargeAnnounced round-trips");
	checkEq(restored->turnsSinceLastAbility, 4,
	        "turnsSinceLastAbility round-trips");
	checkEq(restored->abilityCooldown, 7, "abilityCooldown round-trips");
	checkEq(restored->lastAbility, mobs::DM300::GAS, "lastAbility round-trips");
	checkEq(restored->HP, 123, "HP round-trips through Mob/Char");
	checkEq(restored->HT, 300, "HT round-trips through Mob/Char");
	check(restored->state == restored->HUNTING, "the HUNTING state round-trips");
	check(restored->bossBarAssigned,
	      "a non-negative turnsSinceLastAbility marks the boss bar assigned");

	// A -1 counter does not assign the bar.
	const auto fresh = spd::makeRef<mobs::DM300>();
	spd::Bundle freshBundle;
	fresh->storeInBundle(freshBundle);
	const auto freshRestored = spd::makeRef<mobs::DM300>();
	freshRestored->restoreFromBundle(freshBundle);
	check(!freshRestored->bossBarAssigned,
	      "turnsSinceLastAbility -1 leaves the bar unassigned");
}

// ---------------------------------------------------------------------------
// 11. Registry round-trip for DM300 and DM300$FallingRockBuff
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force the TU into this link: its static registrations live there.
	const auto probe = spd::makeRef<mobs::DM300>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kDM300Name);
	check(raw != nullptr, "DM300 is registered");
	if (raw == nullptr) return;
	auto* const asMob = static_cast<mobs::DM300*>(raw);
	check(std::strcmp(asMob->javaClassName(), kDM300Name) == 0,
	      "the registry built a DM300");

	const auto source = spd::makeRef<mobs::DM300>();
	source->pylonsActivated = 2;
	source->supercharged = true;
	source->turnsSinceLastAbility = 9;
	spd::Bundle parent;
	parent.putBundlable("boss", source.get());
	spd::Bundlable* const raw2 = parent.get("boss");
	check(raw2 != nullptr, "DM300 resolves from a bundle");
	if (raw2 == nullptr) return;
	spd::Bundle inner = parent.getBundle("boss");
	raw2->restoreFromBundle(inner);
	auto* const restored = static_cast<mobs::DM300*>(raw2);
	checkEq(restored->pylonsActivated, 2, "a bundle field round-trips");
	check(restored->supercharged, "supercharged round-trips via the registry");

	// The nested rock buff is registered under its JVM binary name.
	spd::Bundlable* const rockRaw = spd::newInstance(kFallingRockName);
	check(rockRaw != nullptr, "DM300$FallingRockBuff is registered");
	if (rockRaw == nullptr) return;
	auto* const rock = static_cast<mobs::DM300::FallingRockBuff*>(rockRaw);
	rock->setRockPositions(std::vector<int32_t>{3, 7, 11});
	spd::Bundle rockBundle;
	rock->storeInBundle(rockBundle);
	const auto rockRestored = spd::makeRef<mobs::DM300::FallingRockBuff>();
	rockRestored->restoreFromBundle(rockBundle);
	check(rockRestored->rockPositions.has_value() &&
	          rockRestored->rockPositions->size() == 3 &&
	          (*rockRestored->rockPositions)[0] == 3 &&
	          (*rockRestored->rockPositions)[1] == 7 &&
	          (*rockRestored->rockPositions)[2] == 11,
	      "the rock positions round-trip");
}

// ---------------------------------------------------------------------------
// 12. description
// ---------------------------------------------------------------------------

void testDescription() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM300>();
	const spd::String base = dm->description();
	check(!base.isEmpty(), "DM300 has a description");
	dm->supercharged = true;
	const spd::String charged = dm->description();
	check(charged.length() > base.length(),
	      "a supercharged DM300 appends desc_supercharged");
}

}  // namespace

int main() {
	testDefaults();
	testInitialCooldownDraw();
	testCombatStats();
	testImmunitiesAndResistances();
	testSupercharge();
	testSuperchargedDamageIgnored();
	testDamageThresholdAndLockedFloor();
	testActNormalPhaseGas();
	testVentGas();
	testDropRocks();
	testMoveBarrier();
	testBundleRoundTrip();
	testRegistryRoundTrip();
	testDescription();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
