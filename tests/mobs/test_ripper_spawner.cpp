// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RipperDemon
// and DemonSpawner (RipperDemon.java v4.0.3, 301 lines; DemonSpawner.java,
// 176 lines).
//
// WHAT THIS PINS
//  RipperDemon
//  1. The instance initializer: HP/HT 60, defenseSkill 22,
//     viewDistance == Light.DISTANCE (6), EXP 9, maxLvl -2, baseSpeed 1,
//     DEMONIC + UNDEAD, RipperSprite, ENEMY alignment, SLEEPING state, the
//     Ripper-owned Hunting state and the zeroed leap fields.
//  2. spawningWeight() = 0, damageRoll() = NormalIntRange(15,25),
//     attackSkill() = 30, attackDelay() = Mob's * 0.5f, and drRoll()'s draw
//     order (Char::drRoll first, then NormalIntRange(0,4)).
//  3. act()'s bookkeeping: a paralysed demon does not tick the leap cooldown,
//     an unparalysed one does; lastEnemyPos follows the enemy; WANDERING
//     clears leapPos; a just-alerted wanderer keeps the old lastEnemyPos.
//  4. The leap: a prepared leap (leapPos set, cooldown spent) executes on the
//     next Hunting turn -- the cooldown is NormalIntRange(2,4), the bite is
//     Char::hit with INFINITE_ACCURACY, Bleeding is attached with exactly
//     0.75f * damageRoll() (replayed draw for draw), the demon lands on the
//     nearest free neighbour of the victim and leapPos resets.
//  5. A rooted demon cancels the prepared leap (after drawing the cooldown)
//     without biting; a surrounded victim with nowhere to land cancels it too.
//  6. The last_enemy_pos/leap_pos/leap_cd save keys round-trip.
//  7. Registry round-trip of the dotted Java name.
//  DemonSpawner
//  8. The instance initializer: HP/HT 120, defenseSkill 0, EXP 15, maxLvl 29,
//     PASSIVE, PotionOfHealing loot at 1f, IMMOVABLE/MINIBOSS/DEMONIC/STATIC,
//     SpawnerSprite, the zeroed spawn fields and the DEMON_SPAWNER landmark.
//  9. reset() is always true and the empty beckon() shadow leaves the state
//     alone (Mob::beckon is what it hides).
// 10. act(): the spawner statistic, a RipperDemon spawned HUNTING on
//     Random.element(neighbours), the 60-turn cooldown, and its depth scaling.
//     The AscensionChallenge clamp is exercised through a named test buff.
// 11. damage(): the 20+ compression (30 -> 23) drains the spawn cooldown by
//     the compressed amount.
// 12. die(): spawnersAlive-- and removal from level and scheduler (the
//     PotionOfHealing loot roll is gated out by an over-levelled hero; Heap
//     drop is a documented refusal).
// 13. The spawn_cooldown/spawn_recorded save keys round-trip.
// 14. Registry round-trip.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DemonSpawner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/RipperDemon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace hero = actors::hero;
namespace levels = game::levels;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestLevel;

const char* const kRipperName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RipperDemon";
const char* const kSpawnerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DemonSpawner";
const char* const kBleedingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kAscensionName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AscensionChallenge";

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
// held allies, no limited drops, no statistics, depth 0, default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::LimitedDrops::reset();
	game::Dungeon::depth = 0;
	game::Statistics::spawnersAlive = 0;
	watabou::Random::resetGenerators();
}

// A fully open 9x9 floor (w >= 7, h >= 7), installed as Dungeon.level.
spd::Ref<TestLevel> openLevel() {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

spd::Ref<mobs::RipperDemon> addRipper(const spd::Ref<TestLevel>& level,
                                     int32_t pos, bool toActor = true) {
	const auto r = spd::makeRef<mobs::RipperDemon>();
	r->pos = pos;
	level->mobs.add(r);
	if (toActor) actors::Actor::add(r);
	return r;
}

// The heroChar seam: Dungeon.hero itself (a real Hero in these tests).
actors::Char* heroProvider() {
	return game::Dungeon::hero.get();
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

// ---------------------------------------------------------------------------
// RipperDemon
// ---------------------------------------------------------------------------

void testRipperDefaults() {
	resetWorld();
	const auto ripper = spd::makeRef<mobs::RipperDemon>();

	checkEq(ripper->HP, 60, "RipperDemon HP");
	checkEq(ripper->HT, 60, "RipperDemon HT");
	checkEq(ripper->defenseSkill_, 22, "RipperDemon defenseSkill field");
	checkEq(ripper->viewDistance, 6,
	        "RipperDemon viewDistance is Light.DISTANCE (6)");
	checkEq(ripper->EXP, 9, "RipperDemon EXP");
	checkEq(ripper->maxLvl, -2, "RipperDemon maxLvl");
	checkBits(ripper->baseSpeed, bits(1.0f), "RipperDemon baseSpeed 1f");
	check(ripper->properties().contains(actors::Char::Property::DEMONIC),
	      "RipperDemon has the DEMONIC property");
	check(ripper->properties().contains(actors::Char::Property::UNDEAD),
	      "RipperDemon has the UNDEAD property");
	check(ripper->spriteClass != nullptr &&
	          std::strcmp(ripper->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "RipperSprite") == 0,
	      "RipperDemon spriteClass is RipperSprite");
	check(ripper->alignment == actors::Char::Alignment::ENEMY,
	      "RipperDemon alignment ENEMY (Mob's constructor)");
	check(ripper->state == ripper->SLEEPING, "RipperDemon starts SLEEPING");
	check(ripper->HUNTING != nullptr, "RipperDemon has a Hunting state");
	checkEq(ripper->leapPos, -1, "leapPos starts -1");
	checkBits(ripper->leapCooldown, bits(0.0f), "leapCooldown starts 0");
	checkEq(ripper->lastEnemyPos, -1, "lastEnemyPos starts -1");
	check(std::strcmp(ripper->javaClassName(), kRipperName) == 0,
	      "RipperDemon javaClassName");
}

void testRipperCombatNumbers() {
	resetWorld();
	const auto ripper = spd::makeRef<mobs::RipperDemon>();
	const auto plain = spd::makeRef<testmobs::MobTestMob>();
	const int64_t seed = 0x2112b0b;
	constexpr int kDraws = 200;

	checkBits(ripper->spawningWeight(), bits(0.0f),
	          "spawningWeight is exactly 0");

	const std::vector<int32_t> damage =
		replay(seed, kDraws, [&] { return ripper->damageRoll(); });
	const std::vector<int32_t> damageExpected = replay(
		seed, kDraws, [] { return watabou::Random::NormalIntRange(15, 25); });
	check(damage == damageExpected,
	      "damageRoll is exactly NormalIntRange(15,25)");

	checkEq(ripper->attackSkill(nullptr), 30, "attackSkill(null) = 30");

	// Java: super.drRoll() (Char draws NormalIntRange(0,0)) THEN (0,4).
	const std::vector<int32_t> dr =
		replay(seed, kDraws, [&] { return ripper->drRoll(); });
	const std::vector<int32_t> drExpected = replay(seed, kDraws, [] {
		// Sequenced like the production code: C++ does not order `+`.
		const int32_t base = watabou::Random::NormalIntRange(0, 0);
		return base + watabou::Random::NormalIntRange(0, 4);
	});
	check(dr == drExpected, "drRoll draws Char::drRoll then (0,4)");

	checkBits(ripper->attackDelay(), bits(plain->attackDelay() * 0.5f),
	          "attackDelay is Mob's attackDelay halved");
}

void testRipperActBookkeeping() {
	// A paralysed demon keeps its cooldown but still tracks the enemy.
	{
		resetWorld();
		const auto level = openLevel();
		const auto ripper = addRipper(level, 40);
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 42;
		foe->HP = foe->HT = 100;  // stays the chosen enemy
		actors::Actor::add(foe);
		ripper->enemy = foe.get();
		ripper->state = ripper->HUNTING;
		ripper->leapPos = 33;
		ripper->leapCooldown = 2.0f;
		ripper->paralysed = 1;

		check(ripper->act(), "the paralysed act returns Mob.act's true");
		checkBits(ripper->leapCooldown, bits(2.0f),
		          "a paralysed demon does not tick the leap cooldown");
		checkEq(ripper->lastEnemyPos, 42, "lastEnemyPos follows the enemy");
		checkEq(ripper->leapPos, 33,
		        "a non-wandering state keeps leapPos");

		// A pending leap runs first on the next Hunting turn (Java :143-217:
		// it redraws leapCooldown and returns false after next()), so clear it
		// to exercise the plain bookkeeping tick.
		ripper->leapPos = -1;
		ripper->paralysed = 0;
		check(ripper->act(), "the unparalysed act returns true");
		checkBits(ripper->leapCooldown, bits(1.0f),
		          "an unparalysed demon ticks the leap cooldown by one");
	}

	// WANDERING clears a pending leap.
	{
		resetWorld();
		const auto level = openLevel();
		const auto ripper = addRipper(level, 40);
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 42;
		actors::Actor::add(foe);
		ripper->enemy = foe.get();
		ripper->state = ripper->WANDERING;
		ripper->leapPos = 34;
		ripper->paralysed = 1;

		(void)ripper->act();
		checkEq(ripper->leapPos, -1, "WANDERING clears leapPos");
	}

	// A wanderer that just noticed an enemy switches to HUNTING and does not
	// overwrite lastEnemyPos on that same turn.
	{
		resetWorld();
		const auto level = openLevel();
		const auto ripper = addRipper(level, 40);
		// An ALLY Mob is what an ENEMY demon's chooseEnemy() can pick up; the
		// level container only holds Mobs, so TestEnemy (a bare Char) cannot
		// stand in here.
		const auto foe = spd::makeRef<testmobs::MobTestMob>();
		foe->pos = 42;
		foe->HP = foe->HT = 10;
		foe->alignment = actors::Char::Alignment::ALLY;
		level->mobs.add(foe);
		actors::Actor::add(foe);
		ripper->enemy = foe.get();
		ripper->state = ripper->WANDERING;
		ripper->alerted = true;
		ripper->lastEnemyPos = 7;
		ripper->paralysed = 0;

		(void)ripper->act();
		check(ripper->state == ripper->HUNTING,
		      "the wandering demon notices the ally enemy");
		checkEq(ripper->lastEnemyPos, 7,
		        "a just-alerted hunter does not overwrite lastEnemyPos");
	}
}

void testRipperLeap() {
	resetWorld();
	const auto level = openLevel();
	const auto ripper = addRipper(level, 30);  // (3,3)
	const auto foe = spd::makeRef<TestEnemy>();
	foe->pos = 34;  // (7,3): distance 4
	foe->HP = foe->HT = 100;
	actors::Actor::add(foe);
	ripper->enemy = foe.get();
	ripper->state = ripper->HUNTING;
	ripper->lastEnemyPos = foe->pos;

	// First turn: prepare the leap.
	check(ripper->HUNTING->act(true, false),
	      "the leap-prep turn returns true");
	checkEq(ripper->leapPos, 34, "the leap is aimed at the enemy");

	// Independent expectation of the landing cell: the nearest free passable
	// neighbour of the victim (strict <, first in NEIGHBOURS8 order wins).
	int32_t expectedEnd = -1;
	for (const int32_t i : watabou::PathFinder::NEIGHBOURS8) {
		const int32_t cell = 34 + i;
		check(cell >= 0 && cell < level->length(),
		      "the fixture's neighbour is on the map");
		if (expectedEnd == -1 ||
		    level->trueDistance(30, cell) <
		        level->trueDistance(30, expectedEnd)) {
			expectedEnd = cell;
		}
	}

	// Independent RNG replay of the leap callback.
	const int64_t seed = 0x1eaf5eed;
	watabou::Random::pushGenerator(seed);
	const int32_t expectedCd = watabou::Random::NormalIntRange(2, 4);
	watabou::Random::Float(30.0f);  // hit: acu roll (attackSkill 30)
	watabou::Random::Float(0.0f);   // hit: def roll (base defenseSkill 0)
	const int32_t expectedDmg = watabou::Random::NormalIntRange(15, 25);
	const float setArg = 0.75f * static_cast<float>(expectedDmg);
	const float rolled =
		watabou::Random::NormalFloat(setArg / 2.0f, setArg);
	watabou::Random::popGenerator();
	const float expectedBleed = rolled > 0.0f ? rolled : 0.0f;

	watabou::Random::pushGenerator(seed);
	const bool leapt = ripper->HUNTING->act(true, false);
	watabou::Random::popGenerator();

	check(!leapt, "the leap turn returns false (next() was called)");
	checkBits(ripper->leapCooldown, bits(static_cast<float>(expectedCd)),
	          "leapCooldown is NormalIntRange(2,4)");
	checkEq(ripper->leapPos, -1, "the leap clears leapPos");
	checkEq(ripper->pos, expectedEnd,
	        "the demon lands on the nearest free neighbour");

	const spd::Ref<buffs::Buff> bleed = foe->buff(kBleedingName);
	check(bleed != nullptr, "a successful leap bite attaches Bleeding");
	if (bleed != nullptr) {
		const auto* const bleeding =
			static_cast<buffs::Bleeding*>(bleed.get());
		checkBits(bleeding->level(), bits(expectedBleed),
		          "Bleeding level replays 0.75f*damageRoll through set()");
	}
}

void testRipperLeapRooted() {
	resetWorld();
	const auto level = openLevel();
	const auto ripper = addRipper(level, 30);
	const auto foe = spd::makeRef<TestEnemy>();
	foe->pos = 34;
	foe->HP = foe->HT = 100;
	actors::Actor::add(foe);
	ripper->enemy = foe.get();
	ripper->state = ripper->HUNTING;
	ripper->leapPos = 34;
	ripper->rooted = true;

	const int64_t seed = 77;
	watabou::Random::pushGenerator(seed);
	const int32_t expectedCd = watabou::Random::NormalIntRange(2, 4);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const bool acted = ripper->HUNTING->act(true, false);
	watabou::Random::popGenerator();

	check(acted, "the rooted leap turn returns true");
	checkEq(ripper->leapPos, -1, "a rooted demon cancels the leap");
	checkBits(ripper->leapCooldown, bits(static_cast<float>(expectedCd)),
	          "the cooldown is drawn even when rooted");
	check(foe->buff(kBleedingName) == nullptr,
	      "a cancelled leap does not bite");
}

void testRipperLeapNowhereToLand() {
	resetWorld();
	const auto level = openLevel();
	const auto ripper = addRipper(level, 40);  // (4,4)
	const auto foe = spd::makeRef<TestEnemy>();
	foe->pos = 41;  // adjacent
	foe->HP = foe->HT = 100;
	actors::Actor::add(foe);
	ripper->enemy = foe.get();
	ripper->state = ripper->HUNTING;
	ripper->leapPos = 41;

	// Seal every neighbour of the victim except the demon's own cell: the
	// landing search has nowhere to put the demon.
	const int32_t walls[] = {31, 32, 33, 42, 49, 50, 51};
	for (const int32_t cell : walls) {
		level->map[static_cast<std::size_t>(cell)] = levels::Terrain::WALL;
	}
	level->buildFlagMaps();

	const bool acted = ripper->HUNTING->act(true, false);
	check(acted, "the blocked leap turns into a spent turn");
	checkEq(ripper->leapPos, -1, "no landing cell cancels the leap");
	checkEq(ripper->pos, 40, "the demon does not move");
	check(foe->buff(kBleedingName) == nullptr, "no bite without a landing");
}

void testRipperSave() {
	resetWorld();
	const auto ripper = spd::makeRef<mobs::RipperDemon>();
	ripper->lastEnemyPos = 12;
	ripper->leapPos = 34;
	ripper->leapCooldown = 2.5f;

	spd::Bundle bundle;
	ripper->storeInBundle(bundle);
	check(bundle.contains("last_enemy_pos"), "Ripper writes last_enemy_pos");
	check(bundle.contains("leap_pos"), "Ripper writes leap_pos");
	check(bundle.contains("leap_cd"), "Ripper writes leap_cd");
	checkEq(bundle.getInt("last_enemy_pos"), 12, "last_enemy_pos value");
	checkEq(bundle.getInt("leap_pos"), 34, "leap_pos value");
	checkBits(bundle.getFloat("leap_cd"), bits(2.5f), "leap_cd value");

	const auto restored = spd::makeRef<mobs::RipperDemon>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->lastEnemyPos, 12, "last_enemy_pos round-trips");
	checkEq(restored->leapPos, 34, "leap_pos round-trips");
	checkBits(restored->leapCooldown, bits(2.5f), "leap_cd round-trips");
}

void testRipperRegistry() {
	resetWorld();
	const auto probe = spd::makeRef<mobs::RipperDemon>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kRipperName);
	check(raw != nullptr, "RipperDemon is registered");
	if (raw != nullptr) {
		check(std::strcmp(raw->javaClassName(), kRipperName) == 0,
		      "the registry built a RipperDemon");
		delete raw;
	}
}

// ---------------------------------------------------------------------------
// DemonSpawner
// ---------------------------------------------------------------------------

void testSpawnerDefaults() {
	resetWorld();
	const auto spawner = spd::makeRef<mobs::DemonSpawner>();

	checkEq(spawner->HP, 120, "DemonSpawner HP");
	checkEq(spawner->HT, 120, "DemonSpawner HT");
	checkEq(spawner->defenseSkill_, 0, "DemonSpawner defenseSkill field");
	checkEq(spawner->EXP, 15, "DemonSpawner EXP");
	checkEq(spawner->maxLvl, 29, "DemonSpawner maxLvl");
	check(spawner->state == spawner->PASSIVE, "DemonSpawner starts PASSIVE");
	check(spawner->loot != nullptr &&
	          std::strcmp(spawner->loot,
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "potions.PotionOfHealing") == 0,
	      "DemonSpawner loot is PotionOfHealing");
	checkBits(spawner->lootChance_, bits(1.0f),
	          "DemonSpawner lootChance is 1f");
	check(spawner->properties().contains(actors::Char::Property::IMMOVABLE),
	      "DemonSpawner is IMMOVABLE");
	check(spawner->properties().contains(actors::Char::Property::MINIBOSS),
	      "DemonSpawner is MINIBOSS");
	check(spawner->properties().contains(actors::Char::Property::DEMONIC),
	      "DemonSpawner is DEMONIC");
	check(spawner->properties().contains(actors::Char::Property::STATIC),
	      "DemonSpawner is STATIC");
	check(spawner->spriteClass != nullptr &&
	          std::strcmp(spawner->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "SpawnerSprite") == 0,
	      "DemonSpawner spriteClass is SpawnerSprite");
	check(spawner->alignment == actors::Char::Alignment::ENEMY,
	      "DemonSpawner alignment ENEMY (Mob's constructor)");
	checkBits(spawner->spawnCooldown, bits(0.0f), "spawnCooldown starts 0");
	check(!spawner->spawnRecorded, "spawnRecorded starts false");
	const char* const landmark = spawner->landmark();
	check(landmark != nullptr &&
	          std::strcmp(landmark,
	                      "com.shatteredpixel.shatteredpixeldungeon.journal."
	                      "Notes$Landmark.DEMON_SPAWNER") == 0,
	      "DemonSpawner landmark is DEMON_SPAWNER");
	check(std::strcmp(spawner->javaClassName(), kSpawnerName) == 0,
	      "DemonSpawner javaClassName");
}

void testSpawnerImmobility() {
	resetWorld();
	const auto spawner = spd::makeRef<mobs::DemonSpawner>();

	check(actors::Char::hasProp(spawner.get(),
	                            actors::Char::Property::IMMOVABLE),
	      "hasProp sees the IMMOVABLE property");
	check(spawner->reset(), "reset() is always true");

	spawner->state = spawner->WANDERING;
	spawner->target = 12;
	// Java's override is empty. Direct calls on the DemonSpawner dispatch to
	// it; a Mob-typed call would bind Mob::beckon (the documented shadow).
	spawner->beckon(31);
	check(spawner->state == spawner->WANDERING,
	      "beckon leaves the state alone");
	checkEq(spawner->target, 12, "beckon leaves the target alone");

	// Contrast: the non-virtual Mob::beckon it hides would retarget.
	spawner->Mob::beckon(31);
	checkEq(spawner->target, 31, "Mob::beckon is the hidden base behaviour");
}

void testSpawnerActSpawns() {
	resetWorld();
	const auto level = openLevel();
	const auto spawner = spd::makeRef<mobs::DemonSpawner>();
	spawner->pos = 40;  // (4,4)
	level->mobs.add(spawner);
	actors::Actor::add(spawner);
	spawner->spawnCooldown = 1.0f;

	const int64_t seed = 0x5eed5;
	watabou::Random::pushGenerator(seed);
	const int32_t index = watabou::Random::Int(8);
	watabou::Random::popGenerator();
	const int32_t expectedPos =
		40 +
		watabou::PathFinder::NEIGHBOURS8[static_cast<std::size_t>(index)];

	watabou::Random::pushGenerator(seed);
	const bool acted = spawner->act();
	watabou::Random::popGenerator();

	check(acted, "the spawn turn returns Mob.act's result");
	check(spawner->spawnRecorded, "act() records the spawner");
	checkEq(game::Statistics::spawnersAlive, 1,
	        "act() counts the spawner as alive");
	checkBits(spawner->spawnCooldown, bits(60.0f),
	          "the next spawn is 60 turns away at depth 0");

	mobs::RipperDemon* spawned = nullptr;
	for (const spd::Ref<mobs::Mob>& mob : level->mobs.vec()) {
		if (mob.get() != spawner.get()) {
			spawned = static_cast<mobs::RipperDemon*>(mob.get());
		}
	}
	check(spawned != nullptr, "a RipperDemon was added to the level");
	if (spawned != nullptr) {
		checkEq(spawned->pos, expectedPos,
		        "the spawn lands on Random.element(neighbours)");
		check(spawned->state == spawned->HUNTING,
		      "the spawn starts HUNTING");
	}

	// Depth 24 shortens the next cooldown by the capped 20 turns.
	game::Dungeon::depth = 24;
	spawner->spawnCooldown = 1.0f;
	watabou::Random::pushGenerator(9);
	(void)spawner->act();
	watabou::Random::popGenerator();
	checkBits(spawner->spawnCooldown, bits(40.0f),
	          "depth 24 shortens the spawn cooldown to 40");
	game::Dungeon::depth = 0;

	// AscensionChallenge clamps a long cooldown to 20 before the tick.
	resetWorld();
	const auto level2 = openLevel();
	const auto spawner2 = spd::makeRef<mobs::DemonSpawner>();
	spawner2->pos = 40;
	level2->mobs.add(spawner2);
	actors::Actor::add(spawner2);
	spawner2->spawnRecorded = true;
	spawner2->spawnCooldown = 30.0f;

	const auto heroRef = spd::makeRef<hero::Hero>();
	heroRef->pos = 41;
	heroRef->HP = heroRef->HT = 20;
	game::Dungeon::hero = heroRef;
	game::Dungeon::setHeroCharProvider(&heroProvider);
	const auto ascension =
		spd::makeRef<testmobs::bufftest::NamedBuff>(kAscensionName);
	ascension->attachTo(*heroRef);

	watabou::Random::pushGenerator(1);
	(void)spawner2->act();
	watabou::Random::popGenerator();
	checkBits(spawner2->spawnCooldown, bits(19.0f),
	          "AscensionChallenge clamps to 20 before the tick");

	game::Dungeon::setHeroCharProvider(nullptr);
	game::Dungeon::hero = nullptr;
}

void testSpawnerDamage() {
	resetWorld();
	const auto spawner = spd::makeRef<mobs::DemonSpawner>();
	spawner->HP = spawner->HT = 120;
	spawner->spawnCooldown = 100.0f;

	spawner->damage(30,
	                actors::Char::DamageSource("com.testmobs.TestDamage"));
	checkEq(spawner->HP, 97, "a 30 hit is compressed to 23 damage");
	checkBits(spawner->spawnCooldown, bits(77.0f),
	          "damage drains the spawn cooldown by the compressed amount");

	spawner->damage(10,
	                actors::Char::DamageSource("com.testmobs.TestDamage"));
	checkEq(spawner->HP, 87, "a small hit is not compressed");
	checkBits(spawner->spawnCooldown, bits(67.0f),
	          "a small hit drains the cooldown by its own amount");
}

void testSpawnerDeath() {
	resetWorld();
	const auto level = openLevel();
	const auto spawner = spd::makeRef<mobs::DemonSpawner>();
	spawner->pos = 40;
	level->mobs.add(spawner);
	actors::Actor::add(spawner);
	spawner->spawnRecorded = true;
	game::Statistics::spawnersAlive = 1;

	// An over-levelled hero gates the loot roll out before lootChance();
	// a dead hero skips Mob.die's GLog branch.
	const auto heroRef = spd::makeRef<hero::Hero>();
	heroRef->pos = 41;
	heroRef->lvl = spawner->maxLvl + 3;
	heroRef->HP = 0;
	heroRef->HT = 20;
	game::Dungeon::hero = heroRef;
	game::Dungeon::setHeroCharProvider(&heroProvider);

	const int32_t id = spawner->id();
	spawner->die();

	checkEq(game::Statistics::spawnersAlive, 0,
	        "die() records the spawner kill");
	checkEq(spawner->HP, 0, "die() sets HP to 0");
	check(!level->mobs.contains(spawner),
	      "die() removes the spawner from the level");
	check(actors::Actor::findById(id) == nullptr,
	      "die() removes the spawner from the scheduler");

	game::Dungeon::setHeroCharProvider(nullptr);
	game::Dungeon::hero = nullptr;
}

void testSpawnerSave() {
	resetWorld();
	const auto spawner = spd::makeRef<mobs::DemonSpawner>();
	spawner->spawnCooldown = 12.5f;
	spawner->spawnRecorded = true;

	spd::Bundle bundle;
	spawner->storeInBundle(bundle);
	check(bundle.contains("spawn_cooldown"), "Spawner writes spawn_cooldown");
	check(bundle.contains("spawn_recorded"), "Spawner writes spawn_recorded");
	checkBits(bundle.getFloat("spawn_cooldown"), bits(12.5f),
	          "spawn_cooldown value");
	check(bundle.getBoolean("spawn_recorded"), "spawn_recorded value");

	const auto restored = spd::makeRef<mobs::DemonSpawner>();
	restored->restoreFromBundle(bundle);
	checkBits(restored->spawnCooldown, bits(12.5f),
	          "spawn_cooldown round-trips");
	check(restored->spawnRecorded, "spawn_recorded round-trips");
}

void testSpawnerRegistry() {
	resetWorld();
	const auto probe = spd::makeRef<mobs::DemonSpawner>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kSpawnerName);
	check(raw != nullptr, "DemonSpawner is registered");
	if (raw != nullptr) {
		check(std::strcmp(raw->javaClassName(), kSpawnerName) == 0,
		      "the registry built a DemonSpawner");
		delete raw;
	}
}

}  // namespace

int main() {
	testRipperDefaults();
	testRipperCombatNumbers();
	testRipperActBookkeeping();
	testRipperLeap();
	testRipperLeapRooted();
	testRipperLeapNowhereToLand();
	testRipperSave();
	testRipperRegistry();

	testSpawnerDefaults();
	testSpawnerImmobility();
	testSpawnerActSpawns();
	testSpawnerDamage();
	testSpawnerDeath();
	testSpawnerSave();
	testSpawnerRegistry();

	resetWorld();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d/%d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("OK %d checks\n", g_checks);
	return 0;
}
