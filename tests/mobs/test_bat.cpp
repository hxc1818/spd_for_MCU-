// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bat.
//
// WHAT THIS PINS (Bat.java v4.0.3, 96 lines)
//  1. The instance initializer (:35-49): HP == HT == 30, defenseSkill 15,
//     baseSpeed 2, EXP 7, maxLvl 15, flying, lootChance 0.1667f,
//     PotionOfHealing loot, BatSprite, ENEMY alignment.
//  2. speed(): Char::speed() multiplies baseSpeed, so Bat is 2x a plain Mob
//     under the same (empty) world state.
//  3. damageRoll(): exactly NormalIntRange(5, 18) -- in range, deterministic
//     under one seed, and replayed draw for draw.
//  4. attackSkill(): the constant 16.
//  5. drRoll(): super.drRoll() FIRST, then NormalIntRange(0, 4) -- replayed in
//     that explicit order, and shown to differ from the reversed order.
//  6. attackProc() (:73-83): super first (damage unchanged with no champion
//     buff), then reg = min(damage - 4, HT - HP); HP grows by reg only when
//     positive, never past HT, and the call consumes no RNG.
//  7. lootChance() (:86-88): the BAT_HP multiplier is (7 - count) / 7 applied
//     AFTER the division (count 2 is the 1-ulp case that distinguishes it from
//     loot * (7 - count) / 7), and it does not mutate lootChance_.
//  8. die() clears flying before delegating to Mob::die() (:67-70).
//  9. Registry round-trip of the dotted Java name.
//
// FATAL PATHS, NOT RUN IN-PROCESS
//   * attackProc()'s sprite.showStatusWithIcon (:79) only refuses when a
//     CharSprite exists; the sprite package is unported, so `sprite` is always
//     null here and the guard is a documented loud refusal in Bat.cpp.
//   * createLoot() (:91-94) increments BAT_HP and then reaches
//     Mob::createLoot()'s exotic-potion refusal for PotionOfHealing, which
//     aborts the process. The counter cannot be observed after an abort, so it
//     is documented here instead of being run.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Bat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::MobTestMob;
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

const char* const kBatName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bat";

// The open 9x9 level; returns it and leaves Dungeon.level installed.
spd::Ref<TestLevel> openLevel() {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults (the Java instance initializer)
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto bat = spd::makeRef<mobs::Bat>();

	checkEq(bat->HP, 30, "Bat HP = 30");
	checkEq(bat->HT, 30, "Bat HT = 30");
	checkEq(bat->defenseSkill_, 15, "Bat defenseSkill = 15");
	checkBits(bat->baseSpeed, bits(2.0f), "Bat baseSpeed = 2f");
	checkEq(bat->EXP, 7, "Bat EXP = 7");
	checkEq(bat->maxLvl, 15, "Bat maxLvl = 15");
	check(bat->flying, "Bat is flying");
	checkBits(bat->lootChance_, bits(0.1667f), "Bat lootChance = 0.1667f");
	check(bat->loot != nullptr &&
	          std::strcmp(bat->loot,
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "potions.PotionOfHealing") == 0,
	      "Bat loot is PotionOfHealing");
	check(bat->spriteClass != nullptr &&
	          std::strcmp(bat->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "BatSprite") == 0,
	      "Bat spriteClass is BatSprite");
	check(bat->alignment == actors::Char::Alignment::ENEMY,
	      "Bat alignment ENEMY (Mob's constructor)");
	check(std::strcmp(bat->javaClassName(), kBatName) == 0,
	      "Bat javaClassName");
}

// ---------------------------------------------------------------------------
// 2. Speed
// ---------------------------------------------------------------------------

void testSpeed() {
	resetWorld();
	const auto bat = spd::makeRef<mobs::Bat>();
	const auto plain = spd::makeRef<MobTestMob>();

	// Same world state (no buffs, no hero), so the only difference is
	// baseSpeed: Char::speed() starts at baseSpeed.
	checkBits(plain->speed(), bits(1.0f), "plain Mob speed = 1");
	checkBits(bat->speed(), bits(2.0f), "Bat speed = 2");
	checkBits(bat->speed(), bits(plain->speed() * bat->baseSpeed),
	          "Bat speed = plain speed * baseSpeed");
}

// ---------------------------------------------------------------------------
// 3. damageRoll
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const auto bat = spd::makeRef<mobs::Bat>();
	const int64_t seed = 0x5eedba7;
	constexpr int kDraws = 200;

	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) first.push_back(bat->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> second;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) second.push_back(bat->damageRoll());
	watabou::Random::popGenerator();

	bool inRange = true;
	for (const int32_t v : first) inRange = inRange && v >= 5 && v <= 18;
	check(inRange, "damageRoll stays in [5,18] over 200 draws");
	check(first == second, "damageRoll is deterministic under one seed");

	// Exactly one NormalIntRange(5,18) draw per call.
	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(5, 18));
	}
	watabou::Random::popGenerator();
	check(first == expected, "damageRoll is exactly NormalIntRange(5,18)");
}

// ---------------------------------------------------------------------------
// 4. attackSkill
// ---------------------------------------------------------------------------

void testAttackSkill() {
	resetWorld();
	const auto bat = spd::makeRef<mobs::Bat>();
	checkEq(bat->attackSkill(nullptr), 16, "Bat attackSkill(null) = 16");
}

// ---------------------------------------------------------------------------
// 5. drRoll draw order
// ---------------------------------------------------------------------------

void testDrRollOrder() {
	resetWorld();
	const auto bat = spd::makeRef<mobs::Bat>();
	const auto plain = spd::makeRef<MobTestMob>();

	int orderPinned = 0;
	for (long long seed = 0; seed < 8; seed++) {
		// Replay the Java expression left to right: super.drRoll() consumes
		// its draws first, then NormalIntRange(0, 4) consumes two more.
		watabou::Random::pushGenerator(seed);
		const int32_t base = plain->drRoll();  // Char::drRoll()
		const int32_t extra = watabou::Random::NormalIntRange(0, 4);
		watabou::Random::popGenerator();
		const int32_t expected = base + extra;

		watabou::Random::pushGenerator(seed);
		const int32_t got = bat->drRoll();
		watabou::Random::popGenerator();
		checkEq(got, expected,
		        "drRoll = base drRoll first, then NormalIntRange(0,4)");

		// The reversed order must NOT produce the same sum (for at least one
		// seed), otherwise the check above would pass either way.
		watabou::Random::pushGenerator(seed);
		const int32_t extraFirst = watabou::Random::NormalIntRange(0, 4);
		const int32_t baseSecond = plain->drRoll();
		watabou::Random::popGenerator();
		if (extraFirst + baseSecond != expected) ++orderPinned;
	}
	check(orderPinned > 0, "drRoll order is distinguishable from reversed");
}

// ---------------------------------------------------------------------------
// 6. attackProc healing (:73-83)
// ---------------------------------------------------------------------------

void testAttackProcHealing() {
	struct Case {
		int32_t hp;
		int32_t ht;
		int32_t damage;
		int32_t wantHp;
		const char* what;
	};
	const Case cases[] = {
		{30, 30, 10, 30, "full HP heals nothing (HT - HP = 0)"},
		{20, 30, 10, 26, "heals damage - 4"},
		{28, 30, 10, 30, "heals only up to max HP"},
		{20, 30, 5, 21, "5 damage heals 1"},
		{20, 30, 4, 20, "4 damage heals nothing (reg == 0)"},
		{20, 30, 3, 20, "3 damage heals nothing (reg < 0)"},
		{20, 30, 0, 20, "0 damage heals nothing"},
		{10, 30, 18, 24, "18 damage heals 14"},
		{29, 30, 18, 30, "max-HP cap wins over damage - 4"},
	};

	for (const Case& c : cases) {
		resetWorld();
		const auto bat = spd::makeRef<mobs::Bat>();
		bat->HP = c.hp;
		bat->HT = c.ht;
		const auto enemy = spd::makeRef<TestEnemy>();

		const int32_t got = bat->attackProc(enemy.get(), c.damage);
		checkEq(got, c.damage, "attackProc returns the incoming damage");
		checkEq(bat->HP, c.wantHp, c.what);
	}
}

void testAttackProcConsumesNoRng() {
	resetWorld();
	const auto bat = spd::makeRef<mobs::Bat>();
	bat->HP = 20;
	bat->HT = 30;
	const auto enemy = spd::makeRef<TestEnemy>();
	const int64_t seed = 0x0ba7f00d;

	watabou::Random::pushGenerator(seed);
	bat->attackProc(enemy.get(), 10);
	const int32_t after = watabou::Random::NormalIntRange(0, 1000);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t control = watabou::Random::NormalIntRange(0, 1000);
	watabou::Random::popGenerator();

	checkEq(after, control, "attackProc consumes no RNG draws");
	checkEq(bat->HP, 26, "the no-RNG run still healed 6");
}

// ---------------------------------------------------------------------------
// 7. lootChance (:86-88)
// ---------------------------------------------------------------------------

void testLootChance() {
	resetWorld();
	const auto bat = spd::makeRef<mobs::Bat>();
	int& count = game::Dungeon::LimitedDrops::BAT_HP.count;

	count = 0;
	checkBits(bat->lootChance(), 0x3E2AB368,
	          "no BAT_HP drops leaves 0.1667f");

	// 0.1667f * ((7f - 2f) / 7f) rounds one ulp above the reassociated
	// 0.1667f * (7f - 2f) / 7f, so this pins Java's parentheses.
	count = 2;
	checkBits(bat->lootChance(), 0x3DF3DBBA,
	          "count 2 uses (7 - count) / 7 before multiplying");
	check(bits(0.1667f * (7.0f - 2.0f) / 7.0f) == 0x3DF3DBB9,
	      "the reassociated form really is a different float");

	count = 7;
	checkBits(bat->lootChance(), bits(0.0f),
	          "seven BAT_HP drops exhaust the chance");

	// lootChance() never writes the field (unlike Swarm).
	count = 3;
	checkBits(bat->lootChance_, bits(0.1667f),
	          "lootChance() leaves the lootChance field alone");

	count = 0;
}

// ---------------------------------------------------------------------------
// 8. die() clears flying (:67-70)
// ---------------------------------------------------------------------------

void testDieClearsFlying() {
	resetWorld();
	const auto level = openLevel();
	const auto bat = spd::makeRef<mobs::Bat>();
	// NEUTRAL skips Mob::die()'s ENEMY loot roll (which needs a hero).
	bat->alignment = actors::Char::Alignment::NEUTRAL;
	level->mobs.add(bat);  // destroy() removes it from Dungeon.level.mobs
	check(bat->flying, "Bat starts flying");
	bat->die();
	check(!bat->flying, "die() clears flying before Mob::die()");
}

// ---------------------------------------------------------------------------
// 9. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force the Bat TU into this link: its static registration lives there.
	const auto probe = spd::makeRef<mobs::Bat>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kBatName);
	check(raw != nullptr, "Bat is registered");
	if (raw == nullptr) return;

	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), kBatName) == 0,
	      "registry built the Bat");
	auto* const bat = static_cast<mobs::Bat*>(asMob);
	bat->maxLvl = 42;

	// putBundlable writes __className; get() resolves it through the table.
	spd::Bundle parent;
	parent.putBundlable("mob", bat);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "Bat registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	auto* const restored = static_cast<mobs::Mob*>(raw2);
	checkEq(restored->maxLvl, 42, "Bat bundle maxLvl round-trips");
	checkEq(restored->HT, 30, "restored Bat HT = 30");
	check(restored->flying, "restored Bat is flying");
	checkBits(restored->baseSpeed, bits(2.0f), "restored Bat baseSpeed = 2");
}

}  // namespace

int main() {
	testDefaults();
	testSpeed();
	testDamageRoll();
	testAttackSkill();
	testDrRollOrder();
	testAttackProcHealing();
	testAttackProcConsumesNoRng();
	testLootChance();
	testDieClearsFlying();
	testRegistryRoundTrip();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
