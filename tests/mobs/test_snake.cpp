// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Snake.
//
// WHAT THIS PINS
//  1. The instance-initializer defaults: HP/HT 4, defenseSkill 25, EXP 2,
//     maxLvl 7, null loot (Generator.Category.SEED is an enum and cannot be
//     represented yet), lootChance 0.25, the SnakeSprite dotted name and the
//     inherited ENEMY alignment.
//  2. damageRoll() stays in [1,4] and consumes the real Java Random in a
//     deterministic order: the same seed produces the same sequence.
//  3. attackSkill() is the flat 10, target unused.
//  4. defenseVerb() is exactly the base Char verb, with no level or hero: the
//     Java guide-page notification (Document / Badges / GameScene) is guarded.
//  5. The SPD_REGISTER_CLASS registration round-trips through the save layer.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "MobFixture.h"
#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Snake.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::MobTestMob;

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

// Blank world: no actors, no level, no hero, default RNG stack. defenseVerb()
// must work without any of them.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	watabou::Random::resetGenerators();
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void testConstructorDefaults() {
	resetWorld();
	const auto snake = spd::makeRef<mobs::Snake>();

	checkEq(snake->HP, 4, "Snake HP = 4");
	checkEq(snake->HT, 4, "Snake HT = 4");
	checkEq(snake->defenseSkill_, 25, "Snake defenseSkill = 25");
	checkEq(snake->EXP, 2, "Snake EXP = 2");
	checkEq(snake->maxLvl, 7, "Snake maxLvl = 7");
	check(snake->loot == nullptr,
	      "Snake loot stays null (Generator.Category.SEED is an enum)");
	check(snake->lootChance_ == 0.25f, "Snake lootChance = 0.25f");
	check(snake->spriteClass != nullptr &&
	          std::strcmp(snake->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "SnakeSprite") == 0,
	      "Snake spriteClass is the dotted SnakeSprite name");
	check(snake->alignment == actors::Char::Alignment::ENEMY,
	      "Snake alignment = ENEMY");
}

// ---------------------------------------------------------------------------
// 2. damageRoll: range + seeded determinism
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	mobs::Snake snake;

	constexpr int kDraws = 500;
	std::vector<int> first;
	first.reserve(kDraws);

	watabou::Random::pushGenerator(1234567);
	for (int i = 0; i < kDraws; i++) {
		const int v = snake.damageRoll();
		check(v >= 1 && v <= 4, "Snake.damageRoll stays in [1,4]");
		first.push_back(v);
	}
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(1234567);
	for (int i = 0; i < kDraws; i++) {
		checkEq(snake.damageRoll(), first[static_cast<size_t>(i)],
		        "same seed -> same damageRoll sequence");
	}
	watabou::Random::popGenerator();
}

// ---------------------------------------------------------------------------
// 3. attackSkill
// ---------------------------------------------------------------------------

void testAttackSkill() {
	resetWorld();
	mobs::Snake snake;
	checkEq(snake.attackSkill(nullptr), 10, "Snake attackSkill = 10");
}

// ---------------------------------------------------------------------------
// 4. defenseVerb: the base Char verb, no unported dependency
// ---------------------------------------------------------------------------

void testDefenseVerb() {
	resetWorld();
	mobs::Snake snake;
	MobTestMob plain;

	// Mob does not override defenseVerb, so both are Char's base verb and the
	// comparison is exact. A level or hero access in Snake's override would
	// abort/crash here (Dungeon.level is null).
	const spd::String base = plain.defenseVerb();
	check(snake.defenseVerb() == base,
	      "Snake defenseVerb is the base Char verb");
	check(snake.defenseVerb() == plain.Char::defenseVerb(),
	      "Snake defenseVerb matches Char::defenseVerb explicitly");
}

// ---------------------------------------------------------------------------
// 5. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistry() {
	resetWorld();
	// Force the Snake TU into this link: its static registration lives there.
	const auto probe = spd::makeRef<mobs::Snake>();
	(void)probe;

	const char* const name =
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Snake";
	spd::Bundlable* const raw = spd::newInstance(name);
	check(raw != nullptr, "Snake is registered");
	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), name) == 0,
	      "registry built the Snake");
	auto* const snake = static_cast<mobs::Snake*>(asMob);
	checkEq(snake->HP, 4, "registered Snake HP");

	// Through the save layer: putBundlable writes __className, get() resolves
	// it back through the generated table.
	spd::Bundle parent;
	parent.putBundlable("mob", snake);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "Snake registry name resolves");
	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	checkEq(static_cast<mobs::Mob*>(raw2)->HT, 4, "Snake bundle HT");
}

int runAll() {
	testConstructorDefaults();
	testDamageRoll();
	testAttackSkill();
	testDefenseVerb();
	testRegistry();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}

}  // namespace

int main() {
	return runAll();
}
