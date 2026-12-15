// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Albino.
//
// WHAT THIS PINS (Albino.java v4.0.3, 52 lines)
//  1. The instance initializer (:33-41): HP == HT == 12, EXP 2, lootChance 1,
//     MysteryMeat loot, AlbinoSprite, ENEMY alignment -- plus the Rat values
//     it inherits untouched (defenseSkill 2, maxLvl 5).
//  2. attackProc()'s RNG draw order (:43-51) with an explicit seed replay:
//     super first, then Int(2), and only for a 0 roll with damage > 0 the
//     NormalFloat(2,3) argument and Bleeding.set()'s own NormalFloat(l/2,l).
//  3. damage == 0 consumes nothing beyond super (Java's && short-circuits)
//     and applies no Bleeding.
//  4. Bleeding is applied exactly when the Int(2) draw is 0, over several
//     seeds, and its level is set()'s rolled value.
//  5. Registry round-trip through the dotted Java name and javaClassName().
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "MobFixture.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Albino.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace buffs = actors::buffs;
namespace watabou = spd::game::com::watabou::utils;

const char* const kAlbinoName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Albino";
const char* const kBleedingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kMysteryMeat =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat";
const char* const kAlbinoSprite =
	"com.shatteredpixel.shatteredpixeldungeon.sprites.AlbinoSprite";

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
// held allies, the default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	watabou::Random::resetGenerators();
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults (the Java instance initializer)
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto albino = spd::makeRef<mobs::Albino>();

	checkEq(albino->HP, 12, "Albino HP = 12");
	checkEq(albino->HT, 12, "Albino HT = 12");
	checkEq(albino->EXP, 2, "Albino EXP = 2");
	checkBits(albino->lootChance_, bits(1.0f), "Albino lootChance field = 1");
	checkBits(albino->lootChance(), bits(1.0f),
	          "Albino lootChance() = 1 without a hero");
	check(albino->loot != nullptr &&
	          std::strcmp(albino->loot, kMysteryMeat) == 0,
	      "Albino loot is MysteryMeat (dotted Java name)");
	check(albino->spriteClass != nullptr &&
	          std::strcmp(albino->spriteClass, kAlbinoSprite) == 0,
	      "Albino spriteClass is AlbinoSprite");
	check(albino->alignment == actors::Char::Alignment::ENEMY,
	      "Albino alignment = ENEMY");

	// Inherited from Rat, untouched by Albino's initializer.
	checkEq(albino->defenseSkill_, 2, "inherited Rat defenseSkill = 2");
	checkEq(albino->maxLvl, 5, "inherited Rat maxLvl = 5");

	check(std::strcmp(albino->javaClassName(), kAlbinoName) == 0,
	      "Albino javaClassName");
}

// ---------------------------------------------------------------------------
// 2. attackProc draw order
// ---------------------------------------------------------------------------

void checkAttackProcCase(int64_t seed, int32_t damage, bool wantBleed) {
	const auto albino = spd::makeRef<mobs::Albino>();
	const auto enemy = spd::makeRef<testmobs::TestEnemy>();

	// Replay Java's draws: super.attackProc (no RNG without a champion buff),
	// then Int(2); on 0, NormalFloat(2,3) for the set() argument and
	// NormalFloat(l/2,l) inside Bleeding.set().
	watabou::Random::pushGenerator(seed);
	const bool expectBleed = watabou::Random::Int(2) == 0;
	float innerLevel = 0.0f;
	if (expectBleed) {
		const float level = watabou::Random::NormalFloat(2, 3);
		innerLevel = watabou::Random::NormalFloat(level / 2.0f, level);
	}
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 1000);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = albino->attackProc(enemy.get(), damage);
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 1000);
	watabou::Random::popGenerator();

	checkEq(got, damage, "attackProc returns the incoming damage");
	checkEq(nextGot, nextExpected,
	        "attackProc draw order: Int(2), then the Bleeding draws");
	check(expectBleed == wantBleed, "seed hits the wanted Int(2) branch");

	const spd::Ref<buffs::Buff> applied = enemy->buff(kBleedingName);
	check((applied != nullptr) == expectBleed,
	      "Bleeding applied exactly when Int(2) == 0");
	if (expectBleed && applied != nullptr) {
		const auto bleeding =
			std::static_pointer_cast<buffs::Bleeding>(applied);
		checkBits(bleeding->level(), bits(innerLevel),
		          "Bleeding level is set()'s NormalFloat(l/2,l)");
	}
}

void testAttackProcDrawOrder() {
	resetWorld();

	// Pick the first seed in a range for each Int(2) outcome, so the replay
	// does not depend on one hard-coded seed's luck.
	const int64_t baseSeed = 0x5eeda1b0;
	int64_t bleedSeed = -1;
	int64_t noBleedSeed = -1;
	for (int64_t seed = baseSeed; seed < baseSeed + 64; seed++) {
		watabou::Random::pushGenerator(seed);
		const int32_t roll = watabou::Random::Int(2);
		watabou::Random::popGenerator();
		if (roll == 0 && bleedSeed < 0) bleedSeed = seed;
		if (roll != 0 && noBleedSeed < 0) noBleedSeed = seed;
	}
	check(bleedSeed >= 0, "found a seed with Int(2) == 0");
	check(noBleedSeed >= 0, "found a seed with Int(2) != 0");
	if (bleedSeed >= 0) checkAttackProcCase(bleedSeed, 5, true);
	if (noBleedSeed >= 0) checkAttackProcCase(noBleedSeed, 5, false);
}

// ---------------------------------------------------------------------------
// 3. damage == 0 draws nothing extra
// ---------------------------------------------------------------------------

void testNoDrawsAtZeroDamage() {
	resetWorld();
	const auto albino = spd::makeRef<mobs::Albino>();
	const int64_t seed = 0x0badf00d;

	const int32_t damages[] = {0, -3};
	for (const int32_t damage : damages) {
		const auto enemy = spd::makeRef<testmobs::TestEnemy>();

		watabou::Random::pushGenerator(seed);
		const int32_t nextExpected =
			watabou::Random::NormalIntRange(0, 1000);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		const int32_t got = albino->attackProc(enemy.get(), damage);
		const int32_t nextGot = watabou::Random::NormalIntRange(0, 1000);
		watabou::Random::popGenerator();

		checkEq(got, damage, "attackProc returns non-positive damage");
		checkEq(nextGot, nextExpected,
		        "damage <= 0 consumes no Int(2) (Java && short-circuits)");
		check(enemy->buff(kBleedingName) == nullptr,
		      "damage <= 0 applies no Bleeding");
	}
}

// ---------------------------------------------------------------------------
// 4. Bleeding tracks the Int(2) draw across seeds
// ---------------------------------------------------------------------------

void testBleedingAcrossSeeds() {
	int bleeds = 0;
	int noBleeds = 0;
	for (int64_t seed = 0; seed < 16; seed++) {
		resetWorld();
		const auto albino = spd::makeRef<mobs::Albino>();
		const auto enemy = spd::makeRef<testmobs::TestEnemy>();

		watabou::Random::pushGenerator(seed);
		const bool expect = watabou::Random::Int(2) == 0;
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		albino->attackProc(enemy.get(), 4);
		watabou::Random::popGenerator();

		check((enemy->buff(kBleedingName) != nullptr) == expect,
		      "Bleeding presence matches Int(2) == 0 for every seed");
		if (expect) {
			++bleeds;
		} else {
			++noBleeds;
		}
	}
	check(bleeds > 0 && noBleeds > 0,
	      "the seed range covers both Int(2) branches");
}

// ---------------------------------------------------------------------------
// 5. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();

	// Force the Albino TU into this link: its static registration lives there.
	const auto probe = spd::makeRef<mobs::Albino>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kAlbinoName);
	check(raw != nullptr, "Albino is registered");
	if (raw == nullptr) return;

	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), kAlbinoName) == 0,
	      "registry built the Albino");
	auto* const albino = static_cast<mobs::Albino*>(asMob);
	albino->maxLvl = 42;

	spd::Bundle parent;
	parent.putBundlable("mob", albino);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "Albino registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	auto* const restored = static_cast<mobs::Mob*>(raw2);
	checkEq(restored->maxLvl, 42, "Albino bundle maxLvl round-trips");
	checkEq(restored->HT, 12, "restored Albino HT = 12");
	check(std::strcmp(restored->javaClassName(), kAlbinoName) == 0,
	      "restored Albino javaClassName");
}

}  // namespace

int main() {
	testDefaults();
	testAttackProcDrawOrder();
	testNoDrawsAtZeroDamage();
	testBleedingAcrossSeeds();
	testRegistryRoundTrip();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
