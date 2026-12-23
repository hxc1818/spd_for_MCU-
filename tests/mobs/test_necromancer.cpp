// Unit tests for
//   com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith,
//   com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer
//   (including the nested Necromancer$NecroSkeleton), and
//   com.shatteredpixel.shatteredpixeldungeon.actors.mobs.SpectralNecromancer
// (Wraith.java 175 lines, Necromancer.java 443 lines, SpectralNecromancer.java
// 165 lines, v4.0.3).
//
// WHAT THIS PINS
//  1. Wraith's instance initializer (1 HP, no EXP, maxLvl -2, flying,
//     UNDEAD+INORGANIC), its level-scaled damage/attack/defense numbers, and
//     the "level" save key round-trip (which re-applies adjustStats).
//  2. Wraith.spawnAt: placement on the requested cell, scalingDepth stats,
//     HUNTING, level.mobs membership, adjacent placement when the cell is
//     occupied (Random.element over NEIGHBOURS8 order), and the no-class
//     RatSkull-weighted exotic roll (Wraith or TormentedSpirit).
//  3. Necromancer's instance initializer (40 HP, defense 14, EXP 7, maxLvl
//     14, PotionOfHealing Class loot at 0.2f, UNDEAD, the Hunting state), the
//     NECRO_HP limited-drop loot chance, canAttack == false, and drRoll's
//     Char::drRoll-first draw order.
//  4. summonMinion creates a NecroSkeleton at summoningPos (20/25 HP, maxLvl
//     -5, WANDERING, spawningWeight 0), clears summoning/firstSummon, and puts
//     it on the level.
//  5. onZapComplete heals HT/5 per call up to HT, then attaches Adrenaline for
//     3 turns (which also proves the kLinkAdrenaline anchor kept Adrenaline's
//     registration in the link).
//  6. die() cleanup: a live aligned skeleton dies with its parent, and a
//     storedSkeletonID is resolved through Actor before being killed.
//  7. Necromancer's summoning/first_summon/summoning_pos/my_skeleton bundle
//     keys, including my_skeleton falling back to storedSkeletonID.
//  8. SpectralNecromancer's initializer, summonMinion spawning a Wraith at
//     level 4 and recording its id, die() killing the recorded wraith, and
//     the wraith_ids bundle round-trip.
//  9. Every JVM name in this family is registered (Wraith, Necromancer,
//     Necromancer$NecroSkeleton, SpectralNecromancer, Adrenaline).
//
// FATAL PATHS (re-exec'd child only, never in-process):
//  * Wraith::spawnAt(pos, TormentedSpirit.class) still needs Java's
//    Reflection.newInstance for a Wraith subclass other than Wraith.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstddef>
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Necromancer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/SpectralNecromancer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Wraith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/PathFinder.h"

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
namespace mobs = actors::mobs;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestLevel;

const char* const kWraithName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith";
const char* const kTormentedSpiritName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.TormentedSpirit";
const char* const kNecromancerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer";
const char* const kNecroSkeletonName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer$"
	"NecroSkeleton";
const char* const kSpectralName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	"SpectralNecromancer";
const char* const kAdrenalineName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Adrenaline";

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

void checkBits(float got, int32_t wantBits, const char* what) {
	++g_checks;
	if (bits(got) != wantBits) {
		std::fprintf(stderr, "FAIL: %s (got %#010x, want %#010x)\n", what,
		             static_cast<unsigned>(bits(got)),
		             static_cast<unsigned>(wantBits));
		++g_failures;
	}
}

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, no limited drops, depth 0 and the default RNG stack.
void resetWorld() {
	game::Dungeon::resetRun();
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	watabou::Random::resetGenerators();
}

// A fully open 9x9 floor (w >= 7, h >= 7 so interior cells exist), installed
// as Dungeon.level.
spd::Ref<TestLevel> openLevel() {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

// Replays n draws of f from one seed, restoring the previous generator.
template <class F>
std::vector<int32_t> replay(int64_t seed, int n, F f) {
	std::vector<int32_t> out;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < n; i++) out.push_back(f());
	watabou::Random::popGenerator();
	return out;
}

spd::Ref<mobs::Mob> findMobByName(const spd::Ref<TestLevel>& level,
                                 const char* name) {
	for (const spd::Ref<mobs::Mob>& m : level->mobs) {
		if (std::strcmp(m->javaClassName(), name) == 0) return m;
	}
	return nullptr;
}

// ---------------------------------------------------------------------------
// 1. Wraith: defaults, scaled numbers, save round-trip
// ---------------------------------------------------------------------------

void testWraithDefaults() {
	resetWorld();
	const auto w = spd::makeRef<mobs::Wraith>();

	checkEq(w->HP, 1, "Wraith HP");
	checkEq(w->HT, 1, "Wraith HT");
	checkEq(w->EXP, 0, "Wraith EXP");
	checkEq(w->maxLvl, -2, "Wraith maxLvl");
	checkEq(w->level, 0, "Wraith level starts 0");
	check(w->flying, "Wraith is flying");
	check(w->properties().contains(actors::Char::Property::UNDEAD),
	      "Wraith has UNDEAD");
	check(w->properties().contains(actors::Char::Property::INORGANIC),
	      "Wraith has INORGANIC");
	check(w->alignment == actors::Char::Alignment::ENEMY,
	      "Wraith alignment ENEMY (Mob's constructor)");
	check(w->spriteClass != nullptr &&
	          std::strcmp(w->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "WraithSprite") == 0,
	      "Wraith spriteClass is WraithSprite");
	check(std::strcmp(w->javaClassName(), kWraithName) == 0,
	      "Wraith javaClassName");
	checkBits(w->spawningWeight(), bits(0.0f), "Wraith spawningWeight is 0");
}

void testWraithStats() {
	resetWorld();
	const auto w = spd::makeRef<mobs::Wraith>();
	w->adjustStats(5);

	checkEq(w->level, 5, "adjustStats stores the level");
	checkEq(w->attackSkill(nullptr), 15, "attackSkill = 10 + level");
	checkEq(w->defenseSkill_, 75, "defenseSkill = attackSkill * 5");
	check(w->enemySeen, "adjustStats marks the enemy seen");

	const int64_t seed = 0x22a001;
	constexpr int kDraws = 200;
	const std::vector<int32_t> got =
		replay(seed, kDraws, [&] { return w->damageRoll(); });
	const std::vector<int32_t> want = replay(seed, kDraws, [] {
		return watabou::Random::NormalIntRange(1 + 5 / 2, 2 + 5);
	});
	check(got == want, "damageRoll is exactly NormalIntRange(3,7) at level 5");

	w->adjustStats(0);
	checkEq(w->attackSkill(nullptr), 10, "attackSkill at level 0");
	checkEq(w->defenseSkill_, 50, "defenseSkill at level 0");

	// reset() drops back into wandering.
	w->state = w->HUNTING;
	check(w->reset(), "Wraith::reset returns true");
	check(w->state == w->WANDERING, "reset puts the wraith back to WANDERING");
}

void testWraithSave() {
	resetWorld();
	const auto w = spd::makeRef<mobs::Wraith>();
	w->adjustStats(7);

	spd::Bundle bundle;
	w->storeInBundle(bundle);
	check(bundle.contains("level"), "Wraith writes level");
	checkEq(bundle.getInt("level"), 7, "level value");

	const auto restored = spd::makeRef<mobs::Wraith>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->level, 7, "level round-trips");
	checkEq(restored->defenseSkill_, 85,
	        "restore re-applies adjustStats (defenseSkill)");
	check(restored->enemySeen, "restore re-applies adjustStats (enemySeen)");
}

// ---------------------------------------------------------------------------
// 2. Wraith.spawnAt
// ---------------------------------------------------------------------------

void testWraithSpawn() {
	resetWorld();
	const auto level = openLevel();
	game::Dungeon::depth = 3;

	const auto w = mobs::Wraith::spawnAt(40, kWraithName);
	check(w != nullptr, "spawnAt returns a wraith on a free cell");
	if (w == nullptr) return;

	checkEq(w->pos, 40, "spawnAt uses the requested cell");
	checkEq(w->level, 3, "spawnAt scales to Dungeon.scalingDepth()");
	checkEq(w->defenseSkill_, 65, "scaled defenseSkill = (10+3)*5");
	check(w->state == w->HUNTING, "spawnAt starts HUNTING");
	check(level->mobs.contains(w), "spawnAt adds the wraith to level.mobs");
	// No live scene in the test: GameScene.add's scheduler half is skipped.
	check(actors::Actor::findById(w->id()) == nullptr,
	      "no scene means no scheduler entry");

	// A blocked cell falls back to a random adjacent one (allowAdjacent).
	const auto blocker = spd::makeRef<TestEnemy>();
	blocker->pos = 40;
	actors::Actor::add(blocker);

	const int64_t seed = 0x77aa11;
	watabou::Random::pushGenerator(seed);
	const int32_t idx = watabou::Random::Int(8);
	watabou::Random::popGenerator();
	// PathFinder.NEIGHBOURS8 order for width 9 around cell 40:
	// {-width-1, -width, -width+1, -1, +1, +width-1, +width, +width+1}
	const int32_t candidates[8] = {30, 31, 32, 39, 41, 48, 49, 50};

	watabou::Random::pushGenerator(seed);
	const auto w2 = mobs::Wraith::spawnAt(40, kWraithName);
	watabou::Random::popGenerator();
	check(w2 != nullptr, "spawnAt finds an adjacent cell");
	if (w2 != nullptr) {
		checkEq(w2->pos, candidates[idx],
		        "adjacent cell is Random.element(NEIGHBOURS8 order)");
	}
}

// The no-class branch now rolls the real RatSkull-weighted exotic chance;
// both outcomes are constructible.
void testWraithSpawnNoClass() {
	resetWorld();
	openLevel();

	watabou::Random::pushGenerator(0x5eed);
	const auto w = mobs::Wraith::spawnAt(40);
	watabou::Random::popGenerator();
	check(w != nullptr, "spawnAt with no class returns a wraith");
	if (w == nullptr) return;
	check(std::strcmp(w->javaClassName(), kWraithName) == 0 ||
	          std::strcmp(w->javaClassName(), kTormentedSpiritName) == 0,
	      "the no-class branch builds a Wraith or TormentedSpirit");
}

// ---------------------------------------------------------------------------
// 3. Necromancer: defaults, loot chance, drRoll
// ---------------------------------------------------------------------------

void testNecromancerDefaults() {
	resetWorld();
	const auto n = spd::makeRef<mobs::Necromancer>();

	checkEq(n->HP, 40, "Necromancer HP");
	checkEq(n->HT, 40, "Necromancer HT");
	checkEq(n->defenseSkill_, 14, "Necromancer defenseSkill field");
	checkEq(n->EXP, 7, "Necromancer EXP");
	checkEq(n->maxLvl, 14, "Necromancer maxLvl");
	check(n->loot != nullptr &&
	          std::strcmp(n->loot,
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "potions.PotionOfHealing") == 0,
	      "Necromancer loot Class slot is PotionOfHealing");
	check(!n->lootCategory.has_value(),
	      "Necromancer has no Generator.Category loot");
	checkBits(n->lootChance_, bits(0.2f), "Necromancer lootChance 0.2f");
	check(n->properties().contains(actors::Char::Property::UNDEAD),
	      "Necromancer has UNDEAD");
	check(n->alignment == actors::Char::Alignment::ENEMY,
	      "Necromancer alignment ENEMY");
	check(!n->summoning, "summoning starts false");
	checkEq(n->summoningPos, -1, "summoningPos starts -1");
	check(n->firstSummon, "firstSummon starts true");
	check(n->mySkeleton == nullptr, "mySkeleton starts null");
	checkEq(n->storedSkeletonID, -1, "storedSkeletonID starts -1");
	check(n->HUNTING != nullptr, "HUNTING is installed");
	check(n->spriteClass != nullptr &&
	          std::strcmp(n->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "NecromancerSprite") == 0,
	      "Necromancer spriteClass");
	check(std::strcmp(n->javaClassName(), kNecromancerName) == 0,
	      "Necromancer javaClassName");
	check(!n->canAttack(nullptr), "Necromancer never melee-attacks");
}

void testNecromancerLootChance() {
	resetWorld();
	const auto n = spd::makeRef<mobs::Necromancer>();
	int& count = game::Dungeon::LimitedDrops::NECRO_HP.count;
	const int saved = count;

	count = 0;
	checkBits(n->lootChance(), bits(0.2f), "NECRO_HP 0 -> 0.2");
	count = 3;
	checkBits(n->lootChance(), bits(0.1f), "NECRO_HP 3 -> 0.1");
	count = 6;
	checkBits(n->lootChance(), bits(0.0f), "NECRO_HP 6 -> 0");

	count = saved;
}

void testNecromancerDrRoll() {
	resetWorld();
	const auto n = spd::makeRef<mobs::Necromancer>();

	const int64_t seed = 0x22b401;
	watabou::Random::pushGenerator(seed);
	const int32_t base = n->Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 5);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 9);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = n->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 9);
	watabou::Random::popGenerator();

	checkEq(got, base + extra, "drRoll = Char::drRoll() then (0,5)");
	checkEq(nextGot, nextExpected, "drRoll consumes exactly two draws");
}

// ---------------------------------------------------------------------------
// 4-6. Necromancer: summon, heal/Adrenaline, death cleanup
// ---------------------------------------------------------------------------

void testSummonSkeleton() {
	resetWorld();
	const auto level = openLevel();
	const auto n = spd::makeRef<mobs::Necromancer>();
	n->pos = 40;
	n->summoning = true;
	n->summoningPos = 42;

	n->summonMinion();

	check(!n->summoning, "summonMinion clears summoning");
	check(!n->firstSummon, "summonMinion clears firstSummon");
	const auto sk = n->mySkeleton;
	check(sk != nullptr, "summonMinion creates the skeleton");
	if (sk == nullptr) return;

	checkEq(sk->pos, 42, "the skeleton lands on summoningPos");
	checkEq(sk->HP, 20, "NecroSkeleton starts at 20 HP");
	checkEq(sk->HT, 25, "NecroSkeleton keeps Skeleton's 25 HT");
	checkEq(sk->maxLvl, -5, "NecroSkeleton maxLvl is -5");
	check(sk->state == sk->WANDERING, "NecroSkeleton starts WANDERING");
	checkBits(sk->spawningWeight(), bits(0.0f),
	          "NecroSkeleton spawningWeight is 0");
	check(std::strcmp(sk->javaClassName(), kNecroSkeletonName) == 0,
	      "NecroSkeleton javaClassName is the '$' binary name");
	check(level->mobs.contains(sk), "the skeleton joins level.mobs");
}

void testHealAndAdrenaline() {
	resetWorld();
	openLevel();
	const auto n = spd::makeRef<mobs::Necromancer>();
	n->pos = 40;
	n->summoningPos = 42;
	n->summonMinion();
	const auto sk = n->mySkeleton;
	check(sk != nullptr, "summon before heal");
	if (sk == nullptr) return;

	sk->HP = 10;
	n->onZapComplete();
	checkEq(sk->HP, 15, "onZapComplete heals HT/5");
	n->onZapComplete();
	checkEq(sk->HP, 20, "second heal");
	n->onZapComplete();
	checkEq(sk->HP, 25, "third heal reaches HT");
	n->onZapComplete();
	checkEq(sk->HP, 25, "heal is capped at HT");

	const spd::Ref<buffs::Buff> adrenaline = sk->buff(kAdrenalineName);
	check(adrenaline != nullptr,
	      "a full-health skeleton without Adrenaline gets it");
	if (adrenaline != nullptr) {
		checkBits(adrenaline->cooldown(), bits(3.0f),
		          "Adrenaline is affected for 3 turns");
	}

	// A second zap with Adrenaline already attached changes nothing.
	n->onZapComplete();
	check(sk->buff(kAdrenalineName) == adrenaline,
	      "existing Adrenaline is not replaced");
}

void testParentDeathCleansSkeleton() {
	resetWorld();
	const auto level = openLevel();
	const auto n = spd::makeRef<mobs::Necromancer>();
	n->pos = 40;
	// A plain-floor death skips the loot/hero tail (Mob::die runs it only for
	// ENEMY alignment); the skeleton must share the alignment for cleanup.
	n->alignment = actors::Char::Alignment::ALLY;
	level->mobs.add(n);
	actors::Actor::add(n);

	const auto sk = spd::makeRef<mobs::Necromancer::NecroSkeleton>();
	sk->pos = 43;
	sk->alignment = actors::Char::Alignment::ALLY;
	level->mobs.add(sk);
	actors::Actor::add(sk);
	n->mySkeleton = sk;

	n->die();

	check(!sk->isAlive(), "the parent's death kills its skeleton");
	check(!level->mobs.contains(sk), "the dead skeleton leaves level.mobs");
	check(actors::Actor::findById(sk->id()) == nullptr,
	      "the dead skeleton leaves the scheduler");
	check(!n->isAlive(), "the necromancer dies too");
	check(!level->mobs.contains(n), "the necromancer leaves level.mobs");
}

void testParentDeathResolvesStoredId() {
	resetWorld();
	const auto level = openLevel();
	const auto n = spd::makeRef<mobs::Necromancer>();
	n->pos = 40;
	n->alignment = actors::Char::Alignment::ALLY;

	const auto sk = spd::makeRef<mobs::Necromancer::NecroSkeleton>();
	sk->pos = 43;
	sk->alignment = actors::Char::Alignment::ALLY;
	level->mobs.add(sk);
	actors::Actor::add(sk);

	n->mySkeleton = nullptr;
	n->storedSkeletonID = sk->id();

	n->die();

	checkEq(n->storedSkeletonID, -1, "die() clears storedSkeletonID");
	check(!sk->isAlive(), "die() resolves the stored id and kills the skeleton");
	check(!level->mobs.contains(sk), "the resolved skeleton leaves the level");
}

// ---------------------------------------------------------------------------
// 7. Necromancer bundle
// ---------------------------------------------------------------------------

void testNecromancerSave() {
	resetWorld();
	const auto n = spd::makeRef<mobs::Necromancer>();
	const auto sk = spd::makeRef<mobs::Necromancer::NecroSkeleton>();
	n->summoning = true;
	n->firstSummon = false;
	n->summoningPos = 42;
	n->mySkeleton = sk;

	spd::Bundle bundle;
	n->storeInBundle(bundle);

	check(bundle.contains("summoning"), "Necromancer writes summoning");
	check(bundle.contains("first_summon"), "Necromancer writes first_summon");
	check(bundle.contains("summoning_pos"), "Necromancer writes summoning_pos");
	check(bundle.contains("my_skeleton"), "Necromancer writes my_skeleton");
	checkEq(bundle.getInt("summoning_pos"), 42, "summoning_pos value");
	checkEq(bundle.getInt("my_skeleton"), sk->id(), "my_skeleton is the id");

	const auto restored = spd::makeRef<mobs::Necromancer>();
	restored->restoreFromBundle(bundle);
	check(restored->summoning, "summoning round-trips");
	check(!restored->firstSummon, "first_summon round-trips");
	checkEq(restored->summoningPos, 42, "summoning_pos round-trips");
	checkEq(restored->storedSkeletonID, sk->id(),
	        "my_skeleton restores into storedSkeletonID");
	check(restored->mySkeleton == nullptr,
	      "restore does not eagerly resolve the skeleton");

	// A not-summoning necromancer with only a stored id: no summoning_pos key,
	// and my_skeleton falls back to the stored id.
	const auto n2 = spd::makeRef<mobs::Necromancer>();
	n2->summoning = false;
	n2->mySkeleton = nullptr;
	n2->storedSkeletonID = 777;
	spd::Bundle b2;
	n2->storeInBundle(b2);
	check(!b2.contains("summoning_pos"),
	      "summoning_pos is written only while summoning");
	checkEq(b2.getInt("my_skeleton"), 777,
	        "my_skeleton falls back to storedSkeletonID");
	const auto r2 = spd::makeRef<mobs::Necromancer>();
	r2->restoreFromBundle(b2);
	checkEq(r2->storedSkeletonID, 777, "the fallback id round-trips");

	// The nested skeleton is itself a Bundlable: its own Mob/Char fields
	// round-trip and its restored identity is the '$' binary name.
	const auto skel = spd::makeRef<mobs::Necromancer::NecroSkeleton>();
	skel->pos = 42;
	skel->HP = 11;
	spd::Bundle b3;
	skel->storeInBundle(b3);
	const auto r3 = spd::makeRef<mobs::Necromancer::NecroSkeleton>();
	r3->restoreFromBundle(b3);
	checkEq(r3->pos, 42, "NecroSkeleton pos round-trips");
	checkEq(r3->HP, 11, "NecroSkeleton HP round-trips");
	check(std::strcmp(r3->javaClassName(), kNecroSkeletonName) == 0,
	      "NecroSkeleton keeps its '$' name after restore");
}

// ---------------------------------------------------------------------------
// 8. SpectralNecromancer
// ---------------------------------------------------------------------------

void testSpectralDefaults() {
	resetWorld();
	const auto s = spd::makeRef<mobs::SpectralNecromancer>();

	checkEq(s->HP, 40, "SpectralNecromancer inherits 40 HP");
	checkEq(s->HT, 40, "SpectralNecromancer inherits 40 HT");
	checkEq(s->defenseSkill_, 14, "SpectralNecromancer inherits defense 14");
	checkEq(s->EXP, 7, "SpectralNecromancer inherits EXP 7");
	checkEq(s->maxLvl, 14, "SpectralNecromancer inherits maxLvl 14");
	checkEq(s->wraithIDs.size(), 0, "wraithIDs starts empty");
	check(s->HUNTING != nullptr, "SpectralNecromancer keeps the Hunting state");
	check(s->spriteClass != nullptr &&
	          std::strcmp(s->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "SpectralNecromancerSprite") == 0,
	      "SpectralNecromancer spriteClass");
	check(std::strcmp(s->javaClassName(), kSpectralName) == 0,
	      "SpectralNecromancer javaClassName");
}

void testSpectralSummonAndDeath() {
	resetWorld();
	const auto level = openLevel();
	const auto s = spd::makeRef<mobs::SpectralNecromancer>();
	s->pos = 40;
	s->summoning = true;
	s->summoningPos = 42;

	s->summonMinion();

	check(!s->summoning, "Spectral summon clears summoning");
	check(!s->firstSummon, "Spectral summon clears firstSummon");
	checkEq(s->wraithIDs.size(), 1, "Spectral summon records one wraith id");

	const auto found = findMobByName(level, kWraithName);
	check(found != nullptr, "the summoned wraith is on the level");
	if (found == nullptr) return;
	const auto w = std::static_pointer_cast<mobs::Wraith>(found);

	checkEq(w->pos, 42, "the wraith lands on summoningPos");
	checkEq(w->level, 4, "Spectral summon sets the wraith to level 4");
	checkEq(w->defenseSkill_, 70, "level 4 defenseSkill = (10+4)*5");
	checkEq(s->wraithIDs.get(0), w->id(), "the recorded id is the wraith's");

	// Model the live scene: GameScene.add would schedule the wraith.
	actors::Actor::add(w);
	level->mobs.add(s);
	actors::Actor::add(s);

	// Die on plain floor: ALLY alignment skips Mob::die's loot/hero tail.
	s->alignment = actors::Char::Alignment::ALLY;
	w->alignment = actors::Char::Alignment::ALLY;

	s->die();

	check(!w->isAlive(), "SpectralNecromancer::die kills its wraith");
	check(!level->mobs.contains(w), "the dead wraith leaves level.mobs");
	check(actors::Actor::findById(w->id()) == nullptr,
	      "the dead wraith leaves the scheduler");
	check(!s->isAlive(), "the spectral necromancer dies too");
	check(!level->mobs.contains(s),
	      "the spectral necromancer leaves level.mobs");
}

void testSpectralSave() {
	resetWorld();
	const auto s = spd::makeRef<mobs::SpectralNecromancer>();
	s->wraithIDs.add(7);
	s->wraithIDs.add(9);

	spd::Bundle bundle;
	s->storeInBundle(bundle);
	check(bundle.contains("wraith_ids"), "SpectralNecromancer writes wraith_ids");
	const std::vector<int> ids = bundle.getIntArray("wraith_ids");
	checkEq(static_cast<long long>(ids.size()), 2, "wraith_ids length");
	if (ids.size() == 2) {
		checkEq(ids[0], 7, "wraith_ids[0]");
		checkEq(ids[1], 9, "wraith_ids[1]");
	}

	const auto restored = spd::makeRef<mobs::SpectralNecromancer>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->wraithIDs.size(), 2, "wraith_ids round-trips");
	if (restored->wraithIDs.size() == 2) {
		checkEq(restored->wraithIDs.get(0), 7, "restored wraith_ids[0]");
		checkEq(restored->wraithIDs.get(1), 9, "restored wraith_ids[1]");
	}
}

// ---------------------------------------------------------------------------
// 9. Registry
// ---------------------------------------------------------------------------

void testRegistry() {
	resetWorld();

	// Force the TUs into the link: their registrations live there.
	const auto wraithProbe = spd::makeRef<mobs::Wraith>();
	const auto necroProbe = spd::makeRef<mobs::Necromancer>();
	const auto skeletonProbe = spd::makeRef<mobs::Necromancer::NecroSkeleton>();
	const auto spectralProbe = spd::makeRef<mobs::SpectralNecromancer>();
	(void)wraithProbe;
	(void)necroProbe;
	(void)skeletonProbe;
	(void)spectralProbe;

	const char* const names[] = {kWraithName, kNecromancerName,
	                             kNecroSkeletonName, kSpectralName};
	for (const char* const name : names) {
		spd::Bundlable* const raw = spd::newInstance(name);
		check(raw != nullptr, "the mob family name is registered");
		if (raw != nullptr) {
			check(std::strcmp(raw->javaClassName(), name) == 0,
			      "the registry built the expected class");
		}
	}

	// onZapComplete's Adrenaline anchor: the registry entry must exist even
	// though this TU never names the Adrenaline type.
	check(spd::newInstance(kAdrenalineName) != nullptr,
	      "Adrenaline is registered (kLinkAdrenaline anchor)");
}

// ---------------------------------------------------------------------------
// Fatal paths -- re-exec'd children only
// ---------------------------------------------------------------------------

void caseWraithSubclassRefusal() {
	resetWorld();
	openLevel();
	// Only Wraith itself can be constructed here: a TormentedSpirit class
	// argument still hits the Reflection.newInstance refusal.
	(void)mobs::Wraith::spawnAt(40, kTormentedSpiritName);
}

// A second summonMinion with a live skeleton teleports it through
// ScrollOfTeleportation.appear (a regular path since wave 75).
void testTeleportExistingSkeleton() {
	resetWorld();
	openLevel();
	const auto n = spd::makeRef<mobs::Necromancer>();
	n->pos = 40;
	n->summoning = true;
	n->summoningPos = 42;
	n->summonMinion();
	check(n->mySkeleton != nullptr, "first summon creates the skeleton");
	if (n->mySkeleton == nullptr) return;

	n->summoning = true;
	n->summoningPos = 43;
	n->summonMinion();
	checkEq(n->mySkeleton->pos, 43,
	        "a second summon teleports the existing skeleton");
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"wraith-subclass", caseWraithSubclassRefusal},
};

// -- re-exec plumbing (same shape as tests/mobs/test_warlock.cpp) ----------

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
		std::printf("  %-20s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testWraithDefaults();
	testWraithStats();
	testWraithSave();
	testWraithSpawn();
	testWraithSpawnNoClass();
	testNecromancerDefaults();
	testNecromancerLootChance();
	testNecromancerDrRoll();
	testSummonSkeleton();
	testHealAndAdrenaline();
	testParentDeathCleansSkeleton();
	testParentDeathResolvesStoredId();
	testNecromancerSave();
	testSpectralDefaults();
	testSpectralSummonAndDeath();
	testSpectralSave();
	testRegistry();
	testTeleportExistingSkeleton();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	g_failures += runParent(exe);

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
