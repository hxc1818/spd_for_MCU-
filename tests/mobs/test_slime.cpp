// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Slime.
//
// WHAT THIS PINS
//  1. The instance-initializer defaults: HP/HT 20, defenseSkill 5, EXP 4,
//     maxLvl 9, lootChance 0.2, no loot, the SlimeSprite dotted name, ENEMY
//     alignment and the dotted class name.
//  2. damageRoll(): exactly one NormalIntRange(2,5) draw per call, in range,
//     deterministic under one seed.
//  3. attackSkill(nullptr) == 12.
//  4. damage() under the guarded no-ascension path (scaleFactor 1): below 5
//     it is Mob::damage with no RNG draw, and the Java square-root curve is
//     exact at 1 (6 -> 5, 25 -> 10), so the slime damage cap is pinned too.
//  5. lootChance() scales by 1/4 per SLIME_WEP drop (1/5, 1/20, 1/80 ...).
//  6. The dotted class name is registered, so Bundle can rebuild a Slime, and
//     through the save layer a field round-trips.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "MobFixture.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Slime.h"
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
	const auto slime = spd::makeRef<mobs::Slime>();

	checkEq(slime->HP, 20, "Slime HP");
	checkEq(slime->HT, 20, "Slime HT");
	checkEq(slime->defenseSkill_, 5, "Slime defenseSkill field");
	checkEq(slime->EXP, 4, "Slime EXP");
	checkEq(slime->maxLvl, 9, "Slime maxLvl");
	check(slime->loot == nullptr, "Slime loot stays null");
	check(slime->lootChance_ == 0.2f, "Slime lootChance field");
	check(slime->spriteClass != nullptr &&
	          std::strcmp(slime->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "SlimeSprite") == 0,
	      "Slime spriteClass");
	check(slime->alignment == actors::Char::Alignment::ENEMY,
	      "Slime alignment ENEMY (Mob's constructor)");
	check(std::strcmp(slime->javaClassName(),
	                  "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                  "Slime") == 0,
	      "Slime javaClassName");
}

// ---------------------------------------------------------------------------
// 2. damageRoll
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const auto slime = spd::makeRef<mobs::Slime>();
	const int64_t seed = 0x5117e5eed;
	constexpr int kDraws = 200;

	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) first.push_back(slime->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> second;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) second.push_back(slime->damageRoll());
	watabou::Random::popGenerator();

	bool inRange = true;
	for (const int32_t v : first) inRange = inRange && v >= 2 && v <= 5;
	check(inRange, "damageRoll stays in [2,5] over 200 draws");
	check(first == second, "damageRoll is deterministic under one seed");

	// Exactly one NormalIntRange(2,5) draw per call: the whole sequence
	// matches an explicit replay.
	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(2, 5));
	}
	watabou::Random::popGenerator();
	check(first == expected, "damageRoll is exactly NormalIntRange(2,5)");
}

// ---------------------------------------------------------------------------
// 3. attackSkill
// ---------------------------------------------------------------------------

void testAttackSkill() {
	resetWorld();
	const auto slime = spd::makeRef<mobs::Slime>();
	checkEq(slime->attackSkill(nullptr), 12, "Slime attackSkill(null)");
}

// ---------------------------------------------------------------------------
// 4. damage(): the guarded no-ascension path (scaleFactor == 1)
// ---------------------------------------------------------------------------

void testDamage() {
	resetWorld();
	const actors::Char::DamageSource src("com.testmobs.TestDamage");
	const int64_t seed = 0x517e5eed;

	// Below 5 the Java curve does not run: Slime::damage is Mob::damage.
	{
		const auto slime = spd::makeRef<mobs::Slime>();
		watabou::Random::pushGenerator(seed);
		slime->damage(3, src);
		const int32_t next = watabou::Random::NormalIntRange(0, 7);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		const int32_t control = watabou::Random::NormalIntRange(0, 7);
		watabou::Random::popGenerator();

		checkEq(slime->HP, 17,
		        "Slime::damage(3) subtracts 3 through Mob::damage");
		check(slime->state == slime->WANDERING,
		      "Slime::damage wakes a sleeping Slime (Mob::damage)");
		checkEq(next, control, "Slime::damage consumes no RNG draws");
	}

	// At scaleFactor 1 the Java curve is not the identity: the comment in
	// Slime.java pins 5/6/7/8/9/10 damage at 5/7/10/14/19/25 incoming.
	{
		const auto slime = spd::makeRef<mobs::Slime>();
		slime->damage(6, src);
		checkEq(slime->HP, 15, "Slime::damage(6) is the curve's 5");

		const auto big = spd::makeRef<mobs::Slime>();
		big->damage(25, src);
		checkEq(big->HP, 10, "Slime::damage(25) is the curve's 10");
	}
}

// ---------------------------------------------------------------------------
// 5. lootChance: 1/5, 1/20, 1/80 ... per SLIME_WEP drop
// ---------------------------------------------------------------------------

void testLootChance() {
	resetWorld();
	const auto slime = spd::makeRef<mobs::Slime>();
	int& count = game::Dungeon::LimitedDrops::SLIME_WEP.count;
	const int saved = count;

	count = 0;
	check(slime->lootChance() == 0.2f, "lootChance is 1/5 with no drops");
	count = 1;
	check(slime->lootChance() == 0.05f, "lootChance is 1/20 after 1 drop");
	count = 2;
	check(slime->lootChance() == 0.0125f,
	      "lootChance is 1/80 after 2 drops");

	count = saved;
}

// ---------------------------------------------------------------------------
// 6. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force the Slime TU into this link: its static registration lives there,
	// and nothing else references a Slime symbol at link time. A static
	// library drops unreferenced TUs.
	const auto probe = spd::makeRef<mobs::Slime>();
	(void)probe;

	const char* const name =
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Slime";
	spd::Bundlable* const raw = spd::newInstance(name);
	check(raw != nullptr, "Slime is registered");
	if (raw == nullptr) return;

	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), name) == 0,
	      "registry built the Slime");
	auto* const slime = static_cast<mobs::Slime*>(asMob);
	slime->maxLvl = 42;

	// putBundlable writes __className; get() resolves it through the table.
	spd::Bundle parent;
	parent.putBundlable("mob", slime);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "Slime registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	checkEq(static_cast<mobs::Mob*>(raw2)->maxLvl, 42,
	        "Slime bundle field round-trips");
	checkEq(static_cast<mobs::Mob*>(raw2)->HT, 20, "Slime bundle HT");
}

}  // namespace

int main() {
	testDefaults();
	testDamageRoll();
	testAttackSkill();
	testDamage();
	testLootChance();
	testRegistryRoundTrip();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
