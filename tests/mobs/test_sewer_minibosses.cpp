// Unit tests for the three Sewer minibosses:
//   com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FetidRat
//   ...GnollTrickster
//   ...GreatCrab
//
// WHAT THIS PINS
//  1. Instance-initializer defaults for all three: HP/HT, defenseSkill, EXP,
//     inherited maxLvl, spriteClass, MINIBOSS (and FetidRat's DEMONIC and
//     StenchGas immunity), the replaced WANDERING state, loot fields.
//  2. The Wandering override shared by all three: of two random destinations it
//     returns the one closer to the hero, consuming exactly two draws.
//  3. FetidRat: attackSkill 12; drRoll = Rat's drRoll then NormalIntRange(0,2);
//     attackProc's 1-in-3 Ooze (duration 20) and hero score penalty (not in
//     water, not for a non-hero); defenseProc seeds 20 StenchGas at its cell and
//     still returns the damage.
//  4. GnollTrickster: attackSkill 16; canAttack's Ballistica reach (adjacent is
//     never attackable, a clear line is, a wall stops it); attackProc's combo
//     counter, score loss from the second hit, Poison proc and Burning + Fire
//     proc; aggro's FOV gate; getCloser's combo reset and HUNTING branch;
//     combo save round-trip.
//  5. GreatCrab: the shell rules -- wand/ClericSpell damage from the hero is
//     negated (with the score penalty) unless it is surprised, paralysed,
//     invisible or not the target; defenseSkill returns INFINITE_EVASION
//     against its target, penalises the hero, and falls back to Mob otherwise;
//     getCloser's two-step budget.
//  6. die() (ALLY alignment: Mob's ENEMY loot tail is skipped) removes each
//     miniboss from level.mobs, and the inherited bundle round-trips keep the
//     saved fields while transient ones (GreatCrab.moving) reset. The registry
//     rebuilds all three from their dotted names.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/FetidRat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollTrickster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GreatCrab.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace buffs = actors::buffs;
namespace blobs = actors::blobs;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestHero;
using testmobs::TestLevel;

const char* const kFetidRatName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FetidRat";
const char* const kGnollTricksterName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollTrickster";
const char* const kGreatCrabName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GreatCrab";

const char* const kStenchGasName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StenchGas";
const char* const kOozeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kPoisonName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kClericSpellName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.ClericSpell";
const char* const kMysteryMeatName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat";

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
// held allies, no limited drops, zeroed quest scores, the default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::LimitedDrops::reset();
	game::Statistics::questScores = std::vector<int>(5, 0);
	watabou::Random::resetGenerators();
}

// A fully open 9x9 floor, installed as Dungeon.level. Every actor below sits on
// an interior cell (1..7): the border is solid and outside insideMap().
spd::Ref<TestLevel> openLevel() {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

// Installs a Char-level hero view. The Ref is returned so the caller keeps it
// alive: the provider only holds a raw pointer.
spd::Ref<TestHero> installHero(int pos) {
	const auto hero = spd::makeRef<TestHero>();
	hero->pos = pos;
	testmobs::heroSlot() = hero.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);
	return hero;
}

// The first seed whose first Random.Int(N) draw equals `want`.
template <int N>
int64_t seedWithInt(int want) {
	for (int64_t seed = 0; seed < 10000; seed++) {
		watabou::Random::pushGenerator(seed);
		const int got = watabou::Random::Int(N);
		watabou::Random::popGenerator();
		if (got == want) return seed;
	}
	return -1;
}

// The StenchGas blob seeded into Actor's scheduler, or null.
spd::Ref<blobs::Blob> findBlob(const char* javaName) {
	for (const spd::Ref<actors::Actor>& a : actors::Actor::all()) {
		if (a != nullptr &&
		    std::strcmp(a->javaClassName(), javaName) == 0) {
			return std::static_pointer_cast<blobs::Blob>(a);
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------------------
// 1. Defaults
// ---------------------------------------------------------------------------

void testFetidRatDefaults() {
	resetWorld();
	const auto rat = spd::makeRef<mobs::FetidRat>();

	checkEq(rat->HP, 20, "FetidRat HP");
	checkEq(rat->HT, 20, "FetidRat HT");
	checkEq(rat->defenseSkill_, 5, "FetidRat defenseSkill");
	checkEq(rat->EXP, 4, "FetidRat EXP");
	checkEq(rat->maxLvl, 5, "FetidRat inherits Rat's maxLvl");
	check(rat->alignment == actors::Char::Alignment::ENEMY,
	      "FetidRat alignment ENEMY");
	check(std::strcmp(rat->javaClassName(), kFetidRatName) == 0,
	      "FetidRat javaClassName");
	check(rat->spriteClass != nullptr &&
	          std::strcmp(rat->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "FetidRatSprite") == 0,
	      "FetidRat spriteClass");
	check(rat->properties().contains(actors::Char::Property::MINIBOSS),
	      "FetidRat has MINIBOSS");
	check(rat->properties().contains(actors::Char::Property::DEMONIC),
	      "FetidRat has DEMONIC");
	check(rat->state == rat->WANDERING,
	      "FetidRat starts in its own WANDERING state");

	// The trailing initializer block added StenchGas to immunities.
	check(rat->isImmune(actors::Char::DamageSource(kStenchGasName)),
	      "FetidRat is immune to StenchGas");
	const auto plainRat = spd::makeRef<mobs::Rat>();
	check(!plainRat->isImmune(actors::Char::DamageSource(kStenchGasName)),
	      "a plain Rat is not immune to StenchGas");

	checkEq(rat->attackSkill(nullptr), 12, "FetidRat attackSkill = 12");
}

void testGnollTricksterDefaults() {
	resetWorld();
	const auto trickster = spd::makeRef<mobs::GnollTrickster>();

	checkEq(trickster->HP, 20, "GnollTrickster HP");
	checkEq(trickster->HT, 20, "GnollTrickster HT");
	checkEq(trickster->defenseSkill_, 5, "GnollTrickster defenseSkill");
	checkEq(trickster->EXP, 5, "GnollTrickster EXP");
	checkEq(trickster->maxLvl, 8, "GnollTrickster inherits Gnoll's maxLvl");
	checkEq(trickster->combo, 0, "GnollTrickster combo starts at 0");
	check(trickster->loot == nullptr,
	      "GnollTrickster clears Gnoll's Gold Class slot");
	check(trickster->lootCategory.has_value() &&
	          *trickster->lootCategory ==
	              game::items::Generator::Category::MISSILE,
	      "GnollTrickster lootCategory is MISSILE");
	checkBits(trickster->lootChance_, bits(1.0f),
	          "GnollTrickster lootChance = 1f");
	check(trickster->properties().contains(
	          actors::Char::Property::MINIBOSS),
	      "GnollTrickster has MINIBOSS");
	check(trickster->state == trickster->WANDERING,
	      "GnollTrickster starts in its own WANDERING state");
	checkEq(trickster->attackSkill(nullptr), 16,
	        "GnollTrickster attackSkill = 16");
}

void testGreatCrabDefaults() {
	resetWorld();
	const auto crab = spd::makeRef<mobs::GreatCrab>();

	checkEq(crab->HP, 25, "GreatCrab HP");
	checkEq(crab->HT, 25, "GreatCrab HT");
	checkEq(crab->defenseSkill_, 0, "GreatCrab defenseSkill field is 0");
	checkBits(crab->baseSpeed, bits(1.0f), "GreatCrab baseSpeed = 1f");
	checkEq(crab->EXP, 6, "GreatCrab EXP");
	checkEq(crab->maxLvl, 9, "GreatCrab inherits Crab's maxLvl");
	checkEq(crab->moving, 0, "GreatCrab moving starts at 0");
	check(crab->loot != nullptr &&
	          std::strcmp(crab->loot, kMysteryMeatName) == 0,
	      "GreatCrab's loot slot keeps MysteryMeat's dotted name");
	checkBits(crab->lootChance_, bits(1.0f), "GreatCrab lootChance = 1f");
	check(crab->properties().contains(actors::Char::Property::MINIBOSS),
	      "GreatCrab has MINIBOSS");
	check(crab->state == crab->WANDERING,
	      "GreatCrab starts in its own WANDERING state");
}

// ---------------------------------------------------------------------------
// 2. The shared Wandering override
// ---------------------------------------------------------------------------

// Replays two Mob.Wandering::randomDestination draws, then checks the
// miniboss's Wandering returns the closer of the two to the hero.
template <typename MobT>
void testWanderingPicksCloser(const char* what) {
	resetWorld();
	const auto level = openLevel();
	const auto hero = installHero(10);  // (1,1), interior

	const auto mob = spd::makeRef<MobT>();
	mob->pos = 40;  // (4,4), interior

	mobs::Mob::Wandering base(*mob);
	auto* const wandering =
		static_cast<typename MobT::Wandering*>(mob->WANDERING.get());

	bool sawDistinct = false;
	for (int64_t seed = 0; seed < 60 && !sawDistinct; seed++) {
		watabou::Random::pushGenerator(seed);
		const int pos1 = base.randomDestination();
		const int pos2 = base.randomDestination();
		watabou::Random::popGenerator();

		watabou::PathFinder::buildDistanceMap(hero->pos, level->passable);
		const int d1 =
			watabou::PathFinder::distance[static_cast<size_t>(pos1)];
		const int d2 =
			watabou::PathFinder::distance[static_cast<size_t>(pos2)];
		if (pos1 == pos2 || d1 == d2) continue;
		sawDistinct = true;
		const int want = d2 < d1 ? pos2 : pos1;

		watabou::Random::pushGenerator(seed);
		const int got = wandering->randomDestination();
		watabou::Random::popGenerator();
		checkEq(got, want, what);
	}
	check(sawDistinct, "a seed exercises the closer-of-two Wandering choice");
}

// ---------------------------------------------------------------------------
// 3. FetidRat
// ---------------------------------------------------------------------------

void testFetidRatDrRoll() {
	resetWorld();
	const auto fetid = spd::makeRef<mobs::FetidRat>();
	const auto rat = spd::makeRef<mobs::Rat>();
	const int64_t seed = 0x5e7d;

	watabou::Random::pushGenerator(seed);
	const int32_t got = fetid->drRoll();
	watabou::Random::popGenerator();

	// Java: super.drRoll() (Rat's own override) THEN NormalIntRange(0, 2).
	watabou::Random::pushGenerator(seed);
	const int32_t base = rat->drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 2);
	watabou::Random::popGenerator();

	checkEq(got, base + extra,
	        "FetidRat drRoll = Rat::drRoll then NormalIntRange(0,2)");
}

void testFetidRatAttackProc() {
	// Ooze proc + hero score penalty on a dry cell.
	{
		resetWorld();
		openLevel();
		const auto rat = spd::makeRef<mobs::FetidRat>();
		rat->pos = 30;
		const auto hero = installHero(40);

		const int64_t seed = seedWithInt<3>(0);
		check(seed >= 0, "a seed procs the 1-in-3 Ooze");
		watabou::Random::pushGenerator(seed);
		const int32_t dmg = rat->attackProc(hero.get(), 5);
		watabou::Random::popGenerator();

		checkEq(dmg, 5, "FetidRat attackProc returns the damage");
		check(hero->buff(kOozeName) != nullptr,
		      "FetidRat procs Ooze on a 1-in-3 roll");
		checkEq(game::Statistics::questScores[0], -50,
		        "Ooze on the hero costs 50 quest score");
	}

	// Water at the hero's cell: the Ooze still lands, the score does not.
	{
		resetWorld();
		const auto level = openLevel();
		const auto rat = spd::makeRef<mobs::FetidRat>();
		rat->pos = 30;
		const auto hero = installHero(40);
		level->water[40] = 1;

		const int64_t seed = seedWithInt<3>(0);
		watabou::Random::pushGenerator(seed);
		rat->attackProc(hero.get(), 5);
		watabou::Random::popGenerator();

		check(hero->buff(kOozeName) != nullptr,
		      "Ooze still procs when the hero stands in water");
		checkEq(game::Statistics::questScores[0], 0,
		        "standing in water skips the score penalty");
	}

	// A non-hero target: Ooze yes, score no.
	{
		resetWorld();
		openLevel();
		const auto rat = spd::makeRef<mobs::FetidRat>();
		rat->pos = 30;
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 42;

		const int64_t seed = seedWithInt<3>(0);
		watabou::Random::pushGenerator(seed);
		rat->attackProc(foe.get(), 5);
		watabou::Random::popGenerator();

		check(foe->buff(kOozeName) != nullptr,
		      "Ooze procs on a non-hero target");
		checkEq(game::Statistics::questScores[0], 0,
		        "a non-hero target costs no quest score");
	}

	// A roll that is not 0 attaches nothing.
	{
		resetWorld();
		openLevel();
		const auto rat = spd::makeRef<mobs::FetidRat>();
		rat->pos = 30;
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 42;

		const int64_t seed = seedWithInt<3>(1);
		watabou::Random::pushGenerator(seed);
		rat->attackProc(foe.get(), 5);
		watabou::Random::popGenerator();

		check(foe->buff(kOozeName) == nullptr,
		      "a non-zero roll attaches no Ooze");
	}
}

void testFetidRatDefenseProc() {
	resetWorld();
	openLevel();
	const auto rat = spd::makeRef<mobs::FetidRat>();
	rat->pos = 40;
	const auto foe = spd::makeRef<TestEnemy>();
	foe->pos = 42;

	const int32_t result = rat->defenseProc(foe.get(), 7);
	checkEq(result, 7, "FetidRat defenseProc returns the damage");

	const spd::Ref<blobs::Blob> gas = findBlob(kStenchGasName);
	check(gas != nullptr, "defenseProc seeds a StenchGas blob");
	if (gas != nullptr) {
		checkEq(gas->cur[static_cast<size_t>(rat->pos)], 20,
		        "StenchGas is seeded with 20 at the rat's cell");
	}

	// Mob's defenseProc aggroed the attacker.
	check(rat->enemy == foe.get(), "defenseProc aggros the attacker");
}

void testFetidRatSave() {
	resetWorld();
	const auto rat = spd::makeRef<mobs::FetidRat>();
	rat->HP = 13;
	rat->alignment = actors::Char::Alignment::ALLY;

	spd::Bundle bundle;
	rat->storeInBundle(bundle);
	check(bundle.contains("rat_ally"),
	      "FetidRat inherits Rat's rat_ally save key");

	const auto restored = spd::makeRef<mobs::FetidRat>();
	checkEq(restored->HP, 20, "a fresh FetidRat starts at full HP");
	restored->restoreFromBundle(bundle);
	checkEq(restored->HP, 13, "FetidRat HP round-trips");
	checkEq(restored->HT, 20, "FetidRat HT round-trips");
	check(restored->alignment == actors::Char::Alignment::ALLY,
	      "FetidRat restore keeps Rat's ALLY alignment");
}

// ---------------------------------------------------------------------------
// 4. GnollTrickster
// ---------------------------------------------------------------------------

void testGnollTricksterCanAttack() {
	resetWorld();
	const auto level = openLevel();
	const auto trickster = spd::makeRef<mobs::GnollTrickster>();
	trickster->pos = 40;
	const auto foe = spd::makeRef<TestEnemy>();
	foe->pos = 42;

	check(trickster->canAttack(foe.get()),
	      "a clear 2-cell line is attackable through Ballistica");

	foe->pos = 41;
	check(!trickster->canAttack(foe.get()),
	      "adjacent enemies are never attackable (Java's !adjacent)");

	// A wall between the two stops the projectile short of the target.
	foe->pos = 42;
	level->map[41] = game::levels::Terrain::WALL;
	level->buildFlagMaps();
	check(!trickster->canAttack(foe.get()),
	      "a wall between stops the projectile");
}

void testGnollTricksterAttackProc() {
	// Poison: combo 1 + Int(4) = 2 -> effect 4.
	{
		resetWorld();
		openLevel();
		const auto trickster = spd::makeRef<mobs::GnollTrickster>();
		trickster->pos = 30;
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 42;
		trickster->combo = 1;

		const int64_t seed = seedWithInt<4>(2);
		watabou::Random::pushGenerator(seed);
		const int32_t dmg = trickster->attackProc(foe.get(), 6);
		watabou::Random::popGenerator();

		checkEq(dmg, 6, "attackProc returns the damage");
		checkEq(trickster->combo, 2, "attackProc increments combo");
		check(foe->buff(kPoisonName) != nullptr,
		      "a moderate effect applies Poison");
		check(foe->buff(kBurningName) == nullptr,
		      "Poison branch does not apply Burning");
		checkEq(game::Statistics::questScores[0], -50,
		        "combo >= 1 costs 50 quest score");
	}

	// Burning: combo 3 + Int(4) = 3 -> effect 6, on a flamable cell.
	{
		resetWorld();
		const auto level = openLevel();
		const auto trickster = spd::makeRef<mobs::GnollTrickster>();
		trickster->pos = 30;
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 42;
		level->flamable[42] = 1;
		trickster->combo = 3;

		const int64_t seed = seedWithInt<4>(3);
		watabou::Random::pushGenerator(seed);
		trickster->attackProc(foe.get(), 6);
		watabou::Random::popGenerator();

		check(foe->buff(kBurningName) != nullptr,
		      "a strong effect applies Burning");
		const spd::Ref<blobs::Blob> fire = findBlob(kFireName);
		check(fire != nullptr, "a flamable cell gets a Fire blob");
		if (fire != nullptr) {
			checkEq(fire->cur[42], 4, "Fire is seeded with 4");
		}
		checkEq(game::Statistics::questScores[0], -50,
		        "the Burning hit also costs 50 quest score");
	}

	// Already Burning: the strong effect falls through to Poison.
	{
		resetWorld();
		openLevel();
		const auto trickster = spd::makeRef<mobs::GnollTrickster>();
		trickster->pos = 30;
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 42;
		trickster->combo = 3;

		const int64_t seed = seedWithInt<4>(3);
		watabou::Random::pushGenerator(seed);
		trickster->attackProc(foe.get(), 6);  // applies Burning
		trickster->attackProc(foe.get(), 6);  // Burning already there
		watabou::Random::popGenerator();

		check(foe->buff(kPoisonName) != nullptr,
		      "a strong effect on an already-burning target applies Poison");
	}
}

void testGnollTricksterAggro() {
	// Empty FOV: Java skips the gate.
	{
		resetWorld();
		openLevel();
		const auto trickster = spd::makeRef<mobs::GnollTrickster>();
		const auto foe = spd::makeRef<TestEnemy>();
		trickster->aggro(foe.get());
		check(trickster->enemy == foe.get(),
		      "empty FOV aggro sets the enemy");
		check(trickster->state == trickster->HUNTING,
		      "empty FOV aggro enters HUNTING");
	}

	// Full-size FOV with the enemy hidden: no aggro.
	{
		resetWorld();
		const auto level = openLevel();
		const auto trickster = spd::makeRef<mobs::GnollTrickster>();
		trickster->fieldOfView.assign(
			static_cast<size_t>(level->length()), 0);
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 42;
		trickster->aggro(foe.get());
		check(trickster->enemy == nullptr,
		      "an unseen enemy is not aggroed");
		// The constructor put the trickster in its own WANDERING state;
		// a rejected aggro must not move it to HUNTING.
		check(trickster->state == trickster->WANDERING,
		      "a rejected aggro leaves the state alone");
	}

	// Visible: aggro.
	{
		resetWorld();
		const auto level = openLevel();
		const auto trickster = spd::makeRef<mobs::GnollTrickster>();
		trickster->fieldOfView.assign(
			static_cast<size_t>(level->length()), 0);
		trickster->fieldOfView[42] = 1;
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 42;
		trickster->aggro(foe.get());
		check(trickster->enemy == foe.get(),
		      "a visible enemy is aggroed");
	}
}

void testGnollTricksterGetCloser() {
	resetWorld();
	const auto level = openLevel();
	const auto trickster = spd::makeRef<mobs::GnollTrickster>();
	trickster->pos = 40;
	trickster->combo = 5;
	trickster->state = trickster->WANDERING;
	// getCloser() hands fieldOfView to Dungeon.findPath(), which indexes it as
	// a level-sized array. Char::act() would size it, but this is a direct call
	// that skips the turn.
	trickster->fieldOfView.assign(static_cast<size_t>(level->length()), 1);

	const bool moved = trickster->getCloser(42);
	check(moved, "wandering getCloser finds a step");
	checkEq(trickster->combo, 0, "getCloser resets combo");
	checkEq(trickster->pos, 41, "wandering getCloser stepped toward target");

	// HUNTING: the retreat branch, gated by enemySeen.
	trickster->pos = 40;
	trickster->combo = 5;
	trickster->state = trickster->HUNTING;
	trickster->enemySeen = false;
	check(!trickster->getCloser(42),
	      "HUNTING getCloser without a seen enemy returns false");
	checkEq(trickster->combo, 0, "HUNTING getCloser resets combo too");
	checkEq(trickster->pos, 40, "the short-circuited getFurther did not move");
}

void testGnollTricksterSave() {
	resetWorld();
	const auto trickster = spd::makeRef<mobs::GnollTrickster>();
	trickster->combo = 7;

	spd::Bundle bundle;
	trickster->storeInBundle(bundle);
	check(bundle.contains("combo"), "GnollTrickster writes combo");

	const auto restored = spd::makeRef<mobs::GnollTrickster>();
	checkEq(restored->combo, 0, "a fresh GnollTrickster starts at 0");
	restored->restoreFromBundle(bundle);
	checkEq(restored->combo, 7, "combo round-trips");
}

// ---------------------------------------------------------------------------
// 5. GreatCrab
// ---------------------------------------------------------------------------

void testGreatCrabGetCloser() {
	resetWorld();
	openLevel();
	const auto crab = spd::makeRef<mobs::GreatCrab>();
	crab->pos = 40;

	// target == pos makes Mob::getCloser return false without moving, so the
	// two-step budget is the only thing that can return true.
	check(!crab->getCloser(40), "first call defers to Mob::getCloser");
	checkEq(crab->moving, 1, "moving = 1 after the first call");
	check(!crab->getCloser(40), "second call defers to Mob::getCloser");
	checkEq(crab->moving, 2, "moving = 2 after the second call");
	check(crab->getCloser(40), "third call returns true");
	checkEq(crab->moving, 0, "the third call resets moving");
	check(!crab->getCloser(40), "the cycle restarts");
}

void testGreatCrabDamageBlock() {
	resetWorld();
	openLevel();
	const auto hero = installHero(30);
	const auto crab = spd::makeRef<mobs::GreatCrab>();
	crab->pos = 40;
	crab->state = crab->HUNTING;
	crab->enemySeen = true;
	crab->enemy = hero.get();

	// A wand hit from the hero is negated and costs quest score.
	crab->damage(5, actors::Char::DamageSource(kWandName));
	checkEq(crab->HP, 25, "wand damage from the hero is negated");
	checkEq(game::Statistics::questScores[0], -50,
	        "blocking a wand hit costs 50 quest score");

	// A ClericSpell is blocked the same way.
	game::Statistics::questScores[0] = 0;
	crab->damage(5, actors::Char::DamageSource(kClericSpellName));
	checkEq(crab->HP, 25, "ClericSpell damage is negated too");
	checkEq(game::Statistics::questScores[0], -50,
	        "blocking a ClericSpell costs 50 quest score");

	// Any other source goes through.
	game::Statistics::questScores[0] = 0;
	crab->damage(5, actors::Char::DamageSource("com.testmobs.TestDamage"));
	checkEq(crab->HP, 20, "non-wand damage is not blocked");
	checkEq(game::Statistics::questScores[0], 0,
	        "non-wand damage costs no quest score");

	// An invisible hero is not blocked. FLEEING keeps Mob::damage's unported
	// Wand-source target bookkeeping out of the way (it refuses for any other
	// state); the block condition only requires `state != SLEEPING`.
	hero->invisible = 1;
	crab->state = crab->FLEEING;
	crab->damage(5, actors::Char::DamageSource(kWandName));
	checkEq(crab->HP, 15, "an invisible hero's wand damage goes through");

	// Nor is a wand hit when the crab has not seen the hero.
	hero->invisible = 0;
	crab->enemySeen = false;
	crab->damage(5, actors::Char::DamageSource(kWandName));
	checkEq(crab->HP, 10, "an unseen hero's wand damage goes through");

	// Nor while paralysed.
	crab->enemySeen = true;
	crab->paralysed = 1;
	crab->damage(5, actors::Char::DamageSource(kWandName));
	checkEq(crab->HP, 5, "a paralysed crab cannot block");

	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
}

void testGreatCrabDefenseSkill() {
	resetWorld();
	openLevel();
	const auto hero = installHero(30);
	const auto crab = spd::makeRef<mobs::GreatCrab>();
	crab->pos = 40;
	crab->state = crab->HUNTING;
	crab->enemySeen = true;
	crab->enemy = hero.get();

	checkEq(crab->defenseSkill(hero.get()), actors::Char::INFINITE_EVASION,
	        "defenseSkill against the target is INFINITE_EVASION");
	checkEq(game::Statistics::questScores[0], -50,
	        "the hero-target block costs 50 quest score");

	// The block is not hero-specific: only the score penalty is.
	game::Statistics::questScores[0] = 0;
	const auto other = spd::makeRef<TestEnemy>();
	other->pos = 42;
	crab->enemy = other.get();
	checkEq(crab->defenseSkill(other.get()), actors::Char::INFINITE_EVASION,
	        "defenseSkill against a non-hero target still blocks");
	checkEq(game::Statistics::questScores[0], 0,
	        "a non-hero target costs no quest score");

	// A different attacker falls back to Mob's skill (defenseSkill_ = 0).
	const auto stranger = spd::makeRef<TestEnemy>();
	stranger->pos = 43;
	checkEq(crab->defenseSkill(stranger.get()), 0,
	        "a non-target attacker gets Mob's defenseSkill");

	// Sleeping crabs do not block.
	crab->state = crab->SLEEPING;
	crab->enemy = hero.get();
	checkEq(crab->defenseSkill(hero.get()), 0,
	        "a sleeping crab does not block");

	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
}

void testGreatCrabSave() {
	resetWorld();
	const auto crab = spd::makeRef<mobs::GreatCrab>();
	crab->HP = 10;
	crab->moving = 2;

	spd::Bundle bundle;
	crab->storeInBundle(bundle);

	const auto restored = spd::makeRef<mobs::GreatCrab>();
	restored->moving = 1;
	restored->restoreFromBundle(bundle);
	checkEq(restored->HP, 10, "GreatCrab HP round-trips");
	checkEq(restored->HT, 25, "GreatCrab HT round-trips");
	checkEq(restored->moving, 1,
	        "moving is transient: Java does not save it");
}

// ---------------------------------------------------------------------------
// 6. die() and the registry
// ---------------------------------------------------------------------------

template <typename MobT>
void testMinibossDie(const char* what) {
	resetWorld();
	const auto level = openLevel();
	const auto mob = spd::makeRef<MobT>();
	mob->pos = 40;
	// ALLY: Mob::die's ENEMY loot tail (which needs a hero and the unported
	// Heap drop) is skipped; the miniboss's own die() override still runs.
	mob->alignment = actors::Char::Alignment::ALLY;
	level->mobs.add(mob);
	actors::Actor::add(mob);

	mob->die();
	check(!mob->isAlive(), what);
	check(!level->mobs.contains(mob), "the dead miniboss leaves level.mobs");
	check(actors::Actor::findById(mob->id()) == nullptr,
	      "the dead miniboss leaves the scheduler");
}

void testRegistry() {
	resetWorld();
	const char* const names[] = {kFetidRatName, kGnollTricksterName,
	                             kGreatCrabName};
	for (const char* const name : names) {
		const std::unique_ptr<spd::Bundlable> raw(spd::newInstance(name));
		check(raw != nullptr, "miniboss registry entry resolves");
		if (raw != nullptr) {
			check(std::strcmp(raw->javaClassName(), name) == 0,
			      "the registry rebuilt the miniboss");
		}
	}
}

}  // namespace

int main() {
	testFetidRatDefaults();
	testGnollTricksterDefaults();
	testGreatCrabDefaults();

	testWanderingPicksCloser<mobs::FetidRat>(
		"FetidRat Wandering picks the closer draw");
	testWanderingPicksCloser<mobs::GnollTrickster>(
		"GnollTrickster Wandering picks the closer draw");
	testWanderingPicksCloser<mobs::GreatCrab>(
		"GreatCrab Wandering picks the closer draw");

	testFetidRatDrRoll();
	testFetidRatAttackProc();
	testFetidRatDefenseProc();
	testFetidRatSave();

	testGnollTricksterCanAttack();
	testGnollTricksterAttackProc();
	testGnollTricksterAggro();
	testGnollTricksterGetCloser();
	testGnollTricksterSave();

	testGreatCrabGetCloser();
	testGreatCrabDamageBlock();
	testGreatCrabDefenseSkill();
	testGreatCrabSave();

	testMinibossDie<mobs::FetidRat>("the FetidRat dies");
	testMinibossDie<mobs::GnollTrickster>("the GnollTrickster dies");
	testMinibossDie<mobs::GreatCrab>("the GreatCrab dies");

	testRegistry();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
