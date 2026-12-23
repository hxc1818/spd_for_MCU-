// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Skeleton.
//
// WHAT THIS PINS
//  1. Instance-initializer defaults: HP/HT 25, defenseSkill 9, EXP 5, maxLvl
//     10, lootCategory WEAPON (the Class-form `loot` stays null), lootChance
//     0.1667f, the SkeletonSprite dotted name, ENEMY alignment, UNDEAD +
//     INORGANIC properties and the dotted class name.
//  2. damageRoll(): exactly one NormalIntRange(2,10) draw per call, in range,
//     deterministic under one seed.
//  3. attackSkill(nullptr) == 12 and drRoll()'s Java draw order:
//     Char::drRoll() first, then NormalIntRange(0,5), with nothing else
//     consumed.
//  4. lootChance() shrinks by 1/3 per SKELE_WEP drop, using the same float
//     arithmetic as the implementation.
//  5. createLoot() increments SKELE_WEP.count and reaches Mob::createLoot()'s
//     Generator.Category path (observed through Generator's test seam).
//  6. The dotted class name is registered, so Bundle can rebuild a Skeleton.
//  7. die()'s bone explosion: the Skeleton dies and leaves level.mobs, and the
//     single living neighbour takes exactly
//     max(0, NormalIntRange(6,12) - (dr1 + dr2)) with the draws replayed in
//     Java's order; the next draw proves the stream was not shifted.
//  8. die()'s Earthroot.Armor branch: a neighbour carrying the ported Armor
//     buff takes the flat reduction twice, with the same draw order.
//
// REFUSAL PATHS (not called here): die()'s Chasm cause check is unreachable in
// this build (see Skeleton.cpp). AscensionChallenge, RockArmor,
// ShieldOfLight, HolyWard and the heroKilled tail are ported dependencies and
// are exercised only where a test installs the needed hero/buff; never call a
// still-refusing branch in-process -- use the self-reexec pattern of
// test_mob_fatal.cpp if one needs coverage.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <algorithm>
#include <cmath>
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Skeleton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Earthroot.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace items = game::items;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::MobTestMob;
using testmobs::TestLevel;

const char* const kSkeletonName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Skeleton";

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

// The exact expression of Skeleton::lootChance(), so the expected value is
// produced by the same float/double arithmetic.
float expectedLootChance(int count) {
	return 0.1667f * static_cast<float>(std::pow(
	                       static_cast<double>(1.0f / 3.0f),
	                       static_cast<double>(count)));
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto skel = spd::makeRef<mobs::Skeleton>();

	checkEq(skel->HP, 25, "Skeleton HP");
	checkEq(skel->HT, 25, "Skeleton HT");
	checkEq(skel->defenseSkill_, 9, "Skeleton defenseSkill field");
	checkEq(skel->EXP, 5, "Skeleton EXP");
	checkEq(skel->maxLvl, 10, "Skeleton maxLvl");
	check(skel->loot == nullptr, "Skeleton loot stays null");
	check(skel->lootCategory.has_value() &&
	          *skel->lootCategory == items::Generator::Category::WEAPON,
	      "Skeleton lootCategory is WEAPON");
	checkBits(skel->lootChance_, bits(0.1667f),
	          "Skeleton lootChance is 0.1667f");
	check(skel->spriteClass != nullptr &&
	          std::strcmp(skel->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "SkeletonSprite") == 0,
	      "Skeleton spriteClass is SkeletonSprite");
	check(skel->alignment == actors::Char::Alignment::ENEMY,
	      "Skeleton alignment ENEMY (Mob's constructor)");

	const spd::HashSet<actors::Char::Property> props = skel->properties();
	check(props.contains(actors::Char::Property::UNDEAD),
	      "Skeleton has the UNDEAD property");
	check(props.contains(actors::Char::Property::INORGANIC),
	      "Skeleton has the INORGANIC property");
	check(!props.contains(actors::Char::Property::BOSS),
	      "Skeleton is not a BOSS");

	check(std::strcmp(skel->javaClassName(), kSkeletonName) == 0,
	      "Skeleton javaClassName");
}

// ---------------------------------------------------------------------------
// 2. damageRoll
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const auto skel = spd::makeRef<mobs::Skeleton>();
	const int64_t seed = 0x5eed1234;
	constexpr int kDraws = 200;

	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) first.push_back(skel->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> second;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) second.push_back(skel->damageRoll());
	watabou::Random::popGenerator();

	bool inRange = true;
	for (const int32_t v : first) inRange = inRange && v >= 2 && v <= 10;
	check(inRange, "damageRoll stays in [2,10] over 200 draws");
	check(first == second, "damageRoll is deterministic under one seed");

	// Exactly one NormalIntRange(2,10) draw per call: the whole sequence
	// matches an explicit replay.
	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(2, 10));
	}
	watabou::Random::popGenerator();
	check(first == expected, "damageRoll is exactly NormalIntRange(2,10)");
}

// ---------------------------------------------------------------------------
// 3. attackSkill / drRoll
// ---------------------------------------------------------------------------

void testAttackSkillAndDrRoll() {
	resetWorld();
	const auto skel = spd::makeRef<mobs::Skeleton>();

	checkEq(skel->attackSkill(nullptr), 12, "Skeleton attackSkill(null)");

	const int64_t seed = 0x1234abcd;
	// Java evaluates `super.drRoll() + Random.NormalIntRange(0, 5)` left to
	// right; replay that explicitly, plus one following draw to pin that
	// Skeleton::drRoll consumes nothing else.
	watabou::Random::pushGenerator(seed);
	actors::Char& asChar = *skel;
	const int32_t base = asChar.actors::Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 5);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = skel->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	checkEq(got, base + extra,
	        "drRoll = Char::drRoll() then NormalIntRange(0,5)");
	checkEq(nextGot, nextExpected,
	        "drRoll consumes exactly the base and extra draws");
	check(got >= base, "drRoll is at least the Char base roll");
}

// ---------------------------------------------------------------------------
// 4. lootChance: 1/6, 1/18, 1/54 ... per SKELE_WEP drop
// ---------------------------------------------------------------------------

void testLootChance() {
	resetWorld();
	const auto skel = spd::makeRef<mobs::Skeleton>();
	int& count = game::Dungeon::LimitedDrops::SKELE_WEP.count;
	const int saved = count;

	count = 0;
	checkBits(skel->lootChance(), bits(0.1667f),
	          "lootChance is 0.1667 with no drops");
	count = 1;
	checkBits(skel->lootChance(), bits(expectedLootChance(1)),
	          "lootChance is /3 after one drop");
	count = 2;
	checkBits(skel->lootChance(), bits(expectedLootChance(2)),
	          "lootChance is /9 after two drops");

	count = saved;
}

// ---------------------------------------------------------------------------
// 5. createLoot: SKELE_WEP.count++ then Mob::createLoot()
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
	const int savedDepth = game::Dungeon::depth;
	game::Dungeon::depth = 1;
	const auto skel = spd::makeRef<mobs::Skeleton>();
	int& count = game::Dungeon::LimitedDrops::SKELE_WEP.count;
	const int saved = count;
	count = 0;
	g_observedSelections = 0;

	// The observer makes Generator return null instead of constructing a
	// weapon, so the Category path is reachable without depending on which
	// concrete weapon class the seed selects.
	items::Generator::setSelectionObserverForTest(&observeSelection);
	watabou::Random::pushGenerator(0x10070);
	const spd::Ref<items::Item> loot = skel->createLoot();
	watabou::Random::popGenerator();
	items::Generator::setSelectionObserverForTest(nullptr);

	checkEq(count, 1, "createLoot increments SKELE_WEP.count");
	check(loot == nullptr,
	      "the selection observer suppressed item construction");
	checkEq(g_observedSelections, 1,
	        "createLoot reached the base Generator path");
	bool weaponTier = false;
	for (const items::Generator::Category tier : items::Generator::wepTiers()) {
		if (g_observedCategory == tier) weaponTier = true;
	}
	check(weaponTier, "the base path selected a melee-weapon tier");

	count = saved;
	game::Dungeon::depth = savedDepth;
}

// ---------------------------------------------------------------------------
// 6. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force the Skeleton TU into this link: its static registration lives
	// there, and nothing else references a Skeleton symbol at link time. A
	// static library drops unreferenced TUs.
	const auto probe = spd::makeRef<mobs::Skeleton>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kSkeletonName);
	check(raw != nullptr, "Skeleton is registered");
	if (raw == nullptr) return;

	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), kSkeletonName) == 0,
	      "registry built the Skeleton");
	auto* const skel = static_cast<mobs::Skeleton*>(asMob);
	skel->maxLvl = 42;

	// putBundlable writes __className; get() resolves it through the table.
	spd::Bundle parent;
	parent.putBundlable("mob", skel);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "Skeleton registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	checkEq(static_cast<mobs::Mob*>(raw2)->maxLvl, 42,
	        "Skeleton bundle field round-trips");
	checkEq(static_cast<mobs::Mob*>(raw2)->HT, 25, "Skeleton bundle HT");
}

// ---------------------------------------------------------------------------
// 7. die(): the bone explosion
// ---------------------------------------------------------------------------

void testDieExplosion() {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;

	const auto skel = spd::makeRef<mobs::Skeleton>();
	skel->pos = 27;
	// ALLY skips Mob::die()'s ENEMY loot roll (which needs a hero).
	skel->alignment = actors::Char::Alignment::ALLY;
	level->mobs.add(skel);
	actors::Actor::add(skel);

	// The neighbour must be a Mob: level.mobs holds Refs to Mob and the
	// fixture's TestEnemy is a bare Char. MobTestMob inherits Char::drRoll
	// unchanged, which is exactly what the explosion's DR rolls call.
	const auto neighbour = spd::makeRef<MobTestMob>();
	neighbour->pos = 28;  // a NEIGHBOURS8 cell of 27 on an 8-wide map
	neighbour->HP = 100;
	neighbour->HT = 100;
	level->mobs.add(neighbour);
	actors::Actor::add(neighbour);

	const int64_t seed = 0x5eedb0e5;

	// Java's order inside the one iteration: the damage draw, then two
	// drRoll() draws. Replay it, then one control draw.
	watabou::Random::pushGenerator(seed);
	const int32_t dmg = watabou::Random::NormalIntRange(6, 12);
	actors::Char& asChar = *neighbour;
	const int32_t dr1 = asChar.actors::Char::drRoll();
	const int32_t dr2 = asChar.actors::Char::drRoll();
	const int32_t control = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	skel->die();
	const int32_t after = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	checkEq(skel->HP, 0, "die leaves the Skeleton at 0 HP");
	check(!level->mobs.contains(skel),
	      "die removes the Skeleton from level.mobs");
	checkEq(neighbour->HP, 100 - std::max(0, dmg - (dr1 + dr2)),
	        "the neighbour takes max(0, NormalIntRange(6,12) - (dr1+dr2))");
	checkEq(after, control,
	        "die consumes exactly the explosion's draws");
}

// ---------------------------------------------------------------------------
// 8. die(): the Earthroot.Armor flat reduction, applied twice
// ---------------------------------------------------------------------------

void testDieEarthrootArmor() {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;

	const auto skel = spd::makeRef<mobs::Skeleton>();
	skel->pos = 27;
	skel->alignment = actors::Char::Alignment::ALLY;
	level->mobs.add(skel);
	actors::Actor::add(skel);

	const auto neighbour = spd::makeRef<MobTestMob>();
	neighbour->pos = 28;
	neighbour->HP = 100;
	neighbour->HT = 100;
	level->mobs.add(neighbour);
	actors::Actor::add(neighbour);

	// Java: ch.buff( Earthroot.Armor.class ); the dotted-name query is exact,
	// so Buff::affect's unchecked cast is the Java cast.
	const spd::Ref<game::plants::Earthroot::Armor> armor =
		actors::buffs::Buff::affect<game::plants::Earthroot::Armor>(
			neighbour, "com.shatteredpixel.shatteredpixeldungeon.plants."
			           "Earthroot$Armor");
	armor->level(10);  // keeps pos_ == neighbour->pos for absorb()

	const int64_t seed = 0x5eeda3b0;

	// Replay Java's order inside the one iteration: the damage draw, the
	// Armor absorb (blocking() reads no RNG), then two drRoll() draws; one
	// control draw after.
	watabou::Random::pushGenerator(seed);
	const int32_t dmg0 = watabou::Random::NormalIntRange(6, 12);
	const int32_t block =
		std::min<int32_t>(dmg0, armor->blocking());
	const int32_t preDmg = dmg0;
	const int32_t absorbed = preDmg - block;
	const int32_t afterArmor = absorbed - (preDmg - absorbed);
	actors::Char& asChar = *neighbour;
	const int32_t dr1 = asChar.actors::Char::drRoll();
	const int32_t dr2 = asChar.actors::Char::drRoll();
	const int32_t control = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	skel->die();
	const int32_t after = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	checkEq(neighbour->HP, 100 - std::max(0, afterArmor - (dr1 + dr2)),
	        "the neighbour takes the Earthroot Armor reduction twice");
	checkEq(after, control,
	        "the Armor branch consumes exactly the explosion's draws");
}

}  // namespace

int main() {
	testDefaults();
	testDamageRoll();
	testAttackSkillAndDrRoll();
	testLootChance();
	testCreateLoot();
	testRegistryRoundTrip();
	testDieExplosion();
	testDieEarthrootArmor();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
