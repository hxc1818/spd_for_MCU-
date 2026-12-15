// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM100.
//
// WHAT THIS PINS (DM100.java v4.0.3, 130 lines)
//  1. The instance initializer (:44-58): HP = HT = 20, defenseSkill 8, EXP 6,
//     maxLvl 13, lootCategory SCROLL, lootChance 0.25f, DM100Sprite, ENEMY
//     alignment, ELECTRIC + INORGANIC properties and the dotted class name.
//  2. damageRoll(): exactly one NormalIntRange(2,8) draw per call, in range,
//     deterministic under one seed (:60-63).
//  3. attackSkill(nullptr) == 11 (:65-68).
//  4. drRoll(): Char::drRoll() FIRST, then NormalIntRange(0,4), with the
//     following draw pinned so nothing else is consumed (:70-73).
//  5. canAttack(): super.canAttack(enemy) OR the MAGIC_BOLT trajectory
//     reaching enemy.pos (:75-79). An adjacent enemy is attackable; a
//     non-adjacent one the bolt reaches is attackable even though
//     Mob::canAttack is false; a wall between them blocks it again.
//  6. doAttack() on an adjacent enemy delegates to Mob::doAttack: the enemy
//     takes melee damage, stays alive, and the mob spends attackDelay()
//     (:87-90).
//  7. doAttack() on a non-adjacent enemy the bolt reaches ZAPS (:92-127):
//     TIME_TO_ZAP is spent, NormalIntRange(3,10) is applied (hit is certain
//     against a zero-defense stand-in), and the LightningBolt source does not
//     change the plain HP subtraction. The exact damage is replayed from the
//     RNG stream.
//  8. doAttack() on a non-adjacent enemy the bolt CANNOT reach falls back to
//     Mob::doAttack's melee path (:87-90): melee damage still lands.
//  9. The dotted class name is registered, so Bundle can rebuild a DM100
//     through spd::newInstance.
//
// GUARDED TAILS (documented, not exercised): the SparkParticle/flash and miss
// status lines need CharSprite, the hero-killed tail needs Badges/Dungeon.fail/
// GLog, and the final sprite.zap branch needs CharSprite -- all unreachable
// with the headless null sprite / a surviving stand-in.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM100.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace items = game::items;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;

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

// The open 8x8 level, installed as Dungeon.level (same helper shape as
// tests/mobs/test_rat.cpp and test_mob_fatal.cpp).
spd::Ref<testmobs::TestLevel> openLevel() {
	resetWorld();
	const auto level = spd::makeRef<testmobs::TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;
	return level;
}

const char* const kDm100Name =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM100";

// ---------------------------------------------------------------------------
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM100>();

	checkEq(dm->HP, 20, "DM100 HP");
	checkEq(dm->HT, 20, "DM100 HT");
	checkEq(dm->defenseSkill_, 8, "DM100 defenseSkill field");
	checkEq(dm->EXP, 6, "DM100 EXP");
	checkEq(dm->maxLvl, 13, "DM100 maxLvl");
	check(dm->loot == nullptr, "DM100 loot stays null");
	check(dm->lootCategory.has_value() &&
	          *dm->lootCategory == items::Generator::Category::SCROLL,
	      "DM100 lootCategory is SCROLL");
	check(dm->lootChance_ == 0.25f, "DM100 lootChance is 0.25f");
	check(dm->spriteClass != nullptr &&
	          std::strcmp(dm->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "DM100Sprite") == 0,
	      "DM100 spriteClass is DM100Sprite");
	check(dm->alignment == actors::Char::Alignment::ENEMY,
	      "DM100 alignment ENEMY (Mob's constructor)");
	check(actors::Char::hasProp(dm.get(), actors::Char::Property::ELECTRIC),
	      "DM100 has the ELECTRIC property");
	check(actors::Char::hasProp(dm.get(), actors::Char::Property::INORGANIC),
	      "DM100 has the INORGANIC property");
	check(std::strcmp(dm->javaClassName(), kDm100Name) == 0,
	      "DM100 javaClassName");
}

// ---------------------------------------------------------------------------
// 2. damageRoll: exactly NormalIntRange(2,8)
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM100>();
	const int64_t seed = 0x5eedd100;
	constexpr int kDraws = 200;

	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) first.push_back(dm->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> second;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) second.push_back(dm->damageRoll());
	watabou::Random::popGenerator();

	bool inRange = true;
	for (const int32_t v : first) inRange = inRange && v >= 2 && v <= 8;
	check(inRange, "damageRoll stays in [2,8] over 200 draws");
	check(first == second, "damageRoll is deterministic under one seed");

	// Exactly one NormalIntRange(2,8) draw per call: the whole sequence
	// matches an explicit replay.
	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(2, 8));
	}
	watabou::Random::popGenerator();
	check(first == expected, "damageRoll is exactly NormalIntRange(2,8)");
}

// ---------------------------------------------------------------------------
// 3-4. attackSkill and drRoll draw order
// ---------------------------------------------------------------------------

void testAttackSkillAndDrRoll() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM100>();

	checkEq(dm->attackSkill(nullptr), 11, "DM100 attackSkill(null)");

	const int64_t seed = 0x0d100d10;
	// Java evaluates `super.drRoll() + Random.NormalIntRange(0, 4)` left to
	// right. Char::drRoll() itself always consumes two draws (Barkskin's empty
	// range), so the qualified replay is the only faithful order.
	watabou::Random::pushGenerator(seed);
	const int32_t base = dm->Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 4);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = dm->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	checkEq(got, base + extra,
	        "drRoll = Char::drRoll() then NormalIntRange(0,4)");
	checkEq(nextGot, nextExpected,
	        "drRoll consumes exactly the base and extra draws");
	check(got >= base, "drRoll is at least the Char base roll");
}

// ---------------------------------------------------------------------------
// 5. canAttack: melee OR the MAGIC_BOLT reaching the enemy
// ---------------------------------------------------------------------------

void testCanAttack() {
	const auto level = openLevel();
	const auto dm = spd::makeRef<mobs::DM100>();
	dm->pos = 27;  // (3,3) on the 8x8 floor
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 28;
	actors::Actor::add(enemy);

	check(dm->canAttack(enemy.get()), "adjacent enemy is attackable");
	check(dm->canAttack(enemy.get()) == dm->Mob::canAttack(enemy.get()),
	      "adjacent canAttack agrees with Mob::canAttack");

	// Non-adjacent: no melee reach and no ChampionEnemy extra reach, so
	// Mob::canAttack is false -- but the bolt reaches (STOP_CHARS collides on
	// the enemy itself).
	enemy->pos = 30;  // (6,3), three cells away on the same row
	check(!dm->Mob::canAttack(enemy.get()),
	      "Mob::canAttack is false for a plain non-adjacent enemy");
	check(dm->canAttack(enemy.get()),
	      "non-adjacent enemy the MAGIC_BOLT reaches is attackable");

	// A wall short of the enemy collides with the previous cell, so the bolt
	// no longer reaches enemy.pos.
	level->map[static_cast<size_t>(28)] = game::levels::Terrain::WALL;
	level->buildFlagMaps();
	check(!dm->canAttack(enemy.get()),
	      "a wall between DM100 and the enemy blocks the bolt");

	// Restore the floor and put another char in the way: STOP_CHARS collides
	// on it first.
	level->map[static_cast<size_t>(28)] = game::levels::Terrain::EMPTY;
	level->buildFlagMaps();
	const auto blocker = spd::makeRef<TestEnemy>();
	blocker->pos = 29;
	actors::Actor::add(blocker);
	check(!dm->canAttack(enemy.get()),
	      "a char in the way blocks the bolt");
}

// ---------------------------------------------------------------------------
// 6. doAttack on an adjacent enemy: Mob::doAttack's melee path
// ---------------------------------------------------------------------------

void testDoAttackAdjacent() {
	openLevel();
	const auto dm = spd::makeRef<mobs::DM100>();
	dm->pos = 27;
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 28;
	// High enough that the 2..8 melee hit cannot kill it: a death would walk
	// into the unported Dungeon.fail/GLog tail.
	enemy->HP = 100;
	enemy->HT = 100;

	watabou::Random::pushGenerator(0x5eeda77a);
	const bool returned = dm->doAttack(enemy.get());
	watabou::Random::popGenerator();

	check(returned, "adjacent doAttack returns Mob::doAttack's true");
	check(enemy->isAlive(), "adjacent enemy survives the melee hit");
	check(enemy->HP >= 92 && enemy->HP <= 98,
	      "adjacent enemy lost NormalIntRange(2,8) melee HP");
	check(dm->cooldown() == 1.0f,
	      "doAttack spends attackDelay() (1f with no Adrenaline)");
}

// ---------------------------------------------------------------------------
// 7. doAttack on a non-adjacent enemy the bolt reaches: the zap branch
// ---------------------------------------------------------------------------

void testDoAttackZap() {
	openLevel();
	const auto dm = spd::makeRef<mobs::DM100>();
	dm->pos = 27;
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 30;  // three cells away, same row: the bolt reaches
	enemy->HP = 100;
	enemy->HT = 100;
	actors::Actor::add(enemy);

	// Replay the zap's RNG consumption exactly: hit() (accuracy and evasion
	// rolls; a zero-defense stand-in is always hit) then NormalIntRange(3,10).
	const int64_t seed = 0x5eed2a9b;
	watabou::Random::pushGenerator(seed);
	const bool expectedHit = actors::Char::hit(dm.get(), enemy.get(), true);
	const int32_t expectedDmg = watabou::Random::NormalIntRange(3, 10);
	watabou::Random::popGenerator();

	check(expectedHit, "the zero-defense stand-in is always hit");

	watabou::Random::pushGenerator(seed);
	const bool returned = dm->doAttack(enemy.get());
	watabou::Random::popGenerator();

	check(returned, "zap doAttack returns true (headless final branch)");
	check(expectedDmg >= 3 && expectedDmg <= 10,
	      "the zap damage draw is in [3,10]");
	checkEq(100 - enemy->HP, expectedDmg,
	        "zap applies exactly the NormalIntRange(3,10) draw");
	check(enemy->isAlive(), "high-HP enemy survives the zap");
	check(dm->cooldown() == 1.0f, "zap spends TIME_TO_ZAP (1f)");
}

// ---------------------------------------------------------------------------
// 8. doAttack on a non-adjacent enemy the bolt cannot reach: melee fallback
// ---------------------------------------------------------------------------

void testDoAttackBlockedBolt() {
	const auto level = openLevel();
	const auto dm = spd::makeRef<mobs::DM100>();
	dm->pos = 27;
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 30;
	enemy->HP = 100;
	enemy->HT = 100;
	actors::Actor::add(enemy);

	level->map[static_cast<size_t>(28)] = game::levels::Terrain::WALL;
	level->buildFlagMaps();
	check(!dm->canAttack(enemy.get()), "the wall blocks the bolt");

	watabou::Random::pushGenerator(0x5eedb10c);
	const bool returned = dm->doAttack(enemy.get());
	watabou::Random::popGenerator();

	check(returned, "blocked bolt falls back to Mob::doAttack (true)");
	check(enemy->isAlive(), "melee hit leaves the high-HP enemy alive");
	// TestEnemy's drRoll is Char's NormalIntRange(0,0) == 0, so the melee loss
	// is exactly NormalIntRange(2,8).
	check(enemy->HP >= 92 && enemy->HP <= 98,
	      "melee fallback deals NormalIntRange(2,8)");
	check(dm->cooldown() == 1.0f,
	      "melee fallback spends attackDelay() (1f with no Adrenaline)");
}

// ---------------------------------------------------------------------------
// 9. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force the DM100 TU into this link: its static registration lives there,
	// and nothing else references a DM100 symbol at link time. A static
	// library drops unreferenced TUs.
	const auto probe = spd::makeRef<mobs::DM100>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kDm100Name);
	check(raw != nullptr, "DM100 is registered");
	if (raw == nullptr) return;

	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), kDm100Name) == 0,
	      "registry built the DM100");
	auto* const dm = static_cast<mobs::DM100*>(asMob);
	dm->maxLvl = 42;

	// putBundlable writes __className; get() resolves it through the table.
	spd::Bundle parent;
	parent.putBundlable("mob", dm);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "DM100 registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	checkEq(static_cast<mobs::Mob*>(raw2)->maxLvl, 42,
	        "DM100 bundle field round-trips");
	checkEq(static_cast<mobs::Mob*>(raw2)->HT, 20, "DM100 bundle HT");
}

}  // namespace

int main() {
	testDefaults();
	testDamageRoll();
	testAttackSkillAndDrRoll();
	testCanAttack();
	testDoAttackAdjacent();
	testDoAttackZap();
	testDoAttackBlockedBolt();
	testRegistryRoundTrip();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
