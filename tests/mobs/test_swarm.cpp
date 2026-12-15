// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Swarm.
//
// WHAT THIS PINS (Swarm.java v4.0.3, 156 lines)
//  1. The instance initializer: HP = HT = 50, defenseSkill 5, EXP 3, maxLvl 9,
//     flying, lootChance 0.1667f, PotionOfHealing loot, SwarmSprite,
//     generation 0, ENEMY alignment.
//  2. The `generation` save key: Bundle round-trip, and EXP forced to 0 on
//     restore only when generation > 0.
//  3. damageRoll(): exactly NormalIntRange(1, 4).
//  4. attackSkill(): the constant 10.
//  5. defenseProc()'s split on a controlled TestLevel: the clone joins
//     Dungeon.level.mobs, lands on Random.element(neighbours) (the only RNG
//     draw), starts HUNTING, and the HP is shared. The two guards (HP <
//     damage + 2, no candidate cell) split nothing and draw no RNG.
//  6. split() carries Poison to the clone (Burning is guarded, see Swarm.h).
//  7. lootChance()'s 1/(6*(generation+1)) field and the SWARM_HP multiplier.
//  8. die() clears flying before delegating to Mob::die().
//  9. Registry round-trip of the dotted Java name.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Swarm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestLevel;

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
// held allies, no limited drops, the default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::LimitedDrops::reset();
	watabou::Random::resetGenerators();
}

const char* const kSwarmName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Swarm";
const char* const kPoisonName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";

// The open 9x9 level and the swarm at its centre; returns the level and leaves
// Dungeon.level installed.
spd::Ref<TestLevel> openLevel() {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

// The clone in level.mobs that is not `parent`.
mobs::Mob* findClone(const spd::Ref<TestLevel>& level,
                     const spd::Ref<mobs::Swarm>& parent) {
	for (const spd::Ref<mobs::Mob>& m : level->mobs) {
		if (m.get() != parent.get()) return m.get();
	}
	return nullptr;
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto swarm = spd::makeRef<mobs::Swarm>();

	checkEq(swarm->HP, 50, "Swarm HP");
	checkEq(swarm->HT, 50, "Swarm HT");
	checkEq(swarm->defenseSkill_, 5, "Swarm defenseSkill field");
	checkEq(swarm->EXP, 3, "Swarm EXP");
	checkEq(swarm->maxLvl, 9, "Swarm maxLvl");
	check(swarm->flying, "Swarm is flying");
	checkEq(swarm->generation, 0, "Swarm generation starts at 0");
	checkBits(swarm->lootChance_, bits(0.1667f), "Swarm lootChance 0.1667f");
	check(swarm->loot != nullptr &&
	          std::strcmp(swarm->loot,
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "potions.PotionOfHealing") == 0,
	      "Swarm loot is PotionOfHealing");
	check(swarm->spriteClass != nullptr &&
	          std::strcmp(swarm->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "SwarmSprite") == 0,
	      "Swarm spriteClass is SwarmSprite");
	check(swarm->alignment == actors::Char::Alignment::ENEMY,
	      "Swarm alignment ENEMY (Mob's constructor)");
	check(std::strcmp(swarm->javaClassName(), kSwarmName) == 0,
	      "Swarm javaClassName");
}

// ---------------------------------------------------------------------------
// 2. generation Bundle round-trip
// ---------------------------------------------------------------------------

void testGenerationBundle() {
	resetWorld();
	{
		const auto swarm = spd::makeRef<mobs::Swarm>();
		swarm->generation = 3;
		swarm->EXP = 7;

		spd::Bundle bundle;
		swarm->storeInBundle(bundle);
		check(bundle.contains("generation"), "Swarm writes generation");
		checkEq(bundle.getInt("generation"), 3, "generation value is 3");

		const auto restored = spd::makeRef<mobs::Swarm>();
		checkEq(restored->EXP, 3, "fresh Swarm has EXP 3");
		restored->restoreFromBundle(bundle);
		checkEq(restored->generation, 3, "generation round-trips");
		checkEq(restored->EXP, 0, "generation > 0 restores EXP 0");
	}
	{
		const auto swarm = spd::makeRef<mobs::Swarm>();
		spd::Bundle bundle;
		swarm->storeInBundle(bundle);

		const auto restored = spd::makeRef<mobs::Swarm>();
		restored->EXP = 4;  // distinguishable from both 3 and 0
		restored->restoreFromBundle(bundle);
		checkEq(restored->generation, 0, "generation 0 round-trips");
		checkEq(restored->EXP, 4, "generation 0 leaves EXP alone");
	}
}

// ---------------------------------------------------------------------------
// 3. damageRoll
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const auto swarm = spd::makeRef<mobs::Swarm>();
	const int64_t seed = 0x5eed1234;
	constexpr int kDraws = 200;

	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) first.push_back(swarm->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> second;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) second.push_back(swarm->damageRoll());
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
// 4. attackSkill
// ---------------------------------------------------------------------------

void testAttackSkill() {
	resetWorld();
	const auto swarm = spd::makeRef<mobs::Swarm>();
	checkEq(swarm->attackSkill(nullptr), 10, "Swarm attackSkill(null) = 10");
}

// ---------------------------------------------------------------------------
// 5. defenseProc split and its guards
// ---------------------------------------------------------------------------

void testDefenseProcSplits() {
	resetWorld();
	const auto level = openLevel();

	const auto swarm = spd::makeRef<mobs::Swarm>();
	swarm->pos = 4 + 4 * 9;  // 40, the centre of the 9x9 floor
	swarm->HP = 50;
	swarm->HT = 50;
	// A mob is on the level when defenseProc() runs; the split count below
	// counts the parent plus the clone.
	level->mobs.add(swarm);
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 0;

	// The single draw: Random.element(ArrayList) is Int(size).
	const int64_t seed = 0x5eed5a11;
	watabou::Random::pushGenerator(seed);
	const int32_t expectedIdx = watabou::Random::Int(4);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t returned = swarm->defenseProc(enemy.get(), 10);
	watabou::Random::popGenerator();

	checkEq(returned, 10, "defenseProc returns Char::defenseProc's damage");
	checkEq(static_cast<long long>(level->mobs.size()), 2,
	        "split registered a second mob on the level");

	mobs::Mob* const clone = findClone(level, swarm);
	check(clone != nullptr, "the split clone is on the level");
	if (clone != nullptr) {
		// Java's neighbours array order: pos+1, pos-1, pos+width, pos-width.
		const int32_t candidates[4] = {41, 39, 49, 31};
		checkEq(clone->pos, candidates[expectedIdx],
		        "clone.pos is Random.element(neighbours)");
		checkEq(clone->HP, 20, "clone HP = (HP - damage) / 2");
		checkEq(swarm->HP, 30, "parent HP -= clone HP");
		check(clone->state == clone->HUNTING, "clone starts HUNTING");
	}
}

void testDefenseProcGuards() {
	// HP < damage + 2: the split block is skipped, and no RNG is drawn.
	{
		resetWorld();
		const auto level = openLevel();
		const auto swarm = spd::makeRef<mobs::Swarm>();
		swarm->pos = 40;
		swarm->HP = 11;  // 11 >= 10 + 2 is false
		level->mobs.add(swarm);
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = 0;

		const int64_t seed = 0x1111;
		watabou::Random::pushGenerator(seed);
		swarm->defenseProc(enemy.get(), 10);
		const int32_t after = watabou::Random::Int(100);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		const int32_t expected = watabou::Random::Int(100);
		watabou::Random::popGenerator();

		checkEq(after, expected, "HP < damage+2 consumes no RNG");
		checkEq(static_cast<long long>(level->mobs.size()), 1,
		        "HP < damage+2 does not split");
		checkEq(swarm->HP, 11, "HP unchanged without a split");
	}

	// No free neighbouring cell: candidates is empty, so Random.element is
	// never called (the RNG stream is untouched).
	{
		resetWorld();
		const auto level = openLevel();
		const auto swarm = spd::makeRef<mobs::Swarm>();
		swarm->pos = 40;
		swarm->HP = 50;
		level->mobs.add(swarm);
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = 0;

		const int32_t blocked[4] = {41, 39, 49, 31};
		for (const int32_t n : blocked) {
			level->solid[static_cast<std::size_t>(n)] = 1;
		}

		const int64_t seed = 0x2222;
		watabou::Random::pushGenerator(seed);
		swarm->defenseProc(enemy.get(), 10);
		const int32_t after = watabou::Random::Int(100);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		const int32_t expected = watabou::Random::Int(100);
		watabou::Random::popGenerator();

		checkEq(after, expected, "no candidate cell consumes no RNG");
		checkEq(static_cast<long long>(level->mobs.size()), 1,
		        "no candidate cell does not split");
		checkEq(swarm->HP, 50, "HP unchanged with no candidate");
	}
}

// ---------------------------------------------------------------------------
// 6. split() carries Poison (Burning is guarded, see Swarm.h)
// ---------------------------------------------------------------------------

void testSplitCarriesPoison() {
	resetWorld();
	const auto level = openLevel();

	const auto swarm = spd::makeRef<mobs::Swarm>();
	swarm->pos = 40;
	swarm->HP = 50;
	swarm->HT = 50;
	buffs::Buff::affect<buffs::Poison>(swarm, kPoisonName)->set(3.0f);
	check(swarm->buff(kPoisonName) != nullptr, "swarm carries Poison");

	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 0;

	watabou::Random::pushGenerator(0x3333);
	swarm->defenseProc(enemy.get(), 10);
	watabou::Random::popGenerator();

	const mobs::Mob* const clone = findClone(level, swarm);
	check(clone != nullptr, "Poisoned swarm still splits");
	if (clone != nullptr) {
		check(clone->buff(kPoisonName) != nullptr,
		      "clone inherits Poison from split()");
	}
}

// ---------------------------------------------------------------------------
// 7. lootChance
// ---------------------------------------------------------------------------

void testLootChance() {
	resetWorld();
	const auto swarm = spd::makeRef<mobs::Swarm>();

	game::Dungeon::LimitedDrops::SWARM_HP.count = 0;
	checkBits(swarm->lootChance(), bits(1.0f / 6.0f),
	          "generation 0 lootChance = 1/6");
	checkBits(swarm->lootChance_, bits(1.0f / 6.0f),
	          "lootChance() writes the field");

	swarm->generation = 2;
	// The field is only written when lootChance() runs (Java has no setter on
	// generation). Java then computes 1/18f * 5f / 5f left to right, which
	// rounds one ulp above 1/18f: 0x3d638e3a, not 0x3d638e39. No reassociation.
	checkBits(swarm->lootChance(), 0x3d638e3a,
	          "no SWARM_HP drops keeps Java's left-to-right multiplier");
	checkBits(swarm->lootChance_, 0x3d638e39,
	          "generation 2 field = 1/(6*3)");

	swarm->generation = 0;
	game::Dungeon::LimitedDrops::SWARM_HP.count = 5;
	checkBits(swarm->lootChance(), bits(0.0f),
	          "five SWARM_HP drops exhaust the chance");
	game::Dungeon::LimitedDrops::SWARM_HP.count = 0;
}

// ---------------------------------------------------------------------------
// 8. die() clears flying (Swarm.java:76-80)
// ---------------------------------------------------------------------------

void testDieClearsFlying() {
	resetWorld();
	const auto level = openLevel();
	const auto swarm = spd::makeRef<mobs::Swarm>();
	// NEUTRAL skips Mob::die()'s ENEMY loot roll (which needs a hero).
	swarm->alignment = actors::Char::Alignment::NEUTRAL;
	level->mobs.add(swarm);  // destroy() removes it from Dungeon.level.mobs
	check(swarm->flying, "Swarm starts flying");
	swarm->die();
	check(!swarm->flying, "die() clears flying before Mob::die()");
}

// ---------------------------------------------------------------------------
// 9. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force the Swarm TU into this link: its static registration lives there.
	const auto probe = spd::makeRef<mobs::Swarm>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kSwarmName);
	check(raw != nullptr, "Swarm is registered");
	if (raw == nullptr) return;

	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), kSwarmName) == 0,
	      "registry built the Swarm");
	auto* const swarm = static_cast<mobs::Swarm*>(asMob);
	swarm->maxLvl = 42;
	swarm->generation = 2;

	// putBundlable writes __className; get() resolves it through the table.
	spd::Bundle parent;
	parent.putBundlable("mob", swarm);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "Swarm registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	auto* const restored = static_cast<mobs::Mob*>(raw2);
	checkEq(restored->maxLvl, 42, "Swarm bundle field round-trips");
	checkEq(restored->HT, 50, "Swarm bundle HT");
	checkEq(static_cast<mobs::Swarm*>(restored)->generation, 2,
	        "Swarm bundle generation");
	checkEq(restored->EXP, 0, "generation > 0 restores EXP 0 via registry");
}

}  // namespace

int main() {
	testDefaults();
	testGenerationBundle();
	testDamageRoll();
	testAttackSkill();
	testDefenseProcSplits();
	testDefenseProcGuards();
	testSplitCarriesPoison();
	testLootChance();
	testDieClearsFlying();
	testRegistryRoundTrip();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
