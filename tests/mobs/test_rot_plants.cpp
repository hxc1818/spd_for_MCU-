// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RotLasher
// and RotHeart (RotLasher.java v4.0.3, 133 lines; RotHeart.java, 140 lines).
//
// WHAT THIS PINS
//  RotLasher
//  1. The instance initializer: HP/HT 80, defenseSkill 0, EXP 1, the
//     Generator.Category.SEED loot at 0.75f, viewDistance 1, IMMOVABLE +
//     MINIBOSS, WANDERING (the Waiting state), the ToxicGas immunity,
//     RotLasherSprite, ENEMY alignment and the dotted Java name.
//  2. Immobility: reset() is true; the getCloser()/getFurther() shadows return
//     false even when the base would step next to the target.
//  3. act()'s passive regeneration: +5 per turn below HT, capped at HT, and
//     suppressed only while an enemy is adjacent.
//  4. Combat numbers: damageRoll() is exactly NormalIntRange(10,20),
//     attackSkill() 25, and drRoll() draws Char::drRoll then (0,8).
//  5. attackProc() attaches Cripple for exactly 2 turns.
//  6. attack()'s Rotberry quest-score penalty against the hero -- and that
//     the hidden Char::attack (the shadow's base) does not apply it.
//  7. A Burning damage source destroys the lasher (HP 0, removed from level
//     and scheduler); an ordinary source just damages it.
//  8. The bundle round-trip (state tag "WANDERING" restores to the Waiting
//     instance) and the registry round-trip.
//  RotHeart
//  9. The instance initializer: HP/HT 80, defenseSkill 0, EXP 4, PASSIVE,
//     IMMOVABLE + MINIBOSS + STATIC, ToxicGas immunity, RotHeartSprite,
//     ENEMY alignment and the dotted Java name.
// 10. act() clears alerted; reset() is true; the beckon() shadow is a no-op
//     while Mob::beckon retargets; the getCloser() shadow is false.
// 11. defenseProc() seeds ToxicGas with 5 + 3*openNearby: 29 in the open,
//     5 in a sealed pocket.
// 12. destroy() kills every RotLasher on the level (and removes the heart)
//     without touching another Mob.
// 13. A Burning source destroys the heart; an ordinary source damages it.
// 14. The bundle round-trip and the registry round-trip.
// 15. RotHeart::die() refuses at the unported Rotberry seed drop (a
//     subprocess death case: throwJavaException aborts by design).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/RotHeart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/RotLasher.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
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
namespace buffs = actors::buffs;
namespace blobs = actors::blobs;
namespace mobs = actors::mobs;
namespace hero = actors::hero;
namespace levels = game::levels;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestHero;
using testmobs::TestLevel;

const char* const kLasherName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RotLasher";
const char* const kHeartName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RotHeart";
const char* const kToxicGasName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kCrippleName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";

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
	game::Statistics::questScores = std::vector<int>(5, 0);
	watabou::Random::resetGenerators();
}

// A fully open w x h floor (w >= 7, h >= 7), installed as Dungeon.level. All
// cells the tests use are interior, so insideMap() accepts them.
spd::Ref<TestLevel> openLevel(int w = 9, int h = 9) {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, w, h);
	game::Dungeon::level = level;
	return level;
}

spd::Ref<mobs::RotLasher> addLasher(const spd::Ref<TestLevel>& level,
                                   int32_t pos) {
	const auto lasher = spd::makeRef<mobs::RotLasher>();
	lasher->pos = pos;
	level->mobs.add(lasher);
	actors::Actor::add(lasher);
	return lasher;
}

spd::Ref<mobs::RotHeart> addHeart(const spd::Ref<TestLevel>& level,
                                 int32_t pos) {
	const auto heart = spd::makeRef<mobs::RotHeart>();
	heart->pos = pos;
	level->mobs.add(heart);
	actors::Actor::add(heart);
	return heart;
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
// RotLasher
// ---------------------------------------------------------------------------

void testLasherDefaults() {
	resetWorld();
	const auto lasher = spd::makeRef<mobs::RotLasher>();

	checkEq(lasher->HP, 80, "RotLasher HP");
	checkEq(lasher->HT, 80, "RotLasher HT");
	checkEq(lasher->defenseSkill_, 0, "RotLasher defenseSkill field");
	checkEq(lasher->EXP, 1, "RotLasher EXP");
	checkEq(lasher->viewDistance, 1, "RotLasher viewDistance is 1");
	check(lasher->lootCategory.has_value() &&
	          *lasher->lootCategory ==
	              game::items::Generator::Category::SEED,
	      "RotLasher loot is Generator.Category.SEED");
	checkBits(lasher->lootChance_, bits(0.75f),
	          "RotLasher lootChance is 0.75f");
	check(lasher->properties().contains(actors::Char::Property::IMMOVABLE),
	      "RotLasher is IMMOVABLE");
	check(lasher->properties().contains(actors::Char::Property::MINIBOSS),
	      "RotLasher is MINIBOSS");
	check(lasher->state == lasher->WANDERING,
	      "RotLasher starts in its Waiting WANDERING state");
	check(lasher->WANDERING != nullptr, "RotLasher has a WANDERING state");
	check(lasher->isImmune(actors::Char::DamageSource(kToxicGasName)),
	      "RotLasher is immune to ToxicGas");
	check(lasher->spriteClass != nullptr &&
	          std::strcmp(lasher->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "RotLasherSprite") == 0,
	      "RotLasher spriteClass is RotLasherSprite");
	check(lasher->alignment == actors::Char::Alignment::ENEMY,
	      "RotLasher alignment ENEMY (Mob's constructor)");
	check(std::strcmp(lasher->javaClassName(), kLasherName) == 0,
	      "RotLasher javaClassName");
}

void testLasherImmobility() {
	resetWorld();
	const auto level = openLevel();
	const auto lasher = addLasher(level, 40);  // (4,4)

	check(actors::Char::hasProp(lasher.get(),
	                            actors::Char::Property::IMMOVABLE),
	      "hasProp sees the IMMOVABLE property");
	check(lasher->reset(), "reset() is always true");

	// The shadows always answer false, even for an adjacent in-map target.
	check(!lasher->getCloser(41), "RotLasher::getCloser is always false");
	check(!lasher->getFurther(41), "RotLasher::getFurther is always false");
	checkEq(lasher->pos, 40, "the lasher did not move");

	// Contrast: the non-virtual Mob::getCloser the shadows hide would step.
	check(lasher->Mob::getCloser(41),
	      "Mob::getCloser is the hidden base behaviour");
	checkEq(lasher->pos, 41, "the base getCloser moved the lasher");
}

void testLasherWaiting() {
	const auto level = openLevel();
	const auto lasher = addLasher(level, 40);
	lasher->HP = lasher->HT;  // no regeneration noise

	// An ALLY Mob is what an ENEMY lasher's chooseEnemy() can pick up; the
	// level container only holds Mobs, so a bare TestEnemy cannot stand in.
	const auto foe = spd::makeRef<testmobs::MobTestMob>();
	foe->pos = 41;
	foe->HP = foe->HT = 10;
	foe->alignment = actors::Char::Alignment::ALLY;
	level->mobs.add(foe);
	actors::Actor::add(foe);

	check(lasher->state == lasher->WANDERING, "the lasher starts waiting");
	check(lasher->act(), "the waiting act returns true");
	check(lasher->state == lasher->HUNTING,
	      "Waiting::noticeEnemy hands over to HUNTING");
	checkEq(lasher->target, 41, "the target is the enemy cell");
}

void testLasherRegeneration() {
	const auto level = openLevel();
	const auto lasher = addLasher(level, 40);
	lasher->state = lasher->PASSIVE;  // deterministic act()

	lasher->HP = 50;
	check(lasher->act(), "act returns Mob.act's result");
	checkEq(lasher->HP, 55, "an unthreatened lasher heals 5");

	lasher->HP = 79;
	(void)lasher->act();
	checkEq(lasher->HP, 80, "regeneration caps at HT");

	lasher->HP = 50;
	const auto foe = spd::makeRef<TestEnemy>();
	foe->pos = 41;  // adjacent
	foe->HP = foe->HT = 10;
	actors::Actor::add(foe);
	lasher->enemy = foe.get();
	(void)lasher->act();
	checkEq(lasher->HP, 50, "an adjacent enemy stops the regeneration");

	lasher->HP = 50;
	foe->pos = 43;  // three cells away
	lasher->enemy = foe.get();  // Mob.act may clear it; the gate reads it
	(void)lasher->act();
	checkEq(lasher->HP, 55, "a distant enemy does not stop it");
}

void testLasherCombatNumbers() {
	resetWorld();
	const auto lasher = spd::makeRef<mobs::RotLasher>();
	const int64_t seed = 0x70b7ea5;
	constexpr int kDraws = 200;

	const std::vector<int32_t> damage =
		replay(seed, kDraws, [&] { return lasher->damageRoll(); });
	const std::vector<int32_t> damageExpected = replay(
		seed, kDraws, [] { return watabou::Random::NormalIntRange(10, 20); });
	check(damage == damageExpected,
	      "damageRoll is exactly NormalIntRange(10,20)");

	checkEq(lasher->attackSkill(nullptr), 25, "attackSkill(null) = 25");

	// Java: super.drRoll() (Char draws NormalIntRange(0,0)) THEN (0,8).
	const std::vector<int32_t> dr =
		replay(seed, kDraws, [&] { return lasher->drRoll(); });
	const std::vector<int32_t> drExpected = replay(seed, kDraws, [] {
		// Sequenced like the production code: C++ does not order `+`.
		const int32_t base = watabou::Random::NormalIntRange(0, 0);
		return base + watabou::Random::NormalIntRange(0, 8);
	});
	check(dr == drExpected, "drRoll draws Char::drRoll then (0,8)");
}

void testLasherAttackProc() {
	const auto level = openLevel();
	const auto lasher = addLasher(level, 40);

	const auto foe = spd::makeRef<TestEnemy>();
	foe->pos = 41;
	foe->HP = foe->HT = 100;
	actors::Actor::add(foe);

	const int32_t out = lasher->attackProc(foe.get(), 7);
	checkEq(out, 7, "attackProc returns the damage");

	const spd::Ref<buffs::Buff> cripple = foe->buff(kCrippleName);
	check(cripple != nullptr, "a hit attaches Cripple");
	if (cripple != nullptr) {
		checkBits(cripple->cooldown(), bits(2.0f),
		          "Cripple lasts exactly 2 turns");
	}
}

void testLasherAttackScore() {
	const auto level = openLevel();
	const auto lasher = addLasher(level, 40);

	const auto heroRef = spd::makeRef<TestHero>();
	heroRef->pos = 41;
	heroRef->HP = heroRef->HT = 1000;
	testmobs::heroSlot() = heroRef.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);

	(void)lasher->attack(heroRef.get(), 0.0f, 0.0f, 1.0f);
	checkEq(game::Statistics::questScores[1], -100,
	        "attacking the hero costs 100 Rotberry quest score");

	// Contrast: the non-virtual Char::attack the shadow hides does not.
	(void)lasher->Char::attack(heroRef.get(), 0.0f, 0.0f, 1.0f);
	checkEq(game::Statistics::questScores[1], -100,
	        "the hidden Char::attack leaves the score alone");

	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
}

void testLasherBurning() {
	const auto level = openLevel();
	const auto lasher = addLasher(level, 40);
	const int32_t id = lasher->id();

	const auto burning = spd::makeRef<buffs::Burning>();
	check(std::strcmp(burning->javaClassName(), kBurningName) == 0,
	      "the fire source is the real Burning buff");
	lasher->damage(10, actors::Char::DamageSource(*burning));

	checkEq(lasher->HP, 0, "fire destroys the lasher");
	check(!level->mobs.contains(lasher),
	      "the burnt lasher leaves the level");
	check(actors::Actor::findById(id) == nullptr,
	      "the burnt lasher leaves the scheduler");

	// An ordinary source is just damage.
	const auto lasher2 = addLasher(level, 41);
	lasher2->damage(10,
	                actors::Char::DamageSource("com.testmobs.TestDamage"));
	checkEq(lasher2->HP, 70, "a non-fire source damages normally");
}

void testLasherSave() {
	resetWorld();
	const auto lasher = spd::makeRef<mobs::RotLasher>();
	lasher->pos = 34;
	lasher->HP = 61;
	lasher->state = lasher->WANDERING;

	spd::Bundle bundle;
	lasher->storeInBundle(bundle);
	check(bundle.contains("state"), "RotLasher writes the state tag");
	check(bundle.getString("state") == "WANDERING",
	      "the Waiting state stores as WANDERING");

	const auto restored = spd::makeRef<mobs::RotLasher>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->pos, 34, "pos round-trips");
	checkEq(restored->HP, 61, "HP round-trips");
	check(restored->state == restored->WANDERING,
	      "WANDERING restores to the Waiting instance");
}

void testLasherRegistry() {
	resetWorld();
	const auto probe = spd::makeRef<mobs::RotLasher>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kLasherName);
	check(raw != nullptr, "RotLasher is registered");
	if (raw != nullptr) {
		check(std::strcmp(raw->javaClassName(), kLasherName) == 0,
		      "the registry built a RotLasher");
		delete raw;
	}
}

// ---------------------------------------------------------------------------
// RotHeart
// ---------------------------------------------------------------------------

void testHeartDefaults() {
	resetWorld();
	const auto heart = spd::makeRef<mobs::RotHeart>();

	checkEq(heart->HP, 80, "RotHeart HP");
	checkEq(heart->HT, 80, "RotHeart HT");
	checkEq(heart->defenseSkill_, 0, "RotHeart defenseSkill field");
	checkEq(heart->EXP, 4, "RotHeart EXP");
	check(heart->state == heart->PASSIVE, "RotHeart starts PASSIVE");
	check(heart->properties().contains(actors::Char::Property::IMMOVABLE),
	      "RotHeart is IMMOVABLE");
	check(heart->properties().contains(actors::Char::Property::MINIBOSS),
	      "RotHeart is MINIBOSS");
	check(heart->properties().contains(actors::Char::Property::STATIC),
	      "RotHeart is STATIC");
	check(heart->isImmune(actors::Char::DamageSource(kToxicGasName)),
	      "RotHeart is immune to ToxicGas");
	check(heart->spriteClass != nullptr &&
	          std::strcmp(heart->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "RotHeartSprite") == 0,
	      "RotHeart spriteClass is RotHeartSprite");
	check(heart->alignment == actors::Char::Alignment::ENEMY,
	      "RotHeart alignment ENEMY (Mob's constructor)");
	check(std::strcmp(heart->javaClassName(), kHeartName) == 0,
	      "RotHeart javaClassName");
}

void testHeartActAndImmobility() {
	const auto level = openLevel();
	const auto heart = addHeart(level, 40);

	heart->alerted = true;
	check(heart->act(), "act returns Mob.act's result");
	check(!heart->alerted, "act clears alerted");
	check(heart->reset(), "reset() is always true");

	heart->state = heart->WANDERING;
	heart->target = 12;
	// Java's override is empty. Direct calls on the RotHeart dispatch to it;
	// a Mob-typed call would bind Mob::beckon (the documented shadow).
	heart->beckon(31);
	check(heart->state == heart->WANDERING,
	      "beckon leaves the state alone");
	checkEq(heart->target, 12, "beckon leaves the target alone");

	// Contrast: the non-virtual Mob::beckon it hides would retarget.
	heart->Mob::beckon(31);
	checkEq(heart->target, 31, "Mob::beckon is the hidden base behaviour");

	heart->pos = 40;
	check(!heart->getCloser(41), "RotHeart::getCloser is always false");
	checkEq(heart->pos, 40, "the heart did not move");
}

void testHeartToxicGas() {
	// Open space: all 8 neighbours are passable -> 5 + 3*8.
	{
		const auto level = openLevel();
		const auto heart = addHeart(level, 40);

		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 41;
		foe->HP = foe->HT = 100;
		actors::Actor::add(foe);

		const spd::Class* const toxic = spd::findClass(kToxicGasName);
		checkEq(heart->defenseProc(foe.get(), 10), 10,
		        "defenseProc returns the damage");
		if (toxic == nullptr) {
			check(false, "ToxicGas is missing from the class registry");
		} else {
			checkEq(blobs::Blob::volumeAt(40, toxic), 29,
			        "an open heart seeds 5+3*8 ToxicGas");
		}
	}

	// Sealed pocket: every neighbour (diagonals included) is solid.
	{
		const auto level = openLevel();
		const auto heart = addHeart(level, 40);
		for (const int32_t n : watabou::PathFinder::NEIGHBOURS8) {
			level->map[static_cast<std::size_t>(40 + n)] =
				levels::Terrain::WALL;
		}
		level->buildFlagMaps();

		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 60;  // interior, away from the sealed pocket
		foe->HP = foe->HT = 100;
		actors::Actor::add(foe);

		const spd::Class* const toxic = spd::findClass(kToxicGasName);
		(void)heart->defenseProc(foe.get(), 10);
		if (toxic == nullptr) {
			check(false, "ToxicGas is missing from the class registry");
		} else {
			checkEq(blobs::Blob::volumeAt(40, toxic), 5,
			        "an enclosed heart seeds only 5 ToxicGas");
		}
	}
}

void testHeartDestroyKillsLashers() {
	const auto level = openLevel();
	const auto heart = addHeart(level, 40);
	const auto lasherA = addLasher(level, 30);
	const auto lasherB = addLasher(level, 50);

	const auto bystander = spd::makeRef<testmobs::MobTestMob>();
	bystander->pos = 60;
	bystander->HP = bystander->HT = 5;
	level->mobs.add(bystander);
	actors::Actor::add(bystander);

	// Mob.die's loot roll needs Dungeon.hero; an over-levelled hero gates it
	// out, and a dead hero skips Mob.destroy's unported tail.
	const auto heroRef = spd::makeRef<hero::Hero>();
	heroRef->pos = 41;
	heroRef->lvl = 33;  // > RotLasher maxLvl (29) + 2
	heroRef->HP = 0;
	heroRef->HT = 20;
	game::Dungeon::hero = heroRef;
	game::Dungeon::setHeroCharProvider(&heroProvider);

	const int32_t heartId = heart->id();
	const int32_t lasherAId = lasherA->id();
	const int32_t lasherBId = lasherB->id();

	heart->destroy();

	check(!level->mobs.contains(heart),
	      "destroy() removes the heart from the level");
	check(actors::Actor::findById(heartId) == nullptr,
	      "destroy() removes the heart from the scheduler");
	checkEq(lasherA->HP, 0, "the heart's destruction kills lasher A");
	checkEq(lasherB->HP, 0, "the heart's destruction kills lasher B");
	check(!level->mobs.contains(lasherA), "lasher A leaves the level");
	check(!level->mobs.contains(lasherB), "lasher B leaves the level");
	check(actors::Actor::findById(lasherAId) == nullptr,
	      "lasher A leaves the scheduler");
	check(actors::Actor::findById(lasherBId) == nullptr,
	      "lasher B leaves the scheduler");
	checkEq(bystander->HP, 5, "a non-lasher mob is untouched");
	check(level->mobs.contains(bystander),
	      "a non-lasher mob stays on the level");

	game::Dungeon::setHeroCharProvider(nullptr);
	game::Dungeon::hero = nullptr;
}

void testHeartBurning() {
	const auto level = openLevel();
	const auto heart = addHeart(level, 40);

	// An ordinary source is just damage.
	heart->damage(10, actors::Char::DamageSource("com.testmobs.TestDamage"));
	checkEq(heart->HP, 70, "a non-fire source damages normally");

	const int32_t id = heart->id();
	const auto burning = spd::makeRef<buffs::Burning>();
	heart->damage(10, actors::Char::DamageSource(*burning));

	checkEq(heart->HP, 0, "fire destroys the heart");
	check(!level->mobs.contains(heart), "the burnt heart leaves the level");
	check(actors::Actor::findById(id) == nullptr,
	      "the burnt heart leaves the scheduler");
}

void testHeartSave() {
	resetWorld();
	const auto heart = spd::makeRef<mobs::RotHeart>();
	heart->pos = 33;
	heart->HP = 47;
	heart->state = heart->PASSIVE;

	spd::Bundle bundle;
	heart->storeInBundle(bundle);
	check(bundle.contains("state"), "RotHeart writes the state tag");
	check(bundle.getString("state") == "PASSIVE",
	      "the PASSIVE state stores as PASSIVE");

	const auto restored = spd::makeRef<mobs::RotHeart>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->pos, 33, "pos round-trips");
	checkEq(restored->HP, 47, "HP round-trips");
	check(restored->state == restored->PASSIVE, "PASSIVE round-trips");
}

void testHeartRegistry() {
	resetWorld();
	const auto probe = spd::makeRef<mobs::RotHeart>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kHeartName);
	check(raw != nullptr, "RotHeart is registered");
	if (raw != nullptr) {
		check(std::strcmp(raw->javaClassName(), kHeartName) == 0,
		      "the registry built a RotHeart");
		delete raw;
	}
}

// ---------------------------------------------------------------------------
// Subprocess death case: throwJavaException aborts, so the refusal has to be
// observed from a child process (the tests/*_fatal.cpp pattern).
// ---------------------------------------------------------------------------

std::string selfExePath() {
#if defined(_WIN32)
	char buf[MAX_PATH];
	const DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
	if (n == 0 || n >= MAX_PATH) return std::string();
	return std::string(buf, n);
#else
	char buf[4096];
	const ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
	if (n <= 0) return std::string();
	buf[n] = '\0';
	return std::string(buf, static_cast<size_t>(n));
#endif
}

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

int runChild(const char* name) {
	if (std::strcmp(name, "rot-heart-die") != 0) {
		std::fprintf(stderr, "fatal-case: no such case '%s'\n", name);
		return kBadCase;
	}

	// Rebuild the world the parent would have: a level, the heart, and a
	// dead over-levelled hero so Mob.die's loot roll and destroy tail are
	// gated out before RotHeart::die's own unported drop.
	const auto level = openLevel();
	const auto heart = addHeart(level, 40);
	const auto heroRef = spd::makeRef<hero::Hero>();
	heroRef->pos = 41;
	heroRef->lvl = 33;
	heroRef->HP = 0;
	heroRef->HT = 20;
	game::Dungeon::hero = heroRef;
	game::Dungeon::setHeroCharProvider(&heroProvider);

	std::fprintf(stderr, "fatal-case %s: entering\n", name);
	heart->die();
	std::fprintf(stderr, "fatal-case %s: SURVIVED, expected abort\n", name);
	return kSurvived;
}

bool deathCasePasses(const std::string& exe) {
	const std::string cmd = "\"" + exe + "\" rot-heart-die";
	const int rc = std::system(cmd.c_str());
	const bool died = rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
	std::printf("  %-22s -> child exit %d (%s)\n", "rot-heart-die", rc,
	            died ? "aborted as expected" : "DID NOT ABORT");
	return died;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);
	testLasherDefaults();
	testLasherImmobility();
	testLasherWaiting();
	testLasherRegeneration();
	testLasherCombatNumbers();
	testLasherAttackProc();
	testLasherAttackScore();
	testLasherBurning();
	testLasherSave();
	testLasherRegistry();

	testHeartDefaults();
	testHeartActAndImmobility();
	testHeartToxicGas();
	testHeartDestroyKillsLashers();
	testHeartBurning();
	testHeartSave();
	testHeartRegistry();

	resetWorld();
	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr,
		             "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	check(deathCasePasses(exe),
	      "RotHeart::die refuses at the unported Rotberry drop");

	if (g_failures != 0) {
		std::fprintf(stderr, "%d/%d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("OK %d checks\n", g_checks);
	return 0;
}
