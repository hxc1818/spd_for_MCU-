// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat.
//
// WHAT THIS PINS
//  1. Constructor defaults: HP == HT == 8, defenseSkill_ 2, maxLvl 5, the
//     untouched Mob defaults (EXP 1, no loot, lootChance 0), the sprite name
//     and ENEMY alignment.
//  2. damageRoll(): exactly one NormalIntRange(1,4) draw, always in [1,4],
//     deterministic under one seed.
//  3. attackSkill(nullptr) == 8 and drRoll()'s Java draw order: Char::drRoll()
//     first, then NormalIntRange(0,1), with nothing else consumed.
//  4. The dotted class name is registered, so Bundle can rebuild a Rat.
//  5. The rat_ally save key: written only for an ALLY, and it restores ALLY.
//  6. act() still delegates to Mob::act() (the Ratmogrify branch is guarded).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace watabou = spd::game::com::watabou::utils;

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
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto rat = spd::makeRef<mobs::Rat>();

	checkEq(rat->HP, 8, "Rat HP");
	checkEq(rat->HT, 8, "Rat HT");
	checkEq(rat->defenseSkill_, 2, "Rat defenseSkill field");
	checkEq(rat->maxLvl, 5, "Rat maxLvl");
	checkEq(rat->EXP, 1, "Rat EXP stays the Mob default");
	check(rat->loot == nullptr, "Rat loot stays null");
	check(rat->lootChance_ == 0.0f, "Rat lootChance stays 0");
	check(rat->spriteClass != nullptr &&
	          std::strcmp(rat->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "RatSprite") == 0,
	      "Rat spriteClass");
	check(rat->alignment == actors::Char::Alignment::ENEMY,
	      "Rat alignment ENEMY (Mob's constructor)");
	check(std::strcmp(rat->javaClassName(),
	                  "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                  "Rat") == 0,
	      "Rat javaClassName");
}

// ---------------------------------------------------------------------------
// 2. damageRoll
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const auto rat = spd::makeRef<mobs::Rat>();
	const int64_t seed = 0x5eed1234;
	constexpr int kDraws = 200;

	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) first.push_back(rat->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> second;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) second.push_back(rat->damageRoll());
	watabou::Random::popGenerator();

	bool inRange = true;
	for (const int32_t v : first) inRange = inRange && v >= 1 && v <= 4;
	check(inRange, "damageRoll stays in [1,4] over 200 draws");
	check(first == second, "damageRoll is deterministic under one seed");

	// Exactly one NormalIntRange(1,4) draw per call: the whole sequence
	// matches an explicit replay.
	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(1, 4));
	}
	watabou::Random::popGenerator();
	check(first == expected, "damageRoll is exactly NormalIntRange(1,4)");
}

// ---------------------------------------------------------------------------
// 3. attackSkill / drRoll
// ---------------------------------------------------------------------------

void testAttackSkillAndDrRoll() {
	resetWorld();
	const auto rat = spd::makeRef<mobs::Rat>();

	checkEq(rat->attackSkill(nullptr), 8, "Rat attackSkill(null)");

	const int64_t seed = 0x1234abcd;
	// Java evaluates `super.drRoll() + Random.NormalIntRange(0, 1)` left to
	// right; replay that explicitly, plus one following draw to pin that
	// Rat::drRoll consumes nothing else.
	watabou::Random::pushGenerator(seed);
	actors::Char& asChar = *rat;
	const int32_t base = asChar.actors::Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 1);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = rat->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	checkEq(got, base + extra,
	        "drRoll = Char::drRoll() then NormalIntRange(0,1)");
	checkEq(nextGot, nextExpected,
	        "drRoll consumes exactly the base and extra draws");
	check(got >= base, "drRoll is at least the Char base roll");
}

// ---------------------------------------------------------------------------
// 4. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force the Rat TU into this link: its static registration lives there,
	// and nothing else references a Rat symbol at link time. A static
	// library drops unreferenced TUs.
	const auto probe = spd::makeRef<mobs::Rat>();
	(void)probe;

	const char* const name =
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat";
	spd::Bundlable* const raw = spd::newInstance(name);
	check(raw != nullptr, "Rat is registered");
	if (raw == nullptr) return;

	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), name) == 0,
	      "registry built the Rat");
	auto* const rat = static_cast<mobs::Rat*>(asMob);
	rat->maxLvl = 42;

	// putBundlable writes __className; get() resolves it through the table.
	spd::Bundle parent;
	parent.putBundlable("mob", rat);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "Rat registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	checkEq(static_cast<mobs::Mob*>(raw2)->maxLvl, 42,
	        "Rat bundle field round-trips");
	checkEq(static_cast<mobs::Mob*>(raw2)->HT, 8, "Rat bundle HT");
}

// ---------------------------------------------------------------------------
// 5. rat_ally save key
// ---------------------------------------------------------------------------

void testRatAllySave() {
	// An ally rat writes the key, and a fresh rat restores as ALLY.
	{
		resetWorld();
		const auto rat = spd::makeRef<mobs::Rat>();
		rat->alignment = actors::Char::Alignment::ALLY;

		spd::Bundle bundle;
		rat->storeInBundle(bundle);
		check(bundle.contains("rat_ally"), "ally Rat writes rat_ally");
		check(bundle.getBoolean("rat_ally"), "rat_ally is true");

		const auto restored = spd::makeRef<mobs::Rat>();
		check(restored->alignment == actors::Char::Alignment::ENEMY,
		      "fresh Rat starts ENEMY");
		restored->restoreFromBundle(bundle);
		check(restored->alignment == actors::Char::Alignment::ALLY,
		      "rat_ally restores ALLY");
	}

	// A non-ally rat writes no key, and restore leaves the default alone.
	{
		resetWorld();
		const auto rat = spd::makeRef<mobs::Rat>();
		spd::Bundle bundle;
		rat->storeInBundle(bundle);
		check(!bundle.contains("rat_ally"),
		      "non-ally Rat writes no rat_ally");

		const auto restored = spd::makeRef<mobs::Rat>();
		restored->restoreFromBundle(bundle);
		check(restored->alignment == actors::Char::Alignment::ENEMY,
		      "non-ally restore stays ENEMY");
	}
}

// ---------------------------------------------------------------------------
// 6. act() delegates (the Ratmogrify branch is guarded)
// ---------------------------------------------------------------------------

void testActDelegatesToMob() {
	resetWorld();
	const auto level = spd::makeRef<testmobs::TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;

	const auto rat = spd::makeRef<mobs::Rat>();
	rat->pos = 27;
	rat->HP = 8;
	rat->HT = 8;
	rat->target = 28;
	rat->state = rat->WANDERING;

	check(rat->act(), "Rat::act returns Mob::act's result");
	checkEq(rat->pos, 28, "Rat::act walked one step");
}

}  // namespace

int main() {
	testDefaults();
	testDamageRoll();
	testAttackSkillAndDrRoll();
	testRegistryRoundTrip();
	testRatAllySave();
	testActDelegatesToMob();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
