// Unit tests for Mob's death and loot paths (Mob.java:1022-1166) and the
// Hero damage/death dispatch they interact with.
//
// WHAT THIS PINS
//  1. die() on a 0-HP mob: Char::destroy sets HP 0, the mob leaves level.mobs
//     and the scheduler, and a SECOND die() call is a no-op (Java's remove
//     operations are idempotent and the ALLY path has no loot roll).
//  2. die() with a hero present: the hero-FOV check passes and the mob still
//     leaves the level.
//  3. Lethal damage drives the virtual die(): HP clamps to 0, the mob is
//     removed, and an ENEMY mob's loot roll runs (createLoot once when
//     lootChance > 0). The hero is dead there, so destroy()'s live-hero EXP
//     tail is skipped (Java returns early) and hero.exp stays 0.
//  4. rollToDropLoot()'s RNG contract under a seeded Random: exactly one
//     Random.Float() is drawn, createLoot() runs iff the draw < lootChance(),
//     and the level gate (hero.lvl > maxLvl + 2) draws nothing. The boundary
//     lvl == maxLvl + 2 still rolls. A loot-table stub overrides Java's
//     virtual lootChance()/createLoot(); createLoot() returns null so the
//     Heap drop is never reached.
//  5. createLoot()'s Class and Generator.Category forms, replaying the exact
//     Java RNG stream (category chances draw, then Gold.random()).
//  6. Hero::damage: non-lethal damage reduces HP and leaves the hero alive;
//     lethal damage drives the virtual Hero::die() with HP already 0.
//
// The EXP *award* is pinned elsewhere: Mob::destroy() grants it only for an
// ENEMY mob with a live hero, so this suite keeps its ENEMY cases on a dead
// hero (hero.exp asserted unchanged) and the live-hero kill lives in
// tests/actors/test_wave54_mob_lifecycle.cpp. An ALLY mob exercises die()
// without entering that tail.
//
// Hero::die itself ends in reallyDie(), which is ported but dereferences
// Dungeon.level (a bare die() with no level aborts with an NPE), so it is
// covered as a fatal case in tests/hero/test_hero_fatal.cpp. The probe here
// pins only the lethal-damage dispatch into it.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "MobFixture.h"
#include "TestLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace hero = actors::hero;
namespace items = game::items;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::MobTestMob;

constexpr const char* kGoldName =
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

// Every test starts from a blank world: no actors, no level, no hero, the
// default RNG stack and depth 0 (Gold.random() reads Dungeon.depth).
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::depth = 0;
	watabou::Random::resetGenerators();
}

spd::Ref<testmobs::TestLevel> openLevel() {
	resetWorld();
	const auto level = spd::makeRef<testmobs::TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;
	return level;
}

// Java's virtual lootChance()/createLoot() overridden: the roll can be
// observed without constructing a Heap (createLoot returns null, so the
// Level::drop tail is never reached).
class LootStub : public MobTestMob {
public:
	float chance = 0.0f;
	int createCalls = 0;
	spd::Ref<items::Item> nextLoot;

	float lootChance() override { return chance; }
	spd::Ref<items::Item> createLoot() override {
		++createCalls;
		return nextLoot;
	}
};

// Records the lethal-damage dispatch into the virtual Hero::die(). The real
// Hero::die() walks the ankh/Doom/reallyDie path (see the file header), which
// the probe replaces. The probe runs the inherited Char death bookkeeping and
// then revives to full HP so the hero stays usable for the checks.
class HeroDieProbe : public hero::Hero {
public:
	int dieCalls = 0;
	int hpAtDie = -1;

	void die() override {
		++dieCalls;
		hpAtDie = HP;
		Char::die();
		HP = HT;
	}
};

// The heroChar seam: Dungeon.hero itself (a real Hero in these tests).
actors::Char* heroProvider() {
	return game::Dungeon::hero.get();
}

float firstDrawOfSeed(int64_t seed) {
	watabou::Random::pushGenerator(seed);
	const float first = watabou::Random::Float();
	watabou::Random::popGenerator();
	return first;
}

float secondDrawOfSeed(int64_t seed) {
	watabou::Random::pushGenerator(seed);
	watabou::Random::Float();
	const float second = watabou::Random::Float();
	watabou::Random::popGenerator();
	return second;
}

// ---------------------------------------------------------------------------
// 1-2. die(): removal and idempotency
// ---------------------------------------------------------------------------

void testDieRemovesMob() {
	const auto level = openLevel();

	const auto mob = spd::makeRef<MobTestMob>();
	mob->pos = 27;
	mob->HP = 5;
	mob->HT = 5;
	mob->alignment = actors::Char::Alignment::ALLY;
	level->mobs.add(mob);
	actors::Actor::add(mob);

	const int before = level->mobs.size();
	mob->die();
	checkEq(mob->HP, 0, "die sets HP to 0 through Char::destroy");
	check(!level->mobs.contains(mob), "die removes the mob from level.mobs");
	checkEq(level->mobs.size(), before - 1, "level.mobs shrinks by one");
	check(!actors::Actor::all().contains(mob),
	      "die removes the mob from the scheduler");

	// Java's destroy/remove are idempotent, and this ALLY mob has no loot
	// roll, so the second call changes nothing.
	mob->die();
	checkEq(level->mobs.size(), before - 1, "second die is a no-op");
	checkEq(mob->HP, 0, "second die keeps HP at 0");
}

void testDieWithHero() {
	const auto level = openLevel();
	game::Dungeon::hero = spd::makeRef<hero::Hero>();
	game::Dungeon::hero->pos = 26;
	game::Dungeon::setHeroCharProvider(&heroProvider);

	const auto mob = spd::makeRef<MobTestMob>();
	mob->pos = 27;
	mob->HP = 5;
	mob->HT = 5;
	mob->alignment = actors::Char::Alignment::ALLY;
	level->mobs.add(mob);
	// The GLog branch is only taken when the hero cannot see the mob.
	level->heroFOV[27] = 1;

	mob->die();
	check(!level->mobs.contains(mob),
	      "die with a live hero removes the mob");

	game::Dungeon::setHeroCharProvider(nullptr);
}

// ---------------------------------------------------------------------------
// 3. lethal damage -> die()
// ---------------------------------------------------------------------------

void testDamageToDeath() {
	const auto level = openLevel();

	const auto mob = spd::makeRef<MobTestMob>();
	mob->pos = 27;
	mob->HP = 3;
	mob->HT = 3;
	mob->alignment = actors::Char::Alignment::ALLY;
	level->mobs.add(mob);

	mob->damage(5, actors::Char::DamageSource("com.testmobs.TestDamage"));
	checkEq(mob->HP, 0, "lethal damage clamps HP to 0");
	check(!level->mobs.contains(mob),
	      "lethal damage runs die() and removes the mob");
}

// Lethal ENEMY damage runs Mob::die()'s loot roll. A dead hero satisfies
// rollToDropLoot()'s Dungeon.hero read while skipping destroy()'s live-hero
// EXP tail (a documented refusal).
void testDamageToDeathDropsLoot() {
	const auto level = openLevel();

	game::Dungeon::hero = spd::makeRef<hero::Hero>();
	game::Dungeon::hero->pos = 26;
	game::Dungeon::hero->HP = 0;
	game::Dungeon::hero->lvl = 1;
	game::Dungeon::setHeroCharProvider(&heroProvider);

	const auto mob = spd::makeRef<LootStub>();
	mob->pos = 27;
	mob->HP = 3;
	mob->HT = 3;
	mob->maxLvl = 5;
	mob->chance = 1.0f;
	mob->alignment = actors::Char::Alignment::ENEMY;
	level->mobs.add(mob);

	watabou::Random::pushGenerator(424242);
	mob->damage(5, actors::Char::DamageSource("com.testmobs.TestDamage"));
	watabou::Random::popGenerator();

	checkEq(mob->HP, 0, "lethal damage clamps HP to 0");
	check(!mob->isAlive(), "lethal damage leaves the mob dead");
	checkEq(mob->createCalls, 1, "Mob::die rolls loot when lootChance > 0");
	check(!level->mobs.contains(mob),
	      "Mob::die removes the mob from the level");
	checkEq(game::Dungeon::hero->exp, 0, "a dead hero receives no EXP");

	game::Dungeon::setHeroCharProvider(nullptr);
}

// ---------------------------------------------------------------------------
// 4. rollToDropLoot(): seeded RNG contract
// ---------------------------------------------------------------------------

void testRollToDropLoot() {
	openLevel();
	game::Dungeon::hero = spd::makeRef<hero::Hero>();
	game::Dungeon::hero->lvl = 1;

	const auto mob = spd::makeRef<LootStub>();
	mob->pos = 27;
	mob->maxLvl = 5;

	const int64_t seed = 424242;

	// lootChance 0: Java still draws Random.Float(), then skips createLoot.
	mob->chance = 0.0f;
	mob->createCalls = 0;
	watabou::Random::pushGenerator(seed);
	mob->rollToDropLoot();
	const float afterZero = watabou::Random::Float();
	watabou::Random::popGenerator();
	checkEq(mob->createCalls, 0, "lootChance 0: no createLoot");
	checkBits(afterZero, secondDrawOfSeed(seed),
	          "lootChance 0 consumes exactly one draw");

	// lootChance 1: creates loot; the stub returns null, so no Heap drop.
	mob->chance = 1.0f;
	mob->createCalls = 0;
	watabou::Random::pushGenerator(seed);
	mob->rollToDropLoot();
	const float afterOne = watabou::Random::Float();
	watabou::Random::popGenerator();
	checkEq(mob->createCalls, 1, "lootChance 1: createLoot once");
	checkBits(afterOne, secondDrawOfSeed(seed),
	          "lootChance 1 consumes exactly one draw");

	// lootChance 0.5: the boundary follows the seeded first draw.
	const float first = firstDrawOfSeed(seed);
	mob->chance = 0.5f;
	mob->createCalls = 0;
	watabou::Random::pushGenerator(seed);
	mob->rollToDropLoot();
	const float afterHalf = watabou::Random::Float();
	watabou::Random::popGenerator();
	checkEq(mob->createCalls, first < 0.5f ? 1 : 0,
	        "lootChance 0.5: createLoot iff draw < 0.5");
	checkBits(afterHalf, secondDrawOfSeed(seed),
	          "lootChance 0.5 consumes exactly one draw");

	// Level gate: lvl > maxLvl + 2 returns before the draw.
	game::Dungeon::hero->lvl = mob->maxLvl + 3;
	mob->chance = 1.0f;
	mob->createCalls = 0;
	watabou::Random::pushGenerator(seed);
	mob->rollToDropLoot();
	const float afterGate = watabou::Random::Float();
	watabou::Random::popGenerator();
	checkEq(mob->createCalls, 0, "over-levelled hero: no createLoot");
	checkBits(afterGate, firstDrawOfSeed(seed),
	          "over-levelled hero consumes no draw");

	// Boundary: lvl == maxLvl + 2 still rolls (Java's strict `>`).
	game::Dungeon::hero->lvl = mob->maxLvl + 2;
	mob->createCalls = 0;
	watabou::Random::pushGenerator(seed);
	mob->rollToDropLoot();
	const float afterBoundary = watabou::Random::Float();
	watabou::Random::popGenerator();
	checkEq(mob->createCalls, 1, "lvl == maxLvl + 2 still rolls");
	checkBits(afterBoundary, secondDrawOfSeed(seed),
	          "the boundary consumes exactly one draw");

	game::Dungeon::hero = nullptr;
}

// ---------------------------------------------------------------------------
// 5. createLoot(): Class and Generator.Category forms
// ---------------------------------------------------------------------------

void testCreateLoot() {
	openLevel();
	const int64_t seed = 777;

	// Force the Gold TU (and its static registration) into this link: a
	// static library drops unreferenced TUs, and createLoot resolves the
	// class through the registry.
	const auto goldProbe = spd::makeRef<items::Gold>();
	(void)goldProbe;

	// Generator.Category form: Random.chances(category probs), then
	// Gold.random()'s IntRange(30+depth*10, 60+depth*20) at depth 0.
	{
		const auto mob = spd::makeRef<MobTestMob>();
		mob->lootCategory = items::Generator::Category::GOLD;

		watabou::Random::pushGenerator(seed);
		watabou::Random::Float();  // Float(1f), the category chances draw
		const int wantQty = watabou::Random::IntRange(30, 60);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		const spd::Ref<items::Item> got = mob->createLoot();
		watabou::Random::popGenerator();

		check(got != nullptr && got->isInstanceOf(kGoldName),
		      "Category loot is Gold");
		checkEq(got != nullptr ? got->quantity() : -1, wantQty,
		        "Category loot replays the Java RNG stream");
	}

	// Class form: Generator.random(Gold) -> Gold.random().
	{
		const auto mob = spd::makeRef<MobTestMob>();
		mob->loot = kGoldName;

		watabou::Random::pushGenerator(seed);
		const int wantQty = watabou::Random::IntRange(30, 60);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		const spd::Ref<items::Item> got = mob->createLoot();
		watabou::Random::popGenerator();

		check(got != nullptr && got->isInstanceOf(kGoldName),
		      "Class loot is Gold");
		checkEq(got != nullptr ? got->quantity() : -1, wantQty,
		        "Class loot replays the Java RNG stream");
	}
}

// ---------------------------------------------------------------------------
// 6. Hero::damage -- non-lethal HP loss and lethal die() dispatch
// ---------------------------------------------------------------------------

void testHeroDamage() {
	openLevel();
	const auto h = spd::makeRef<HeroDieProbe>();
	h->pos = 26;
	h->HP = 20;
	h->HT = 20;
	game::Dungeon::hero = h;
	game::Dungeon::setHeroCharProvider(&heroProvider);
	actors::Actor::add(h);

	h->damage(5, actors::Char::DamageSource("com.testmobs.TestDamage"));
	checkEq(h->HP, 15, "non-lethal Hero::damage subtracts HP");
	check(h->isAlive(), "non-lethal damage keeps the hero alive");
	checkEq(h->dieCalls, 0, "non-lethal damage does not call Hero::die");

	h->damage(100, actors::Char::DamageSource("com.testmobs.TestDamage"));
	checkEq(h->dieCalls, 1, "lethal Hero::damage calls Hero::die once");
	checkEq(h->hpAtDie, 0, "Hero::die is entered with HP clamped to 0");
	check(!actors::Actor::all().contains(h),
	      "Hero::die's Char bookkeeping leaves the scheduler");
	checkEq(h->HP, h->HT, "the probe revived the hero for the flash tail");

	game::Dungeon::setHeroCharProvider(nullptr);
}

}  // namespace

int main() {
	testDieRemovesMob();
	testDieWithHero();
	testDamageToDeath();
	testDamageToDeathDropsLoot();
	testRollToDropLoot();
	testCreateLoot();
	testHeroDamage();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
