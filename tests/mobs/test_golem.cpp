// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Golem.
//
// WHAT THIS PINS (Golem.java v4.0.3, 288 lines)
//  1. The instance initializer (:43-60): HP = HT = 120, defenseSkill 15, EXP 12,
//     maxLvl 22, a WEAPON-or-ARMOR lootCategory (one Int(2) draw, Java's order),
//     lootChance 0.2f, INORGANIC + LARGE, GolemSprite, ENEMY alignment, replaced
//     WANDERING/HUNTING states, zeroed teleport state and the dotted name.
//  2. damageRoll(): exactly one NormalIntRange(25,30) draw per call (:62-65).
//  3. attackSkill(nullptr) == 28 (:67-70).
//  4. drRoll(): Char::drRoll() FIRST, then NormalIntRange(0,12) (:72-75).
//  5. lootChance(): 0.2f * (1/3f)^GOLEM_EQUIP.count, bit-exact (:77-82).
//  6. createLoot(): GOLEM_EQUIP.count++ and WEAPON -> randomWeapon(5,true),
//     everything else -> randomArmor(5) (:90-98).
//  7. The teleporting/self_cooldown/enemy_cooldown save keys round-trip
//     (:104-122) and act() decrements both cooldowns (:124-127).
//  8. selfTeleport(): an open empty cell moves the Golem and arms the 100-turn
//     cooldown; an occupied cell or a non-open cell refuses; a PinCushion test
//     double is detached first (:142-153).
//  9. teleportEnemy(): picks the passable free neighbour farthest (true
//     distance) from the target, moves it there and arms the 20-turn cooldown;
//     a MagicImmune double vetoes the move (:160-187).
// 10. canTele(): false while cooling down, true across open floor, false when
//     the target is sealed off (:189-197).
// 11. Wandering: an unreachable target on an open cell schedules the double-
//     cost self-teleport; the next act() performs it and arms the cooldown;
//     boss levels / the cooldown / no target take the plain wander branch
//     (:199-220).
// 12. Hunting: at distance 100 the Int(100/distance) roll is Int(1) == 0, so
//     the teleport branch is deterministic (:239-247).
// 13. handleUnreachableTarget(): after the base swaps to WANDERING the target
//     is re-rolled and the self-teleport scheduled exactly under Java's guard;
//     it does nothing when the state is not WANDERING (:271-285).
// 14. The dotted name is registered, so Bundle can rebuild the mob.
// 15. rollToDropLoot(): Imp.Quest.oldProcess runs, and an over-levelled hero
//     returns before Mob's RNG draws.
// 16. Fatal paths, re-exec'd child only: a null enemy in teleportEnemy, an
//     out-of-range selfTeleport cell, act()'s teleport branch without a level,
//     and the hero observe guard.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cmath>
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Golem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Imp.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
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
namespace hero = actors::hero;
namespace items = game::items;
namespace mobs = actors::mobs;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestLevel;

const char* const kGolemName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Golem";
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kPinCushion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion";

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

// A fully open w x h floor, installed as Dungeon.level.
spd::Ref<TestLevel> openLevel(int w = 8, int h = 8) {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, w, h);
	game::Dungeon::level = level;
	return level;
}

// Attaches a NamedBuff whose -fno-rtti identity is exactly `name`, so the
// dotted-name queries in Golem behave like the real (unported) Java class.
spd::Ref<testmobs::bufftest::NamedBuff> attachNamed(actors::Char& target,
                                                    const char* name) {
	const auto buff = spd::makeRef<testmobs::bufftest::NamedBuff>(name);
	buff->attachTo(target);
	return buff;
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults and the single loot-category draw
// ---------------------------------------------------------------------------

void checkCommonDefaults(const mobs::Golem& golem) {
	checkEq(golem.HP, 120, "Golem HP");
	checkEq(golem.HT, 120, "Golem HT");
	checkEq(golem.defenseSkill_, 15, "Golem defenseSkill field");
	checkEq(golem.EXP, 12, "Golem EXP");
	checkEq(golem.maxLvl, 22, "Golem maxLvl");
	check(golem.loot == nullptr, "Golem Class loot slot stays null");
	check(golem.lootCategory.has_value(), "Golem chose a loot category");
	if (golem.lootCategory.has_value()) {
		check(*golem.lootCategory == items::Generator::Category::WEAPON ||
		          *golem.lootCategory == items::Generator::Category::ARMOR,
		      "Golem loot category is WEAPON or ARMOR");
	}
	checkBits(golem.lootChance_, bits(0.2f), "Golem lootChance is 0.2f");
	check(golem.properties().contains(actors::Char::Property::INORGANIC),
	      "Golem has the INORGANIC property");
	check(golem.properties().contains(actors::Char::Property::LARGE),
	      "Golem has the LARGE property");
	check(golem.spriteClass != nullptr &&
	          std::strcmp(golem.spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "GolemSprite") == 0,
	      "Golem spriteClass is GolemSprite");
	check(golem.alignment == actors::Char::Alignment::ENEMY,
	      "Golem alignment ENEMY (Mob's constructor)");
	check(golem.WANDERING != nullptr, "Golem has a WANDERING state");
	check(golem.HUNTING != nullptr, "Golem has a HUNTING state");
	check(!golem.teleporting, "Golem starts not teleporting");
	checkEq(golem.selfTeleCooldown, 0, "Golem selfTeleCooldown starts 0");
	checkEq(golem.enemyTeleCooldown, 0, "Golem enemyTeleCooldown starts 0");
	check(std::strcmp(golem.javaClassName(), kGolemName) == 0,
	      "Golem javaClassName");
}

void testDefaults() {
	resetWorld();
	const auto golem = spd::makeRef<mobs::Golem>();
	checkCommonDefaults(*golem);
}

// The constructor's single Int(2) draw, in Java's WEAPON-then-ARMOR order.
void testLootChoice() {
	const int64_t seed = 0x60e0100;

	watabou::Random::pushGenerator(seed);
	const int32_t index = watabou::Random::Int(2);
	const int32_t nextExpected = watabou::Random::Int(1000);
	watabou::Random::popGenerator();

	resetWorld();
	watabou::Random::pushGenerator(seed);
	const auto golem = spd::makeRef<mobs::Golem>();
	const int32_t nextGot = watabou::Random::Int(1000);
	watabou::Random::popGenerator();

	const items::Generator::Category expected =
		index == 0 ? items::Generator::Category::WEAPON
		           : items::Generator::Category::ARMOR;
	check(golem->lootCategory.has_value() &&
	          *golem->lootCategory == expected,
	      "lootCategory is exactly Random.oneOf(WEAPON, ARMOR)");
	checkEq(nextGot, nextExpected,
	        "the constructor consumes exactly one Int(2) draw");
}

// ---------------------------------------------------------------------------
// 2-4. damageRoll, attackSkill and drRoll draw order
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const auto golem = spd::makeRef<mobs::Golem>();
	const int64_t seed = 0x60e100;
	constexpr int kDraws = 200;

	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) first.push_back(golem->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> second;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) second.push_back(golem->damageRoll());
	watabou::Random::popGenerator();

	bool inRange = true;
	for (const int32_t v : first) inRange = inRange && v >= 25 && v <= 30;
	check(inRange, "Golem damageRoll stays in [25,30] over 200 draws");
	check(first == second, "Golem damageRoll is deterministic under one seed");

	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(25, 30));
	}
	watabou::Random::popGenerator();
	check(first == expected,
	      "Golem damageRoll is exactly NormalIntRange(25,30)");
}

void testAttackSkillAndDrRoll() {
	resetWorld();
	const auto golem = spd::makeRef<mobs::Golem>();

	checkEq(golem->attackSkill(nullptr), 28, "Golem attackSkill(null)");

	const int64_t seed = 0x60ed40;
	watabou::Random::pushGenerator(seed);
	const int32_t base = golem->Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 12);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = golem->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	checkEq(got, base + extra,
	        "Golem drRoll = Char::drRoll() then NormalIntRange(0,12)");
	checkEq(nextGot, nextExpected,
	        "Golem drRoll consumes exactly the base and extra draws");
}

// ---------------------------------------------------------------------------
// 5. lootChance scaling
// ---------------------------------------------------------------------------

void testLootChance() {
	resetWorld();
	const auto golem = spd::makeRef<mobs::Golem>();
	int& count = game::Dungeon::LimitedDrops::GOLEM_EQUIP.count;
	const int saved = count;

	const double third = static_cast<double>(1.0f / 3.0f);
	for (int c = 0; c <= 3; c++) {
		count = c;
		const float factor =
			static_cast<float>(std::pow(third, static_cast<double>(c)));
		checkBits(golem->lootChance(), bits(0.2f * factor),
		          "lootChance = 0.2f * (1/3f)^GOLEM_EQUIP.count");
	}

	count = saved;
}

// ---------------------------------------------------------------------------
// 6. createLoot
// ---------------------------------------------------------------------------

items::Generator::Category g_observedCategory =
	items::Generator::Category::GOLD;
int g_observedSelections = 0;

void observeSelection(items::Generator::Category cat, const char*, int) {
	g_observedCategory = cat;
	++g_observedSelections;
}

void testCreateLoot() {
	resetWorld();
	const auto golem = spd::makeRef<mobs::Golem>();
	int& count = game::Dungeon::LimitedDrops::GOLEM_EQUIP.count;
	const int saved = count;
	count = 0;

	items::Generator::setSelectionObserverForTest(&observeSelection);

	// WEAPON: Generator.randomWeapon(5, true) selects a melee-weapon tier.
	golem->lootCategory = items::Generator::Category::WEAPON;
	g_observedSelections = 0;
	watabou::Random::pushGenerator(0x60100);
	const spd::Ref<items::Item> weaponLoot = golem->createLoot();
	watabou::Random::popGenerator();

	checkEq(count, 1, "createLoot increments GOLEM_EQUIP.count");
	check(weaponLoot == nullptr,
	      "the selection observer suppressed weapon construction");
	checkEq(g_observedSelections, 1,
	        "the WEAPON branch reached Generator once");
	bool weaponTier = false;
	for (const items::Generator::Category tier : items::Generator::wepTiers()) {
		if (g_observedCategory == tier) weaponTier = true;
	}
	check(weaponTier, "the WEAPON branch selected a melee-weapon tier");

	// ARMOR: Generator.randomArmor(5) selects from the ARMOR category.
	golem->lootCategory = items::Generator::Category::ARMOR;
	g_observedSelections = 0;
	watabou::Random::pushGenerator(0x60101);
	const spd::Ref<items::Item> armorLoot = golem->createLoot();
	watabou::Random::popGenerator();

	checkEq(count, 2, "createLoot increments GOLEM_EQUIP.count again");
	check(armorLoot == nullptr,
	      "the selection observer suppressed armor construction");
	checkEq(g_observedSelections, 1,
	        "the ARMOR branch reached Generator once");
	check(g_observedCategory == items::Generator::Category::ARMOR,
	      "the non-WEAPON branch uses the ARMOR category");

	items::Generator::setSelectionObserverForTest(nullptr);
	count = saved;
}

// ---------------------------------------------------------------------------
// 7. Save round-trip and act()'s cooldown decrements
// ---------------------------------------------------------------------------

void testSaveAndAct() {
	{
		resetWorld();
		const auto golem = spd::makeRef<mobs::Golem>();
		golem->teleporting = true;
		golem->selfTeleCooldown = 17;
		golem->enemyTeleCooldown = 5;

		spd::Bundle bundle;
		golem->storeInBundle(bundle);
		check(bundle.contains("teleporting"),
		      "Golem writes the teleporting key");
		check(bundle.contains("self_cooldown"),
		      "Golem writes the self_cooldown key");
		check(bundle.contains("enemy_cooldown"),
		      "Golem writes the enemy_cooldown key");
		check(bundle.getBoolean("teleporting"),
		      "teleporting value is Java's");
		checkEq(bundle.getInt("self_cooldown"), 17,
		        "self_cooldown value is Java's");
		checkEq(bundle.getInt("enemy_cooldown"), 5,
		        "enemy_cooldown value is Java's");

		const auto restored = spd::makeRef<mobs::Golem>();
		check(!restored->teleporting, "a fresh Golem starts not teleporting");
		checkEq(restored->selfTeleCooldown, 0,
		        "a fresh Golem starts at self cooldown 0");
		checkEq(restored->enemyTeleCooldown, 0,
		        "a fresh Golem starts at enemy cooldown 0");
		restored->restoreFromBundle(bundle);
		check(restored->teleporting, "teleporting round-trips");
		checkEq(restored->selfTeleCooldown, 17, "self_cooldown round-trips");
		checkEq(restored->enemyTeleCooldown, 5,
		        "enemy_cooldown round-trips");
	}

	{
		// A 21x21 floor keeps an interior source's 8-cell field of view inside
		// the map (same reason as test_dm200).
		const auto level = openLevel(21, 21);
		const auto golem = spd::makeRef<mobs::Golem>();
		golem->pos = 10 + 10 * 21;
		golem->fieldOfView.assign(static_cast<size_t>(level->length()), 0);
		golem->selfTeleCooldown = 5;
		golem->enemyTeleCooldown = 3;
		golem->act();
		checkEq(golem->selfTeleCooldown, 4, "Golem::act decrements self cooldown");
		checkEq(golem->enemyTeleCooldown, 2,
		        "Golem::act decrements enemy cooldown");
	}
}

// ---------------------------------------------------------------------------
// 8. selfTeleport
// ---------------------------------------------------------------------------

void testSelfTeleport() {
	const auto level = openLevel(8, 8);
	const auto golem = spd::makeRef<mobs::Golem>();
	// Interior cells: the perimeter is solid and not openSpace.
	golem->pos = 9;  // (1,1)
	golem->selfTeleCooldown = 0;

	check(golem->selfTeleport(27),  // (3,3), empty and open
	      "selfTeleport into an open empty cell succeeds");
	checkEq(golem->pos, 27, "selfTeleport moved the Golem");
	checkEq(golem->selfTeleCooldown, 100,
	        "selfTeleport arms the 100-turn cooldown");

	// A PinCushion double is detached before the move.
	const auto pin = attachNamed(*golem, kPinCushion);
	check(golem->buff(kPinCushion) != nullptr,
	      "the PinCushion double is attached");
	check(golem->selfTeleport(19),  // (3,2), empty and open
	      "selfTeleport with a PinCushion still succeeds");
	check(golem->buff(kPinCushion) == nullptr,
	      "selfTeleport detached the PinCushion");
	// Buff.detach() does not clear the target field in Java; neither does it
	// here, so a future "cleanup" that nulls it would be a behaviour change.
	check(pin->target == golem.get(),
	      "detach leaves the target field as Java does");

	// Occupied cell.
	golem->selfTeleCooldown = 0;
	const auto blocker = spd::makeRef<TestEnemy>();
	blocker->pos = 28;
	actors::Actor::add(blocker);
	check(!golem->selfTeleport(28),
	      "selfTeleport refuses a cell occupied by a char");
	checkEq(golem->selfTeleCooldown, 0,
	        "a failed selfTeleport leaves the cooldown alone");

	// Non-open cell: an interior wall.
	level->map[2 + 2 * 8] = game::levels::Terrain::WALL;
	level->buildFlagMaps();
	check(!golem->selfTeleport(2 + 2 * 8),
	      "selfTeleport refuses a non-openSpace cell");
}

// ---------------------------------------------------------------------------
// 9. teleportEnemy
// ---------------------------------------------------------------------------

void testTeleportEnemy() {
	openLevel(9, 9);
	const auto golem = spd::makeRef<mobs::Golem>();
	golem->pos = 40;  // (4,4)
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 10;  // (1,1): an interior corner
	enemy->HP = enemy->HT = 100;
	actors::Actor::add(enemy);
	golem->enemy = enemy.get();
	golem->enemyTeleCooldown = 0;

	golem->teleportEnemy();

	// The eight neighbours of (4,4); (5,5) = 50 is farthest from (1,1).
	checkEq(enemy->pos, 50,
	        "teleportEnemy moved the target to the farthest free neighbour");
	checkEq(golem->enemyTeleCooldown, 20,
	        "teleportEnemy arms the 20-turn cooldown");
	check(golem->cooldown() == 1.0f, "teleportEnemy spends TICK");

	// MagicImmune vetoes the move, but the cooldown is still armed.
	enemy->pos = 10;
	attachNamed(*enemy, kMagicImmune);
	golem->teleportEnemy();
	checkEq(enemy->pos, 10, "MagicImmune keeps the target in place");
	checkEq(golem->enemyTeleCooldown, 20,
	        "the cooldown is armed even when MagicImmune vetoes");
}

// ---------------------------------------------------------------------------
// 10. canTele
// ---------------------------------------------------------------------------

void testCanTele() {
	const auto level = openLevel(8, 8);
	const auto golem = spd::makeRef<mobs::Golem>();
	golem->pos = 9;  // (1,1)
	golem->enemyTeleCooldown = 0;

	check(golem->canTele(27), "canTele true across an open floor");

	golem->enemyTeleCooldown = 5;
	check(!golem->canTele(27), "canTele false while the enemy teleport cools");

	golem->enemyTeleCooldown = 0;

	// A sealed one-cell pocket around (2,2): the flood from it cannot reach
	// the Golem at (5,5).
	const char* const rows[] = {
		"########",
		"####...#",
		"##.#...#",
		"####...#",
		"#......#",
		"#......#",
		"#......#",
		"########",
	};
	testmobs::applyMap(*level, rows);
	golem->pos = 5 + 5 * 8;
	check(!golem->canTele(2 + 2 * 8),
	      "canTele false when the target is sealed off");
}

// ---------------------------------------------------------------------------
// 11-13. The Wandering / Hunting states
// ---------------------------------------------------------------------------

// 9x9 with a sealed 2x2 pocket at (4,4)-(5,5): reachable by neither
// Mob.getCloser nor a target swap, but still openSpace (so selfTeleport can
// land there).
const char* const kSealedRows[] = {
	"#########",
	"#.......#",
	"#.......#",
	"#..####.#",
	"#..#..#.#",
	"#..#..#.#",
	"#..####.#",
	"#.......#",
	"#########",
};

void testWanderingSelfTeleport() {
	const auto level = openLevel(9, 9);
	testmobs::applyMap(*level, kSealedRows);

	const auto golem = spd::makeRef<mobs::Golem>();
	golem->pos = 10;          // (1,1), the open region
	golem->target = 40;       // (4,4), inside the sealed pocket
	golem->selfTeleCooldown = 0;
	golem->teleporting = false;
	// getCloser() passes fieldOfView to Dungeon.findPath(), which indexes it.
	golem->fieldOfView.assign(static_cast<size_t>(level->length()), 0);

	check(golem->WANDERING->act(false, false),
	      "Wandering act still returns true");
	check(golem->teleporting,
	      "an unreachable target schedules the self-teleport");
	check(golem->cooldown() == 2.0f,
	      "the Wandering self-teleport branch spends 2*TICK");

	// The next act() performs the teleport and arms the cooldown.
	const bool acted = golem->act();
	checkEq(golem->pos, 40, "act() teleported the Golem to its target");
	checkEq(golem->selfTeleCooldown, 100,
	        "act() armed the 100-turn self cooldown");
	check(!golem->teleporting, "act() cleared the teleport flag");
	check(acted, "the teleport act() returns true");
	check(golem->cooldown() == 3.0f,
	      "the teleport turn spent one more TICK");

	// Cooldown gate: no self-teleport while the cooldown runs.
	golem->pos = 10;
	golem->target = 40;
	golem->selfTeleCooldown = 5;
	golem->teleporting = false;
	golem->WANDERING->act(false, false);
	check(!golem->teleporting,
	      "a running self cooldown takes the plain wander branch");

	// Boss-level gate.
	golem->pos = 10;
	golem->target = 40;
	golem->selfTeleCooldown = 0;
	golem->teleporting = false;
	game::Dungeon::depth = 5;
	golem->WANDERING->act(false, false);
	check(!golem->teleporting,
	      "a boss level takes the plain wander branch");
	game::Dungeon::depth = 0;
}

void testHuntingTeleport() {
	// 103x3 with both chars on the interior row, 100 cells apart:
	// Int(100/100) == Int(1) == 0, so the teleport branch is deterministic.
	constexpr int w = 103;
	const auto level = openLevel(w, 3);
	const auto golem = spd::makeRef<mobs::Golem>();
	golem->pos = 1 * w + 1;  // (1,1)
	golem->fieldOfView.assign(static_cast<size_t>(level->length()), 0);
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 1 * w + 101;  // (101,1)
	enemy->HP = enemy->HT = 100;
	actors::Actor::add(enemy);
	golem->enemy = enemy.get();
	golem->enemyTeleCooldown = 0;

	const bool result = golem->HUNTING->act(true, false);
	check(result, "the Hunting teleport turn returns true");
	checkEq(golem->target, 1 * w + 101, "Hunting recorded the target");
	check(golem->enemySeen, "Hunting marked the enemy seen");
	checkEq(enemy->pos, 1 * w + 2,
	        "the target moved to the only free passable neighbour");
	checkEq(golem->enemyTeleCooldown, 20,
	        "Hunting armed the enemy teleport cooldown");
	(void)level;
}

// Exposes the protected shadow so the tail can be driven without a full AI.
class ExposedGolemHunting : public mobs::Golem::Hunting {
public:
	explicit ExposedGolemHunting(mobs::Golem& g) : mobs::Golem::Hunting(g) {}
	bool callHandleUnreachable(bool enemyInFOV, bool justAlerted) {
		return handleUnreachableTarget(enemyInFOV, justAlerted);
	}
};

void testHandleUnreachableTarget() {
	const auto level = openLevel(9, 9);
	const auto golem = spd::makeRef<mobs::Golem>();
	golem->pos = 40;  // (4,4)
	golem->fieldOfView.assign(static_cast<size_t>(level->length()), 0);
	golem->state = golem->WANDERING;
	golem->selfTeleCooldown = 0;
	golem->teleporting = false;
	golem->target = -1;

	ExposedGolemHunting hunting(*golem);
	check(hunting.callHandleUnreachable(true, false),
	      "handleUnreachableTarget returns the base result (true)");
	check(golem->target != -1,
	      "the WANDERING state re-rolled the target");
	const bool guard =
		!game::Dungeon::bossLevel() && golem->target != golem->pos &&
		golem->selfTeleCooldown <= 0;
	check(golem->teleporting == guard,
	      "the self-teleport is set exactly when Java's guard passes");

	// Not WANDERING: the target is left alone.
	golem->state = golem->HUNTING;
	golem->teleporting = false;
	golem->target = 12345;
	golem->selfTeleCooldown = 0;
	hunting.callHandleUnreachable(true, false);
	checkEq(golem->target, 12345,
	        "a non-WANDERING state does not re-roll the target");
	check(!golem->teleporting,
	      "a non-WANDERING state schedules no self-teleport");

	// Boss level: no self-teleport.
	golem->state = golem->WANDERING;
	golem->teleporting = false;
	golem->target = -1;
	game::Dungeon::depth = 5;
	hunting.callHandleUnreachable(true, false);
	check(!golem->teleporting,
	      "a boss level schedules no self-teleport");
	game::Dungeon::depth = 0;
}

// ---------------------------------------------------------------------------
// 14. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force the Golem TU into this link: its static registration lives there.
	const auto probe = spd::makeRef<mobs::Golem>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kGolemName);
	check(raw != nullptr, "Golem is registered");
	if (raw == nullptr) return;
	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), kGolemName) == 0,
	      "the registry built a Golem");
	asMob->maxLvl = 42;

	spd::Bundle parent;
	parent.putBundlable("mob", asMob);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "the Golem registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	auto* const restored = static_cast<mobs::Mob*>(raw2);
	checkEq(restored->maxLvl, 42, "a Golem bundle field round-trips");
	checkEq(restored->HT, 120, "the restored Golem's HT");
}

// ---------------------------------------------------------------------------
// 15. rollToDropLoot: Imp.Quest.oldProcess then Mob's loot roll
// ---------------------------------------------------------------------------

void testRollToDropLoot() {
	resetWorld();
	mobs::npcs::Imp::Quest::reset();
	const auto golem = spd::makeRef<mobs::Golem>();

	// An over-levelled hero makes Mob::rollToDropLoot() return right after
	// Golem's Imp hook, so the test pins "no refusal, no RNG draw".
	game::Dungeon::hero = spd::makeRef<hero::Hero>();
	game::Dungeon::hero->lvl = golem->maxLvl + 3;

	const int64_t seed = 0x601e311;
	watabou::Random::pushGenerator(seed);
	golem->rollToDropLoot();
	const int32_t after = watabou::Random::NormalIntRange(0, 1000);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t control = watabou::Random::NormalIntRange(0, 1000);
	watabou::Random::popGenerator();

	checkEq(after, control,
	        "rollToDropLoot with an over-levelled hero consumes no RNG");
	game::Dungeon::hero = nullptr;
}

// ---------------------------------------------------------------------------
// 16. Fatal paths -- re-exec'd child only
// ---------------------------------------------------------------------------

void caseTeleportEnemyNullEnemy() {
	openLevel();
	const auto golem = spd::makeRef<mobs::Golem>();
	golem->enemy = nullptr;
	golem->teleportEnemy();
}

void caseSelfTeleportOutOfRange() {
	openLevel();
	const auto golem = spd::makeRef<mobs::Golem>();
	golem->pos = 9;
	golem->selfTeleport(10000);
}

void caseActTeleportNoLevel() {
	resetWorld();
	const auto golem = spd::makeRef<mobs::Golem>();
	golem->target = 0;
	golem->teleporting = true;
	golem->act();
}

void caseTeleportHeroGuard() {
	openLevel(9, 9);
	const auto golem = spd::makeRef<mobs::Golem>();
	golem->pos = 10;  // (1,1)
	const auto hero = spd::makeRef<hero::Hero>();
	hero->pos = 70;  // (7,7)
	actors::Actor::add(hero);
	golem->enemy = hero.get();
	golem->teleportEnemy();
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"teleport-enemy-null", caseTeleportEnemyNullEnemy},
	{"self-teleport-out-of-range", caseSelfTeleportOutOfRange},
	{"act-teleport-no-level", caseActTeleportNoLevel},
	{"teleport-hero-guard", caseTeleportHeroGuard},
};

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
	testLootChoice();
	testDamageRoll();
	testAttackSkillAndDrRoll();
	testLootChance();
	testCreateLoot();
	testSaveAndAct();
	testSelfTeleport();
	testTeleportEnemy();
	testCanTele();
	testWanderingSelfTeleport();
	testHuntingTeleport();
	testHandleUnreachableTarget();
	testRegistryRoundTrip();
	testRollToDropLoot();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		++g_failures;
	} else {
		g_failures += runParent(exe);
	}

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
