// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM200
// and DM201.
//
// WHAT THIS PINS (DM200.java v4.0.3, 188 lines; DM201.java 132 lines)
//  1. DM200's instance initializer (:40-56): HP = HT = 80, defenseSkill 12,
//     EXP 9, maxLvl 17, a WEAPON-or-ARMOR lootCategory, lootChance 0.2f,
//     INORGANIC + LARGE, DM200Sprite, ENEMY alignment, a replaced HUNTING and
//     the dotted class name. The loot category is exactly
//     Random.oneOf(WEAPON, ARMOR): one Int(2) draw, replayed under a seed.
//  2. DM200 damageRoll(): exactly one NormalIntRange(10,25) per call.
//  3. DM200 attackSkill(nullptr) == 20.
//  4. DM200 drRoll(): Char::drRoll() FIRST, then NormalIntRange(0,8).
//  5. DM200 lootChance(): 0.2f * (1/3f)^DM200_EQUIP.count.
//  6. DM200 createLoot(): DM200_EQUIP.count++ and the WEAPON branch goes
//     through randomWeapon(4, true) (a melee-weapon tier) while every other
//     slot goes through randomArmor(4) (the ARMOR category). The Generator
//     selection observer suppresses construction, so no item class is needed.
//  7. The vent_cooldown save key round-trips and act() decrements it.
//  8. canVent(): false while venting cools down, true across an open floor,
//     false when the target is sealed off.
//  9. The vent itself: on a 103x3 open floor with both ends on the interior
//     row, distance == 100 and the Int(100/distance) roll is Int(1) == 0, so
//     DM200::Hunting zaps deterministically. The ToxicGas blob is seeded along
//     the whole Ballistica path (20 per cell) plus 100 at the collision cell,
//     and ventCooldown becomes 30. onZapComplete() does the same and calls
//     next().
// 10. DM201's initializer (:37-45): HP = HT = 120, IMMOVABLE inherited on top
//     of DM200's INORGANIC + LARGE, DM201Sprite, its own HUNTING, and the
//     inherited DM200 stats it does not touch.
// 11. DM201 damageRoll(): exactly one NormalIntRange(15,25) per call.
// 12. DM201 damage()/threatened (:54-63): no enemy threatens; an adjacent
//     enemy plus an adjacent Char source does not; a far Char source or a far
//     enemy does; a Corruption source never does.
// 13. DM201 canVent() is false through both DM201 and a DM200 base reference
//     (a real virtual override); getCloser/getFurther are false when called
//     directly (they are C++ SHADOWS of the non-virtual Mob methods, see
//     DM201.h -- the AI cannot dispatch to them).
// 14. DM201 rollToDropLoot()'s hero guard: an over-levelled hero returns
//     before any RNG draw. (Past it the MetalShard drop is real since Wave 56;
//     only the guard is pinned here.)
// 15. The vent_cooldown key round-trips through DM201 too (inherited).
// 16. DM201::zap() seeds CorrosiveGas exactly like Java: 15 on the enemy cell,
//     5 on every non-solid neighbour (all eight on an open interior cell),
//     each blob set to strength 8, and `threatened` is cleared.
// 17. Both dotted names are registered, so Bundle can rebuild either mob.
// 18. Fatal paths, covered by re-exec only: DM200's null-enemy zap and
//     DM201's null-hero loot roll.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/CorrosiveGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM200.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM201.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/watabou/utils/PathFinder.h"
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
namespace blobs = actors::blobs;
namespace hero = actors::hero;
namespace items = game::items;
namespace mobs = actors::mobs;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestLevel;

const char* const kDM200Name =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM200";
const char* const kDM201Name =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM201";
const char* const kToxicGasName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kCorrosiveGasName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas";
const char* const kCorruptionName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption";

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

spd::Ref<TestLevel> openLevel(int w = 8, int h = 8) {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, w, h);
	game::Dungeon::level = level;
	return level;
}

// ---------------------------------------------------------------------------
// 1. DM200 constructor defaults
// ---------------------------------------------------------------------------

void testDM200Defaults() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM200>();

	checkEq(dm->HP, 80, "DM200 HP");
	checkEq(dm->HT, 80, "DM200 HT");
	checkEq(dm->defenseSkill_, 12, "DM200 defenseSkill field");
	checkEq(dm->EXP, 9, "DM200 EXP");
	checkEq(dm->maxLvl, 17, "DM200 maxLvl");
	check(dm->loot == nullptr, "DM200 loot Class slot stays null");
	check(dm->lootCategory.has_value(), "DM200 chose a loot category");
	if (dm->lootCategory.has_value()) {
		check(*dm->lootCategory == items::Generator::Category::WEAPON ||
		          *dm->lootCategory == items::Generator::Category::ARMOR,
		      "DM200 loot category is WEAPON or ARMOR");
	}
	checkBits(dm->lootChance_, bits(0.2f), "DM200 lootChance field is 0.2f");
	check(dm->properties().contains(actors::Char::Property::INORGANIC),
	      "DM200 has the INORGANIC property");
	check(dm->properties().contains(actors::Char::Property::LARGE),
	      "DM200 has the LARGE property");
	check(!dm->properties().contains(actors::Char::Property::IMMOVABLE),
	      "a plain DM200 is not IMMOVABLE");
	check(dm->spriteClass != nullptr &&
	          std::strcmp(dm->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "DM200Sprite") == 0,
	      "DM200 spriteClass is DM200Sprite");
	check(dm->alignment == actors::Char::Alignment::ENEMY,
	      "DM200 alignment ENEMY (Mob's constructor)");
	check(dm->HUNTING != nullptr, "DM200 has a HUNTING state");
	check(std::strcmp(dm->javaClassName(), kDM200Name) == 0,
	      "DM200 javaClassName");
}

// The constructor's single Int(2) draw, in Java's WEAPON-then-ARMOR order.
void testDM200LootChoice() {
	const int64_t seed = 0x0d200100;

	watabou::Random::pushGenerator(seed);
	const int32_t index = watabou::Random::Int(2);
	const int32_t nextExpected = watabou::Random::Int(1000);
	watabou::Random::popGenerator();

	resetWorld();
	watabou::Random::pushGenerator(seed);
	const auto dm = spd::makeRef<mobs::DM200>();
	const int32_t nextGot = watabou::Random::Int(1000);
	watabou::Random::popGenerator();

	const items::Generator::Category expected =
		index == 0 ? items::Generator::Category::WEAPON
		           : items::Generator::Category::ARMOR;
	check(dm->lootCategory.has_value() && *dm->lootCategory == expected,
	      "lootCategory is exactly Random.oneOf(WEAPON, ARMOR)");
	checkEq(nextGot, nextExpected,
	        "the constructor consumes exactly one Int(2) draw");
}

// ---------------------------------------------------------------------------
// 2. DM200 damageRoll
// ---------------------------------------------------------------------------

void testDM200DamageRoll() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM200>();
	const int64_t seed = 0x5eedd200;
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
	for (const int32_t v : first) inRange = inRange && v >= 10 && v <= 25;
	check(inRange, "DM200 damageRoll stays in [10,25] over 200 draws");
	check(first == second, "DM200 damageRoll is deterministic under one seed");

	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(10, 25));
	}
	watabou::Random::popGenerator();
	check(first == expected,
	      "DM200 damageRoll is exactly NormalIntRange(10,25)");
}

// ---------------------------------------------------------------------------
// 3-4. DM200 attackSkill and drRoll draw order
// ---------------------------------------------------------------------------

void testDM200AttackSkillAndDrRoll() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM200>();

	checkEq(dm->attackSkill(nullptr), 20, "DM200 attackSkill(null)");

	const int64_t seed = 0x0d200d20;
	watabou::Random::pushGenerator(seed);
	const int32_t base = dm->Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 8);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = dm->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	checkEq(got, base + extra,
	        "DM200 drRoll = Char::drRoll() then NormalIntRange(0,8)");
	checkEq(nextGot, nextExpected,
	        "DM200 drRoll consumes exactly the base and extra draws");
	check(got >= base, "DM200 drRoll is at least the Char base roll");
}

// ---------------------------------------------------------------------------
// 5. DM200 lootChance scaling
// ---------------------------------------------------------------------------

void testDM200LootChance() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM200>();
	int& count = game::Dungeon::LimitedDrops::DM200_EQUIP.count;
	const int saved = count;

	const double third = static_cast<double>(1.0f / 3.0f);
	for (int c = 0; c <= 3; c++) {
		count = c;
		const float factor =
			static_cast<float>(std::pow(third, static_cast<double>(c)));
		checkBits(dm->lootChance(), bits(0.2f * factor),
		          "lootChance = 0.2f * (1/3f)^DM200_EQUIP.count");
	}

	count = saved;
}

// ---------------------------------------------------------------------------
// 6. DM200 createLoot
// ---------------------------------------------------------------------------

items::Generator::Category g_observedCategory =
	items::Generator::Category::GOLD;
int g_observedSelections = 0;

void observeSelection(items::Generator::Category cat, const char*, int) {
	g_observedCategory = cat;
	++g_observedSelections;
}

void testDM200CreateLoot() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM200>();
	int& count = game::Dungeon::LimitedDrops::DM200_EQUIP.count;
	const int saved = count;
	count = 0;

	items::Generator::setSelectionObserverForTest(&observeSelection);

	// WEAPON: Generator.randomWeapon(4, true) selects a melee-weapon tier.
	dm->lootCategory = items::Generator::Category::WEAPON;
	g_observedSelections = 0;
	watabou::Random::pushGenerator(0x10070);
	const spd::Ref<items::Item> weaponLoot = dm->createLoot();
	watabou::Random::popGenerator();

	checkEq(count, 1, "createLoot increments DM200_EQUIP.count");
	check(weaponLoot == nullptr,
	      "the selection observer suppressed weapon construction");
	checkEq(g_observedSelections, 1,
	        "the WEAPON branch reached Generator once");
	bool weaponTier = false;
	for (const items::Generator::Category tier :
	     items::Generator::wepTiers()) {
		if (g_observedCategory == tier) weaponTier = true;
	}
	check(weaponTier, "the WEAPON branch selected a melee-weapon tier");

	// ARMOR: Generator.randomArmor(4) selects from the ARMOR category.
	dm->lootCategory = items::Generator::Category::ARMOR;
	g_observedSelections = 0;
	watabou::Random::pushGenerator(0x10071);
	const spd::Ref<items::Item> armorLoot = dm->createLoot();
	watabou::Random::popGenerator();

	checkEq(count, 2, "createLoot increments DM200_EQUIP.count again");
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
// 7. DM200 vent_cooldown save + act decrement
// ---------------------------------------------------------------------------

void testDM200VentCooldownSaveAndAct() {
	{
		resetWorld();
		const auto dm = spd::makeRef<mobs::DM200>();
		dm->ventCooldown = 17;

		spd::Bundle bundle;
		dm->storeInBundle(bundle);
		check(bundle.contains("vent_cooldown"),
		      "DM200 writes vent_cooldown");
		checkEq(bundle.getInt("vent_cooldown"), 17,
		        "vent_cooldown value is Java's");

		const auto restored = spd::makeRef<mobs::DM200>();
		checkEq(restored->ventCooldown, 0, "a fresh DM200 starts at 0");
		restored->restoreFromBundle(bundle);
		checkEq(restored->ventCooldown, 17, "vent_cooldown round-trips");
	}

	{
		// A 21x21 floor keeps an interior source's 8-cell field of view inside
		// the map. On a smaller map ShadowCaster scans past the edge and clears
		// the field of view (Java catches the exception and does the same).
		const auto level = openLevel(21, 21);
		const auto dm = spd::makeRef<mobs::DM200>();
		dm->pos = 10 + 10 * 21;
		dm->fieldOfView.assign(static_cast<size_t>(level->length()), 0);
		dm->ventCooldown = 5;
		dm->act();
		checkEq(dm->ventCooldown, 4, "DM200::act decrements ventCooldown");
	}
}

// ---------------------------------------------------------------------------
// 8. DM200 canVent
// ---------------------------------------------------------------------------

void testDM200CanVent() {
	const auto level = openLevel();
	const auto dm = spd::makeRef<mobs::DM200>();
	// (1,1) is interior. buildFlagMaps() makes the perimeter solid, so a
	// border source is unreachable by the distance flood and canVent is false.
	dm->pos = 1 + 1 * 8;

	dm->ventCooldown = 0;
	check(dm->canVent(27), "canVent true across an open floor");

	dm->ventCooldown = 5;
	check(!dm->canVent(27), "canVent false while the vent is cooling down");

	dm->ventCooldown = 0;

	// A sealed one-cell pocket around (2,2): the flood from it cannot reach
	// the DM200 at (5,5).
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
	dm->pos = 5 + 5 * 8;
	check(!dm->canVent(2 + 2 * 8),
	      "canVent false when the target is sealed off");
}

// ---------------------------------------------------------------------------
// 9. DM200 vent through Hunting + onZapComplete
// ---------------------------------------------------------------------------

// A 103x3 open floor with the source and target on the interior row (y = 1),
// 100 cells apart. distance == 100, so Int(100/100) == Int(1) == 0 and the vent
// branch is deterministic without a luck-based seed. The source and target must
// be interior: Level::insideMap() excludes the top/bottom rows and the left and
// right columns, and Ballistica's walk stops at the first cell outside it (a
// 1-row map has no interior at all, so the walk never starts).
constexpr int kVentWidth = 103;
constexpr int kVentSource = 1 * kVentWidth + 1;    // (1,1)
constexpr int kVentTarget = 1 * kVentWidth + 101;  // (101,1), 100 cells away

spd::Ref<TestLevel> ventWorld() {
	const auto level = openLevel(kVentWidth, 3);
	return level;
}

void checkVentGas(const spd::Ref<TestLevel>& level) {
	spd::Class* const toxicGas = spd::findClass(kToxicGasName);
	check(toxicGas != nullptr, "ToxicGas is registered");
	if (toxicGas == nullptr) return;

	const spd::Ref<blobs::Blob> gas = level->blobs.get(toxicGas);
	check(gas != nullptr, "the vent seeded a ToxicGas blob");
	if (gas == nullptr) return;

	// 101 path cells * 20 + 100 at the collision cell (the target).
	checkEq(gas->volume, 2120, "the gas volume is the full path + target");
	checkEq(gas->cur[kVentSource], 20, "the source cell holds 20");
	checkEq(gas->cur[kVentSource + 50], 20, "a mid-path cell holds 20");
	checkEq(gas->cur[kVentTarget], 120, "the collision cell holds 20 + 100");
}

void testDM200Vent() {
	{
		const auto level = ventWorld();
		const auto dm = spd::makeRef<mobs::DM200>();
		dm->pos = kVentSource;
		dm->ventCooldown = 0;
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = kVentTarget;
		dm->enemy = enemy.get();

		auto* const hunting =
			static_cast<mobs::DM200::Hunting*>(dm->HUNTING.get());
		const bool result = hunting->act(true, false);

		check(result, "the vent turn returns true");
		checkEq(dm->ventCooldown, 30, "zap sets ventCooldown to 30");
		checkEq(dm->target, kVentTarget, "Hunting recorded the target");
		check(dm->enemySeen, "Hunting marked the enemy as seen");
		checkVentGas(level);
	}

	{
		const auto level = ventWorld();
		const auto dm = spd::makeRef<mobs::DM200>();
		dm->pos = kVentSource;
		dm->ventCooldown = 0;
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = kVentTarget;
		dm->enemy = enemy.get();

		dm->onZapComplete();

		checkEq(dm->ventCooldown, 30,
		        "onZapComplete goes through zap (cooldown 30)");
		checkVentGas(level);
	}
}

// ---------------------------------------------------------------------------
// 10. DM201 constructor defaults
// ---------------------------------------------------------------------------

void testDM201Defaults() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM201>();

	checkEq(dm->HP, 120, "DM201 HP");
	checkEq(dm->HT, 120, "DM201 HT");
	// Inherited from DM200 untouched.
	checkEq(dm->defenseSkill_, 12, "DM201 inherits defenseSkill 12");
	checkEq(dm->EXP, 9, "DM201 inherits EXP 9");
	checkEq(dm->maxLvl, 17, "DM201 inherits maxLvl 17");
	check(dm->loot == nullptr, "DM201 loot Class slot stays null");
	check(dm->lootCategory.has_value(), "DM201 inherited a loot category");
	checkBits(dm->lootChance_, bits(0.2f),
	          "DM201 inherited lootChance 0.2f");
	check(dm->properties().contains(actors::Char::Property::IMMOVABLE),
	      "DM201 has the IMMOVABLE property");
	check(dm->properties().contains(actors::Char::Property::INORGANIC),
	      "DM201 keeps INORGANIC");
	check(dm->properties().contains(actors::Char::Property::LARGE),
	      "DM201 keeps LARGE");
	check(dm->spriteClass != nullptr &&
	          std::strcmp(dm->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "DM201Sprite") == 0,
	      "DM201 spriteClass is DM201Sprite");
	check(dm->alignment == actors::Char::Alignment::ENEMY,
	      "DM201 alignment ENEMY (Mob's constructor)");
	check(dm->HUNTING != nullptr, "DM201 has a HUNTING state");
	check(std::strcmp(dm->javaClassName(), kDM201Name) == 0,
	      "DM201 javaClassName");
}

// ---------------------------------------------------------------------------
// 11. DM201 damageRoll
// ---------------------------------------------------------------------------

void testDM201DamageRoll() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM201>();
	const int64_t seed = 0x5eedd201;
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
	for (const int32_t v : first) inRange = inRange && v >= 15 && v <= 25;
	check(inRange, "DM201 damageRoll stays in [15,25] over 200 draws");
	check(first == second, "DM201 damageRoll is deterministic under one seed");

	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(15, 25));
	}
	watabou::Random::popGenerator();
	check(first == expected,
	      "DM201 damageRoll is exactly NormalIntRange(15,25)");
}

// ---------------------------------------------------------------------------
// 12. DM201 damage()/threatened
// ---------------------------------------------------------------------------

void testDM201Threatened() {
	openLevel(9, 9);
	const auto dm = spd::makeRef<mobs::DM201>();
	dm->pos = 40;
	dm->HP = 1000;
	dm->HT = 1000;

	const auto nearEnemy = spd::makeRef<TestEnemy>();
	nearEnemy->pos = 41;
	const auto farEnemy = spd::makeRef<TestEnemy>();
	farEnemy->pos = 0;

	// No enemy: a hit threatens even from an adjacent source.
	dm->enemy = nullptr;
	dm->threatened = false;
	dm->damage(1, actors::Char::DamageSource(*nearEnemy));
	check(dm->threatened, "no enemy: a hit threatens");

	// Adjacent enemy and adjacent Char source: nothing threatens.
	dm->enemy = nearEnemy.get();
	dm->threatened = false;
	dm->damage(1, actors::Char::DamageSource(*nearEnemy));
	check(!dm->threatened,
	      "adjacent enemy + adjacent source do not threaten");

	// Adjacent enemy, far Char source: threatens.
	dm->threatened = false;
	dm->damage(1, actors::Char::DamageSource(*farEnemy));
	check(dm->threatened, "a far Char source threatens");

	// Far enemy, adjacent Char source: threatens.
	dm->enemy = farEnemy.get();
	dm->threatened = false;
	dm->damage(1, actors::Char::DamageSource(*nearEnemy));
	check(dm->threatened, "a far enemy threatens");

	// A Corruption source is ignored entirely.
	dm->threatened = false;
	dm->damage(1, actors::Char::DamageSource(kCorruptionName));
	check(!dm->threatened, "a Corruption source never threatens");

	check(dm->HP < 1000, "the damages still reached Char::damage");
}

// ---------------------------------------------------------------------------
// 13. DM201 canVent (virtual) and getCloser/getFurther (shadows)
// ---------------------------------------------------------------------------

void testDM201MovementOverrides() {
	openLevel();
	const auto dm = spd::makeRef<mobs::DM201>();

	check(!dm->canVent(27), "DM201::canVent is false");
	// Through the DM200 base the call is still virtual: this proves the
	// override, not just a same-named member.
	mobs::DM200& base = *dm;
	check(!base.canVent(27),
	      "canVent dispatches to DM201's override through DM200&");

	check(!dm->getCloser(27),
	      "DM201::getCloser is false (a direct call; see DM201.h)");
	check(!dm->getFurther(27),
	      "DM201::getFurther is false (a direct call; see DM201.h)");
}

// ---------------------------------------------------------------------------
// 14. DM201 rollToDropLoot: the hero-level guard
// ---------------------------------------------------------------------------

void testDM201LootGuard() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM201>();

	void (mobs::DM201::*overridePtr)() = &mobs::DM201::rollToDropLoot;
	check(overridePtr != nullptr, "rollToDropLoot is DM201's override");

	game::Dungeon::hero = spd::makeRef<hero::Hero>();
	game::Dungeon::hero->lvl = dm->maxLvl + 3;

	const int64_t seed = 0x0d20110;
	watabou::Random::pushGenerator(seed);
	dm->rollToDropLoot();
	const int32_t after = watabou::Random::NormalIntRange(0, 1000);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t control = watabou::Random::NormalIntRange(0, 1000);
	watabou::Random::popGenerator();

	checkEq(after, control,
	        "an over-levelled hero returns before any RNG draw");
	game::Dungeon::hero = nullptr;
}

// ---------------------------------------------------------------------------
// 15. DM201 inherits the vent_cooldown save
// ---------------------------------------------------------------------------

void testDM201InheritedSave() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM201>();
	dm->ventCooldown = 9;

	spd::Bundle bundle;
	dm->storeInBundle(bundle);
	check(bundle.contains("vent_cooldown"),
	      "DM201 writes the inherited vent_cooldown");

	const auto restored = spd::makeRef<mobs::DM201>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->ventCooldown, 9,
	        "DM201 vent_cooldown round-trips");
}

// ---------------------------------------------------------------------------
// 16. DM201 zap seeds CorrosiveGas
// ---------------------------------------------------------------------------

void testDM201ZapSeedsCorrosiveGas() {
	// A 9x9 open floor: the enemy stands on an interior cell, so its eight
	// neighbours are interior too and every one is non-solid.
	const auto level = openLevel(9, 9);
	const auto dm = spd::makeRef<mobs::DM201>();
	dm->pos = 4 + 4 * 9;
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 5 + 4 * 9;
	dm->enemy = enemy.get();
	dm->threatened = true;

	dm->onZapComplete();

	check(!dm->threatened, "DM201::zap clears threatened");

	spd::Class* const gasType = spd::findClass(kCorrosiveGasName);
	check(gasType != nullptr, "CorrosiveGas is registered");
	if (gasType == nullptr) return;

	const spd::Ref<blobs::Blob> gas = level->blobs.get(gasType);
	check(gas != nullptr, "DM201::zap seeded a CorrosiveGas blob");
	if (gas == nullptr) return;

	checkEq(gas->cur[enemy->pos], 15, "the target cell holds 15");
	int32_t expectedVolume = 15;
	for (const int32_t i : watabou::PathFinder::NEIGHBOURS8) {
		checkEq(gas->cur[enemy->pos + i], 5, "a neighbour cell holds 5");
		expectedVolume += 5;
	}
	checkEq(gas->volume, expectedVolume,
	        "volume is 15 + 5 per non-solid neighbour");

	spd::Bundle saved;
	gas->storeInBundle(saved);
	checkEq(saved.getInt("strength"), 8,
	        "setStrength(8) reached the blob");
}

// ---------------------------------------------------------------------------
// 17. Registry round-trip for both classes
// ---------------------------------------------------------------------------

void registryRoundTrip(const char* name, int32_t wantHT) {
	spd::Bundlable* const raw = spd::newInstance(name);
	check(raw != nullptr, "the mob name is registered");
	if (raw == nullptr) return;

	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), name) == 0,
	      "the registry built the right mob");
	asMob->maxLvl = 42;

	spd::Bundle parent;
	parent.putBundlable("mob", asMob);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "the registry name resolves from a bundle");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	auto* const restored = static_cast<mobs::Mob*>(raw2);
	checkEq(restored->maxLvl, 42, "a bundle field round-trips");
	checkEq(restored->HT, wantHT, "the restored mob's HT");
	check(std::strcmp(restored->javaClassName(), name) == 0,
	      "the restored mob's class name");
}

void testRegistryRoundTrip() {
	resetWorld();
	// Force both TUs into this link: their static registrations live there.
	const auto probe200 = spd::makeRef<mobs::DM200>();
	const auto probe201 = spd::makeRef<mobs::DM201>();
	(void)probe200;
	(void)probe201;
	// And the ToxicGas/CorrosiveGas registrations the zap paths resolve by
	// name.
	const auto gasProbe = spd::makeRef<blobs::ToxicGas>();
	(void)gasProbe;
	const auto corrosiveProbe = spd::makeRef<blobs::CorrosiveGas>();
	(void)corrosiveProbe;

	registryRoundTrip(kDM200Name, 80);
	registryRoundTrip(kDM201Name, 120);
}

// ---------------------------------------------------------------------------
// 18. Fatal paths -- re-exec'd child only
// ---------------------------------------------------------------------------

void caseDM200ZapNullEnemy() {
	openLevel();
	const auto dm = spd::makeRef<mobs::DM200>();
	dm->enemy = nullptr;
	dm->onZapComplete();
}

void caseDM201LootNullHero() {
	openLevel();
	const auto dm = spd::makeRef<mobs::DM201>();
	game::Dungeon::hero = nullptr;
	dm->rollToDropLoot();
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"dm200-zap-null-enemy", caseDM200ZapNullEnemy},
	{"dm201-loot-null-hero", caseDM201LootNullHero},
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
		// Never rc > 0: Windows aborts are negative NTSTATUS ints.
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

	testDM200Defaults();
	testDM200LootChoice();
	testDM200DamageRoll();
	testDM200AttackSkillAndDrRoll();
	testDM200LootChance();
	testDM200CreateLoot();
	testDM200VentCooldownSaveAndAct();
	testDM200CanVent();
	testDM200Vent();

	testDM201Defaults();
	testDM201DamageRoll();
	testDM201Threatened();
	testDM201MovementOverrides();
	testDM201LootGuard();
	testDM201InheritedSave();
	testDM201ZapSeedsCorrosiveGas();

	testRegistryRoundTrip();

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
