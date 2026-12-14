// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Gnoll.
//
// WHAT THIS PINS
//  1. Constructor defaults from Java's instance initializer: HP = HT = 12,
//     defenseSkill = 4, EXP = 2, maxLvl = 8, lootChance = 0.5f, loot is Gold,
//     spriteClass is GnollSprite, alignment ENEMY, and the plain defenseSkill.
//  2. damageRoll() stays in [1,6] and is deterministic for a seeded generator.
//  3. attackSkill() is the constant 10.
//  4. drRoll()'s left-to-right draw order: Char's base drRoll first, then
//     NormalIntRange(0, 2), replayed explicitly on the same seed.
//  5. Registry round-trip: SPD_REGISTER_CLASS makes the Gnoll restorable.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

#include "MobFixture.h"
#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Gnoll.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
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

// A blank world: no actors, no level, no hero seam, no held allies, and the
// default RNG stack.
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
// 1. Constructor defaults (Java's instance initializer)
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto gnoll = spd::makeRef<mobs::Gnoll>();

	checkEq(gnoll->HP, 12, "Gnoll HP = 12");
	checkEq(gnoll->HT, 12, "Gnoll HT = 12");
	checkEq(gnoll->defenseSkill_, 4, "Gnoll defenseSkill = 4");
	checkEq(gnoll->EXP, 2, "Gnoll EXP = 2");
	checkEq(gnoll->maxLvl, 8, "Gnoll maxLvl = 8");
	check(gnoll->lootChance_ == 0.5f, "Gnoll lootChance = 0.5f");

	check(gnoll->loot != nullptr &&
	          std::strcmp(gnoll->loot,
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "Gold") == 0,
	      "Gnoll loot is Gold");
	check(gnoll->spriteClass != nullptr &&
	          std::strcmp(gnoll->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "GnollSprite") == 0,
	      "Gnoll spriteClass is GnollSprite");
	check(gnoll->alignment == actors::Char::Alignment::ENEMY,
	      "Gnoll alignment = ENEMY");

	// No hero and no enemy: Mob::defenseSkill returns the plain field.
	check(gnoll->defenseSkill(nullptr) >= 4,
	      "Gnoll defenseSkill(nullptr) >= 4");
}

// ---------------------------------------------------------------------------
// 2. damageRoll(): NormalIntRange(1, 6)
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const auto gnoll = spd::makeRef<mobs::Gnoll>();

	const int64_t seed = 123456789;
	const int draws = 200;

	watabou::Random::pushGenerator(seed);
	std::vector<int32_t> first;
	bool inRange = true;
	for (int i = 0; i < draws; i++) {
		const int32_t v = gnoll->damageRoll();
		inRange = inRange && v >= 1 && v <= 6;
		first.push_back(v);
	}
	watabou::Random::popGenerator();
	check(inRange, "damageRoll in [1,6] over many draws");

	// The same seed must reproduce the exact sequence.
	watabou::Random::pushGenerator(seed);
	std::vector<int32_t> second;
	for (int i = 0; i < draws; i++) {
		second.push_back(gnoll->damageRoll());
	}
	watabou::Random::popGenerator();
	check(first == second, "damageRoll deterministic for a seed");
}

// ---------------------------------------------------------------------------
// 3. attackSkill(): the constant 10
// ---------------------------------------------------------------------------

void testAttackSkill() {
	resetWorld();
	const auto gnoll = spd::makeRef<mobs::Gnoll>();
	checkEq(gnoll->attackSkill(nullptr), 10, "Gnoll attackSkill = 10");
}

// ---------------------------------------------------------------------------
// 4. drRoll(): super.drRoll() first, then NormalIntRange(0, 2)
// ---------------------------------------------------------------------------

void testDrRollOrder() {
	resetWorld();
	const auto gnoll = spd::makeRef<mobs::Gnoll>();
	const int64_t seed = 987654321;

	watabou::Random::pushGenerator(seed);
	const int32_t got = gnoll->drRoll();
	watabou::Random::popGenerator();

	// Java evaluates `super.drRoll() + Random.NormalIntRange(0, 2)` left to
	// right. Replay exactly that order on the same seed: the qualified call
	// suppresses virtual dispatch and runs Char's base implementation.
	watabou::Random::pushGenerator(seed);
	const int32_t base = gnoll->Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 2);
	watabou::Random::popGenerator();

	checkEq(base, 0, "Char base drRoll is 0 without Barkskin");
	// The base always yields 0 but consumes two draws, so the sum only matches
	// when the extra range is drawn *after* them.
	checkEq(got, base + extra, "drRoll = base then NormalIntRange(0,2)");
}

// ---------------------------------------------------------------------------
// 5. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistry() {
	resetWorld();
	// Force the Gnoll TU into this link: its static registration lives there,
	// and a static library drops unreferenced TUs.
	const auto probe = spd::makeRef<mobs::Gnoll>();
	(void)probe;

	const char* const name =
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Gnoll";
	const std::unique_ptr<spd::Bundlable> raw(spd::newInstance(name));
	check(raw != nullptr, "Gnoll is registered");
	if (raw == nullptr) {
		return;
	}

	auto* const asMob = static_cast<mobs::Mob*>(raw.get());
	check(std::strcmp(asMob->javaClassName(), name) == 0,
	      "registry built the Gnoll");
	auto* const gnoll = static_cast<mobs::Gnoll*>(asMob);
	checkEq(gnoll->HT, 12, "newInstance Gnoll HT = 12");

	// putBundlable writes __className plus the save; get() resolves the name
	// through the generated table and constructs a fresh instance.
	spd::Bundle parent;
	parent.putBundlable("mob", gnoll);
	const std::unique_ptr<spd::Bundlable> restored(parent.get("mob"));
	check(restored != nullptr, "Gnoll registry name resolves");
	if (restored == nullptr) {
		return;
	}
	checkEq(static_cast<mobs::Mob*>(restored.get())->HT, 12,
	        "Gnoll bundle HT");
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------

int runAll() {
	testDefaults();
	testDamageRoll();
	testAttackSkill();
	testDrRollOrder();
	testRegistry();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}

}  // namespace

int main() {
	return runAll();
}
