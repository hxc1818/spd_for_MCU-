// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Thief.
//
// WHAT THIS PINS
//  1. The instance initializer: HP/HT 20, defenseSkill 12, EXP 5, maxLvl 11,
//     lootChance 0.03f, null item, the ThiefSprite dotted name, ENEMY
//     alignment, the UNDEAD property and the dotted class name. The single
//     constructor RNG draw (Java's Random.oneOf over RING, ARTIFACT) is
//     replayed so lootCategory is pinned exactly.
//  2. damageRoll(): exactly one NormalIntRange(1,10) draw per call, in range,
//     deterministic -- with the constructor's draw consumed first, since
//     Thief draws once when constructed.
//  3. attackDelay(): bit-exact Mob::attackDelay() * 0.5f.
//  4. speed(): Mob::speed() without an item, bit-exact (5*speed)/6 with one.
//  5. drRoll(): Char::drRoll() first, then NormalIntRange(0,3), nothing else.
//  6. lootChance(): 0.03f * (float)Math.pow(1/3f, THEIF_MISC.count), restored.
//  7. The "item" save key: a registry-known Item round-trips by class, and a
//     null item writes nothing and restores null.
//  8. Registry round-trip through spd::newInstance.
//  9. Wandering::act: HUNTING + item -> FLEEING.
// 10. Fleeing::escaped: the else paths (null item; item but heroFOV true;
//     item, not in FOV, hero closer than 6) all end in WANDERING.
// 11. attackProc() on a non-hero enemy returns Char::attackProc's damage.
//
// REFUSALS (documented here, never called in-process -- they abort):
//   rollToDropLoot() with an item (Level::drop, Honeypot.ShatteredPot),
//   steal() (Belongings::randomUnequipped, quickslot/GLog/Honeypot),
//   defenseProc() while FLEEING (Level::drop), description() with an item
//   (Messages), and Fleeing::escaped()'s respawn branch (randomRespawnCell,
//   sprite, CellEmitter/Speck, GLog; a null hero is Java's NPE).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cmath>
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Thief.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace items = game::items;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestHero;
using testmobs::TestLevel;

const char* const kThiefName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Thief";
const char* const kGoldName =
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

spd::Ref<TestLevel> openLevel() {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

// Thief's `enemy` is protected in Mob, like Java's; a test subclass reaches it
// the way a Java test in the same package would.
class TestThief : public mobs::Thief {
public:
	void setEnemy(actors::Char* e) { enemy = e; }
};

// Frees the protected escaped() for the else-path checks. The respawn branch
// refuses, so it is never entered here.
class ExposedFleeing : public mobs::Thief::Fleeing {
public:
	explicit ExposedFleeing(mobs::Thief& t) : Fleeing(t) {}
	using Fleeing::escaped;
};

// ---------------------------------------------------------------------------
// 1. Constructor defaults and the loot-category draw
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const int64_t seed = 0x7a1e5eed;

	// Java: loot = Random.oneOf(RING, ARTIFACT) is Random.element(array) =
	// array[Random.Int(2)], so the constructor consumes exactly one Int(2).
	watabou::Random::pushGenerator(seed);
	const int32_t expectedIdx = watabou::Random::Int(2);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const auto thief = spd::makeRef<mobs::Thief>();
	watabou::Random::popGenerator();

	checkEq(thief->HP, 20, "Thief HP");
	checkEq(thief->HT, 20, "Thief HT");
	checkEq(thief->defenseSkill_, 12, "Thief defenseSkill field");
	checkEq(thief->EXP, 5, "Thief EXP");
	checkEq(thief->maxLvl, 11, "Thief maxLvl");
	check(thief->item == nullptr, "Thief starts with no stolen item");
	check(thief->loot == nullptr, "Thief keeps the Class loot slot null");
	check(thief->lootCategory.has_value(), "Thief drew a loot category");
	if (thief->lootCategory.has_value()) {
		const items::Generator::Category cat = *thief->lootCategory;
		check(cat == items::Generator::Category::RING ||
		          cat == items::Generator::Category::ARTIFACT,
		      "lootCategory is exactly one of RING/ARTIFACT");
		const items::Generator::Category want =
			expectedIdx == 0 ? items::Generator::Category::RING
			                 : items::Generator::Category::ARTIFACT;
		checkEq(static_cast<long long>(cat),
		        static_cast<long long>(want),
		        "lootCategory replays Random.oneOf(RING, ARTIFACT)");
	}
	checkBits(thief->lootChance_, bits(0.03f), "Thief lootChance field");
	check(thief->state == thief->SLEEPING,
	      "Thief starts SLEEPING (Mob's constructor)");
	check(thief->properties().contains(actors::Char::Property::UNDEAD),
	      "Thief has the UNDEAD property");
	check(thief->spriteClass != nullptr &&
	          std::strcmp(thief->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "ThiefSprite") == 0,
	      "Thief spriteClass is ThiefSprite");
	check(thief->alignment == actors::Char::Alignment::ENEMY,
	      "Thief alignment ENEMY (Mob's constructor)");
	check(std::strcmp(thief->javaClassName(), kThiefName) == 0,
	      "Thief javaClassName");
}

// ---------------------------------------------------------------------------
// 2. damageRoll
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const int64_t seed = 0x5eed7a1e;
	constexpr int kDraws = 200;

	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	const auto thief = spd::makeRef<mobs::Thief>();
	for (int i = 0; i < kDraws; i++) first.push_back(thief->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> second;
	watabou::Random::pushGenerator(seed);
	const auto thief2 = spd::makeRef<mobs::Thief>();
	for (int i = 0; i < kDraws; i++) second.push_back(thief2->damageRoll());
	watabou::Random::popGenerator();

	bool inRange = true;
	for (const int32_t v : first) inRange = inRange && v >= 1 && v <= 10;
	check(inRange, "damageRoll stays in [1,10] over 200 draws");
	check(first == second, "damageRoll is deterministic under one seed");

	// Exactly the constructor's Int(2) then one NormalIntRange(1,10) per call.
	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	watabou::Random::Int(2);  // Thief's loot-category draw
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(1, 10));
	}
	watabou::Random::popGenerator();
	check(first == expected, "damageRoll is exactly NormalIntRange(1,10)");
}

// ---------------------------------------------------------------------------
// 3. attackDelay
// ---------------------------------------------------------------------------

void testAttackDelay() {
	resetWorld();
	const auto thief = spd::makeRef<mobs::Thief>();
	mobs::Mob& asMob = *thief;
	const float base = asMob.Mob::attackDelay();
	checkBits(thief->attackDelay(), bits(base * 0.5f),
	          "attackDelay = Mob::attackDelay() * 0.5f");
	checkBits(thief->attackDelay(), bits(0.5f),
	          "attackDelay is 0.5f with no Adrenaline");
}

// ---------------------------------------------------------------------------
// 4. speed
// ---------------------------------------------------------------------------

void testSpeed() {
	resetWorld();
	const auto thief = spd::makeRef<mobs::Thief>();
	mobs::Mob& asMob = *thief;

	checkBits(thief->speed(), bits(asMob.Mob::speed()),
	          "speed with no item is Mob::speed()");

	thief->item = spd::makeRef<items::Gold>();
	const float base = asMob.Mob::speed();
	checkBits(thief->speed(), bits((5.0f * base) / 6.0f),
	          "speed with an item is (5*speed)/6");
}

// ---------------------------------------------------------------------------
// 5. drRoll
// ---------------------------------------------------------------------------

void testDrRoll() {
	resetWorld();
	const auto thief = spd::makeRef<mobs::Thief>();
	const int64_t seed = 0x1234abcd;

	// Java evaluates `super.drRoll() + Random.NormalIntRange(0, 3)` left to
	// right; replay that explicitly, plus one following draw to pin that
	// Thief::drRoll consumes nothing else.
	watabou::Random::pushGenerator(seed);
	actors::Char& asChar = *thief;
	const int32_t base = asChar.actors::Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 3);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = thief->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	checkEq(got, base + extra,
	        "drRoll = Char::drRoll() then NormalIntRange(0,3)");
	checkEq(nextGot, nextExpected,
	        "drRoll consumes exactly the base and extra draws");
}

// ---------------------------------------------------------------------------
// 6. lootChance
// ---------------------------------------------------------------------------

void testLootChance() {
	resetWorld();
	const auto thief = spd::makeRef<mobs::Thief>();
	int& count = game::Dungeon::LimitedDrops::THEIF_MISC.count;
	const int saved = count;

	for (int n = 0; n <= 3; ++n) {
		count = n;
		// Same arithmetic as the port: 1/3f is float, widened for pow, then
		// the result is cast back to float and multiplied.
		const float expected =
			0.03f * static_cast<float>(std::pow(
			            static_cast<double>(1.0f / 3.0f),
			            static_cast<double>(n)));
		checkBits(thief->lootChance(), bits(expected),
		          n == 0 ? "lootChance with no THEIF_MISC drops"
		                 : "lootChance scales by 1/3 per THEIF_MISC drop");

		// Each drop makes future drops 1/3 as likely (the Java comment).
		if (n > 0) check(thief->lootChance() < 0.03f, "lootChance shrinks");
	}

	count = saved;
}

// ---------------------------------------------------------------------------
// 7. item save key
// ---------------------------------------------------------------------------

void testItemBundle() {
	// A real Item round-trips by class.
	{
		resetWorld();
		const auto thief = spd::makeRef<mobs::Thief>();
		thief->item = spd::makeRef<items::Gold>();

		spd::Bundle bundle;
		thief->storeInBundle(bundle);
		check(bundle.contains("item"), "Thief with an item writes \"item\"");

		const auto restored = spd::makeRef<mobs::Thief>();
		restored->restoreFromBundle(bundle);
		check(restored->item != nullptr, "the item restores");
		if (restored->item != nullptr) {
			check(std::strcmp(restored->item->javaClassName(), kGoldName) ==
			          0,
			      "the restored item is the same class (Gold)");
		}
	}

	// A null item writes nothing and restores null (Java's put(key, null)).
	{
		resetWorld();
		const auto thief = spd::makeRef<mobs::Thief>();
		spd::Bundle bundle;
		thief->storeInBundle(bundle);
		check(!bundle.contains("item"), "a null item writes no key");

		const auto restored = spd::makeRef<mobs::Thief>();
		restored->item = spd::makeRef<items::Gold>();
		restored->restoreFromBundle(bundle);
		check(restored->item == nullptr, "a missing item key restores null");
	}
}

// ---------------------------------------------------------------------------
// 8. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force the Thief TU into this link: its static registration lives there.
	const auto probe = spd::makeRef<mobs::Thief>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kThiefName);
	check(raw != nullptr, "Thief is registered");
	if (raw == nullptr) return;

	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), kThiefName) == 0,
	      "registry built the Thief");
	auto* const thief = static_cast<mobs::Thief*>(asMob);
	thief->maxLvl = 42;
	thief->item = spd::makeRef<items::Gold>();

	// putBundlable writes __className; get() resolves it through the table.
	spd::Bundle parent;
	parent.putBundlable("mob", thief);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "Thief registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	auto* const restored = static_cast<mobs::Mob*>(raw2);
	checkEq(restored->maxLvl, 42, "Thief bundle field round-trips");
	checkEq(restored->HT, 20, "Thief bundle HT");
	auto* const restoredThief = static_cast<mobs::Thief*>(restored);
	check(restoredThief->item != nullptr &&
	          std::strcmp(restoredThief->item->javaClassName(), kGoldName) ==
	              0,
	      "Thief bundle item round-trips");
}

// ---------------------------------------------------------------------------
// 9. Wandering::act runs when the thief carries an item
// ---------------------------------------------------------------------------

void testWanderingRunsFromItem() {
	resetWorld();
	openLevel();

	const auto thief = spd::makeRef<TestThief>();
	thief->state = thief->HUNTING;
	thief->item = spd::makeRef<items::Gold>();
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 12;
	thief->setEnemy(enemy.get());

	// enemyInFOV + justAlerted: Mob.Wandering::act notices the enemy and sets
	// HUNTING, then Thief's override sees the item and switches to FLEEING.
	// Going through the WANDERING field also pins that the constructor
	// installed Thief::Wandering over Mob's.
	check(thief->WANDERING->act(true, true),
	      "Thief::Wandering::act returns true");
	check(thief->state == thief->FLEEING,
	      "HUNTING + item switches to FLEEING");
}

// ---------------------------------------------------------------------------
// 10. Fleeing::escaped else paths
// ---------------------------------------------------------------------------

void testFleeingEscapedElsePaths() {
	// No item: the condition short-circuits and Java takes the else.
	{
		resetWorld();
		const auto thief = spd::makeRef<mobs::Thief>();
		thief->state = thief->FLEEING;
		ExposedFleeing fleeing(*thief);
		fleeing.escaped();
		check(thief->state == thief->WANDERING,
		      "escaped with no item -> WANDERING");
	}

	// Item, but the thief is in the hero's FOV: second clause false -> else.
	{
		resetWorld();
		const auto level = openLevel();
		const auto thief = spd::makeRef<mobs::Thief>();
		thief->pos = 40;
		thief->item = spd::makeRef<items::Gold>();
		thief->state = thief->FLEEING;
		level->heroFOV.assign(static_cast<std::size_t>(level->length()), 1);
		ExposedFleeing fleeing(*thief);
		fleeing.escaped();
		check(thief->state == thief->WANDERING,
		      "escaped while visible -> WANDERING");
	}

	// Item, not in FOV, but the hero is closer than 6: third clause false.
	{
		resetWorld();
		const auto level = openLevel();
		const auto hero = spd::makeRef<TestHero>();
		hero->pos = 41;
		testmobs::heroSlot() = hero.get();
		game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);

		const auto thief = spd::makeRef<mobs::Thief>();
		thief->pos = 40;
		thief->item = spd::makeRef<items::Gold>();
		thief->state = thief->FLEEING;
		level->heroFOV.assign(static_cast<std::size_t>(level->length()), 0);
		ExposedFleeing fleeing(*thief);
		fleeing.escaped();
		check(thief->state == thief->WANDERING,
		      "escaped with the hero closer than 6 -> WANDERING");
	}
}

// ---------------------------------------------------------------------------
// 11. attackProc on a non-hero enemy
// ---------------------------------------------------------------------------

void testAttackProcNonHero() {
	resetWorld();
	const auto thief = spd::makeRef<mobs::Thief>();
	TestEnemy enemy;
	enemy.pos = 3;

	checkEq(thief->attackProc(&enemy, 7), 7,
	        "attackProc on a non-hero returns Char::attackProc's damage");

	// With an item the steal clause is skipped too; the damage is unchanged.
	thief->item = spd::makeRef<items::Gold>();
	checkEq(thief->attackProc(&enemy, 7), 7,
	        "attackProc with an item still returns the damage");
}

}  // namespace

int main() {
	testDefaults();
	testDamageRoll();
	testAttackDelay();
	testSpeed();
	testDrRoll();
	testLootChance();
	testItemBundle();
	testRegistryRoundTrip();
	testWanderingRunsFromItem();
	testFleeingEscapedElsePaths();
	testAttackProcNonHero();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
