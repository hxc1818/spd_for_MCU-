// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa.
//
// WHAT THIS PINS (YogDzewa.java v4.0.3, 693 lines)
//  1. The instance initializers (:69-85, :109-151): HP == HT == 1000, EXP 50,
//     HUNTING state, viewDistance 12, the BOSS/IMMOVABLE/DEMONIC/STATIC
//     properties, the seeded fist-pair rotation (deterministic per depth, the
//     challenge list paired against a different fist) and the regular summon
//     rotation (Larva by default; the STRONGER_BOSSES mix with spawners).
//  2. notice() (:552-574): phase 0 -> 1 with fresh 10..15 cooldowns, and the
//     second notice draws nothing.
//  3. Invulnerability (:386-389): phase 0 always, and any live YogFist keeps
//     it invulnerable -- a stand-in fist registered under the real
//     "YogFist$..." prefix (YogFist itself is delivered at integration).
//     Damage while a fist lives is ignored.
//  4. Phase progression (:391-440): each 300 HP threshold spawns a fist and
//     advances the phase, the HP floor per phase, the cooldown drain from
//     damage taken, the phase-4 100 HP floor, and processFistDeath's
//     phase-5 burst (:359-379).
//  5. Larva (:641-672): stats, attackSkill 30, damageRoll/drRoll ranges,
//     registry round-trip.
//  6. Larva summoning in act() (:297-341): the free neighbour closest to the
//     hero, the rotation, the cooldown reset, and no summon when every
//     neighbour is occupied by a non-sheep.
//  7. updateVisibility (:474-489) with a real Hero, the observe hook and the
//     Light buff holding the hero's view distance.
//  8. Bundle round-trips (:598-639) for phase, cooldowns, the summon lists
//     (including a class that is not registered) and targeted cells; the
//     LockedFloor time credit in damage() (:434-438).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/YogDzewa.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace mobs = actors::mobs;
namespace levels = game::levels;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestHero;
using testmobs::TestLevel;

const char* const kYogName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa";
const char* const kLarvaName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$Larva";
const char* const kYogEyeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$YogEye";
const char* const kYogScorpioName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$YogScorpio";
const char* const kYogRipperName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$YogRipper";

const char* const kBurningFist =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$BurningFist";
const char* const kSoiledFist =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$SoiledFist";
const char* const kRottingFist =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$RottingFist";
const char* const kRustedFist =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$RustedFist";
const char* const kBrightFist =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$BrightFist";
const char* const kDarkFist =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$DarkFist";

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

void checkEq(const std::string& got, const std::string& want,
             const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %s, want %s)\n", what,
		             got.c_str(), want.c_str());
		++g_failures;
	}
}

int32_t bits(float f) {
	int32_t b;
	std::memcpy(&b, &f, sizeof(b));
	return b;
}

void checkBits(float got, float want, const char* what) {
	++g_checks;
	if (bits(got) != bits(want)) {
		std::fprintf(stderr, "FAIL: %s (got %#010x, want %#010x)\n", what,
		             static_cast<unsigned>(bits(got)),
		             static_cast<unsigned>(bits(want)));
		++g_failures;
	}
}

// The one live hero pointer the provider below returns (a real Hero, for the
// reads that go through Dungeon.hero rather than Dungeon.heroChar()).
hero::Hero*& realHeroSlot() {
	static hero::Hero* hero = nullptr;
	return hero;
}

actors::Char* realHeroProvider() {
	return realHeroSlot();
}

// Every test starts from a blank world.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	game::Dungeon::setObserveHookForTest(nullptr);
	realHeroSlot() = nullptr;
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::LimitedDrops::reset();
	game::Dungeon::challenges = 0;
	game::Dungeon::depth = 0;
	game::Dungeon::branch = 0;
	game::Dungeon::seed = 0;
	game::Statistics::reset();
	watabou::Random::resetGenerators();
}

// A 10x10 open level. Every actor sits on an interior cell.
spd::Ref<TestLevel> openLevel() {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 10, 10);
	game::Dungeon::level = level;
	return level;
}

// Places a regular exit at an interior cell, so addFist()'s exit-relative
// positions stay interior.
void addExit(TestLevel& level, int cell) {
	level.transitions.add(spd::makeRef<levels::features::LevelTransition>(
		level, cell,
		levels::features::LevelTransition::Type::REGULAR_EXIT));
}

spd::Ref<TestHero> installHero(int pos) {
	const auto hero = spd::makeRef<TestHero>();
	hero->pos = pos;
	hero->HP = 1000;
	hero->HT = 1000;
	actors::Actor::add(hero);
	testmobs::heroSlot() = hero.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);
	return hero;
}

spd::Ref<hero::Hero> installRealHero(int pos) {
	const auto h = spd::makeRef<hero::Hero>();
	h->pos = pos;
	h->HP = h->HT = 1000;
	game::Dungeon::hero = h;
	realHeroSlot() = h.get();
	game::Dungeon::setHeroCharProvider(&realHeroProvider);
	return h;
}

int g_observeCount = 0;
void countObserve() {
	++g_observeCount;
}

struct ObserveScope {
	ObserveScope() {
		g_observeCount = 0;
		game::Dungeon::setObserveHookForTest(&countObserve);
	}
	~ObserveScope() { game::Dungeon::setObserveHookForTest(nullptr); }
};

// LockedFloor.left is private; its own save key is the observable (the Goo
// test's trick).
float lockLeft(const spd::Ref<buffs::LockedFloor>& lock) {
	spd::Bundle bundle;
	lock->storeInBundle(bundle);
	return bundle.getFloat("left");
}

// A stand-in for YogFist, registered under the real base name's nested form so
// findFist()'s "YogFist" instanceof prefix matches. YogFist itself is ported in
// parallel and delivered at integration; this keeps the test self-contained.
const char* const kTestFistName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$TestFist";

class TestFist : public mobs::Mob {
public:
	TestFist() { HP = HT = 50; }
	const char* javaClassName() const override { return kTestFistName; }
};

const bool kTestFistRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$TestFist",
	TestFist);

std::string pairedFistOf(const std::string& fist) {
	if (fist == kBurningFist) return kSoiledFist;
	if (fist == kSoiledFist) return kBurningFist;
	if (fist == kRottingFist) return kRustedFist;
	if (fist == kRustedFist) return kRottingFist;
	if (fist == kBrightFist) return kDarkFist;
	if (fist == kDarkFist) return kBrightFist;
	return std::string();
}

bool isOneOfSixFists(const std::string& name) {
	return name == kBurningFist || name == kSoiledFist ||
	       name == kRottingFist || name == kRustedFist ||
	       name == kBrightFist || name == kDarkFist;
}

int countNamed(const spd::HashSet<spd::Ref<mobs::Mob>>& mobSet,
               const char* javaName) {
	int n = 0;
	for (const spd::Ref<mobs::Mob>& m : mobSet) {
		if (std::strcmp(m->javaClassName(), javaName) == 0) ++n;
	}
	return n;
}

int countNamed(const std::vector<std::string>& names, const char* javaName) {
	int n = 0;
	for (const std::string& s : names) {
		if (s == javaName) ++n;
	}
	return n;
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults and the seeded summon rotations
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	game::Dungeon::depth = 25;

	const auto yog = spd::makeRef<mobs::YogDzewa>();
	checkEq(yog->HP, 1000, "Yog HP");
	checkEq(yog->HT, 1000, "Yog HT");
	checkEq(yog->EXP, 50, "Yog EXP");
	checkEq(yog->viewDistance, 12, "Yog viewDistance");
	check(yog->state == yog->HUNTING, "Yog starts HUNTING");
	check(yog->alignment == actors::Char::Alignment::ENEMY,
	      "Yog alignment ENEMY");
	check(yog->properties().contains(actors::Char::Property::BOSS),
	      "Yog has the BOSS property");
	check(yog->properties().contains(actors::Char::Property::IMMOVABLE),
	      "Yog has the IMMOVABLE property");
	check(yog->properties().contains(actors::Char::Property::DEMONIC),
	      "Yog has the DEMONIC property");
	check(yog->properties().contains(actors::Char::Property::STATIC),
	      "Yog has the STATIC property");
	check(std::strcmp(yog->javaClassName(), kYogName) == 0,
	      "Yog javaClassName");

	checkEq(static_cast<long long>(yog->fistSummons.size()), 3,
	        "three fist summons");
	checkEq(static_cast<long long>(yog->challengeSummons.size()), 3,
	        "three challenge summons");
	for (const std::string& fist : yog->fistSummons) {
		check(isOneOfSixFists(fist), "a fist summon is one of the six fists");
	}
	// A challenge fist is never the pair of the fist at the same index, so
	// two fists of a pair can never spawn together.
	bool pairsMatch = true;
	for (std::size_t i = 0; i < yog->fistSummons.size(); i++) {
		if (pairedFistOf(yog->fistSummons[i]) == yog->challengeSummons[i]) {
			pairsMatch = false;
		}
	}
	check(pairsMatch, "no challenge fist pairs with the same-index fist");
	for (const std::string& challenge : yog->challengeSummons) {
		bool paired = false;
		for (const std::string& fist : yog->fistSummons) {
			if (pairedFistOf(fist) == challenge) paired = true;
		}
		check(paired, "every challenge fist is the pair of a fist summon");
	}

	checkEq(static_cast<long long>(yog->regularSummons.size()), 4,
	        "four regular summons without the challenge");
	checkEq(countNamed(yog->regularSummons, kLarvaName), 4,
	        "no spawners -> every regular summon is a Larva");

	// The fist selection is seeded by the depth, so it is deterministic.
	const auto again = spd::makeRef<mobs::YogDzewa>();
	check(yog->fistSummons == again->fistSummons,
	      "the fist rotation is deterministic per depth");
	check(yog->challengeSummons == again->challengeSummons,
	      "the challenge rotation is deterministic per depth");
	check(yog->regularSummons == again->regularSummons,
	      "the regular rotation is deterministic per depth");

	// STRONGER_BOSSES with four spawners alive: six summons, two Rippers and
	// four alternating Eye/Scorpio.
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	game::Statistics::spawnersAlive = 4;
	const auto strong = spd::makeRef<mobs::YogDzewa>();
	checkEq(static_cast<long long>(strong->regularSummons.size()), 6,
	        "six regular summons under STRONGER_BOSSES");
	checkEq(countNamed(strong->regularSummons, kYogRipperName), 2,
	        "two YogRippers");
	checkEq(countNamed(strong->regularSummons, kYogEyeName), 2, "two YogEyes");
	checkEq(countNamed(strong->regularSummons, kYogScorpioName), 2,
	        "two YogScorpios");
	checkEq(countNamed(strong->regularSummons, kLarvaName), 0,
	        "no Larvae with four spawners alive");
}

// ---------------------------------------------------------------------------
// 2. notice(): phase 0 -> 1 and the cooldowns
// ---------------------------------------------------------------------------

void testNotice() {
	resetWorld();
	const auto yog = spd::makeRef<mobs::YogDzewa>();
	checkEq(yog->phase, 0, "Yog starts in phase 0");
	check(yog->isInvulnerable("com.test.Hit"),
	      "phase 0 is invulnerable");

	yog->notice();
	checkEq(yog->phase, 1, "notice wakes the boss into phase 1");
	check(yog->summonCooldown >= 10.0f && yog->summonCooldown < 15.0f,
	      "notice sets a 10..15 summon cooldown");
	check(yog->abilityCooldown >= 10.0f && yog->abilityCooldown < 15.0f,
	      "notice sets a 10..15 ability cooldown");

	const float summon = yog->summonCooldown;
	const float ability = yog->abilityCooldown;
	yog->notice();
	checkBits(yog->summonCooldown, summon,
	          "a second notice draws no new summon cooldown");
	checkBits(yog->abilityCooldown, ability,
	          "a second notice draws no new ability cooldown");

	// act() notices a visible dormant boss and then runs the boss turn.
	{
		const auto level = openLevel();
		installHero(25);
		ObserveScope observe;
		const auto dormant = spd::makeRef<mobs::YogDzewa>();
		dormant->pos = 33;
		level->heroFOV[33] = true;
		check(dormant->act(), "the dormant act returns true");
		checkEq(dormant->phase, 1, "a visible dormant Yog wakes in act()");
		check(g_observeCount >= 1,
		      "a nearby hero makes the dormant act observe");
		level->heroFOV[33] = false;
	}
}

// ---------------------------------------------------------------------------
// 3. Fist-alive invulnerability
// ---------------------------------------------------------------------------

void testFistInvulnerability() {
	openLevel();
	const auto yog = spd::makeRef<mobs::YogDzewa>();
	yog->pos = 33;
	yog->phase = 1;

	check(!yog->isInvulnerable("com.test.Hit"),
	      "phase 1 with no fist is vulnerable");
	check(yog->findFist() == nullptr, "no fist found");

	const auto fist = spd::makeRef<TestFist>();
	fist->pos = 43;
	actors::Actor::add(fist);

	check(yog->findFist() == fist.get(),
	      "findFist finds the YogFist-prefixed stand-in");
	check(yog->isInvulnerable("com.test.Hit"),
	      "a live fist makes Yog invulnerable");

	const int32_t hp = yog->HP;
	yog->damage(100, actors::Char::DamageSource("com.test.Hit"));
	checkEq(yog->HP, hp, "damage is ignored while a fist lives");

	actors::Actor::remove(fist);
	check(yog->findFist() == nullptr, "the fist is gone");
	check(!yog->isInvulnerable("com.test.Hit"),
	      "without a fist phase 1 is vulnerable again");

	yog->phase = 0;
	check(yog->isInvulnerable("com.test.Hit"),
	      "phase 0 is invulnerable with no fist");
}

// ---------------------------------------------------------------------------
// 4. Phase progression, HP floors and processFistDeath
// ---------------------------------------------------------------------------

void testPhaseProgression() {
	// phase 1/2/3 -> next phase at HT - 300*phase.
	const int32_t phases[3] = {1, 2, 3};
	const int32_t dmgs[3] = {301, 601, 901};
	for (int i = 0; i < 3; i++) {
		const auto level = openLevel();
		addExit(*level, 55);
		const auto yog = spd::makeRef<mobs::YogDzewa>();
		yog->pos = 33;
		yog->phase = phases[i];
		yog->HP = yog->HT = 1000;
		yog->abilityCooldown = 0.0f;
		yog->summonCooldown = 0.0f;
		yog->fistSummons = {kTestFistName};
		yog->challengeSummons.clear();

		yog->damage(dmgs[i], actors::Char::DamageSource("com.test.Hit"));

		checkEq(yog->phase, phases[i] + 1, "damage crosses the phase");
		checkEq(yog->HP, 1000 - 300 * phases[i],
		        "HP is floored to HT - 300*oldPhase");
		checkBits(yog->abilityCooldown, 5.0f,
		          "the transition clamps the ability cooldown to 5");
		checkBits(yog->summonCooldown, 5.0f,
		          "the transition clamps the summon cooldown to 5");
		checkEq(countNamed(level->mobs, kTestFistName), 1,
		        "the transition spawns one fist");
	}

	// STRONGER_BOSSES spawns the paired challenge fist as well.
	{
		const auto level = openLevel();
		addExit(*level, 55);
		game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
		const auto yog = spd::makeRef<mobs::YogDzewa>();
		yog->pos = 33;
		yog->phase = 1;
		yog->HP = yog->HT = 1000;
		yog->fistSummons = {kTestFistName};
		yog->challengeSummons = {kTestFistName};
		yog->damage(301, actors::Char::DamageSource("com.test.Hit"));
		checkEq(yog->phase, 2, "the challenge transition still advances");
		checkEq(countNamed(level->mobs, kTestFistName), 2,
		        "the challenge spawns a second fist");
	}

	// The cooldown drain from damage taken (no threshold crossed).
	{
		openLevel();
		const auto yog = spd::makeRef<mobs::YogDzewa>();
		yog->pos = 33;
		yog->phase = 2;
		yog->HP = yog->HT = 1000;
		yog->abilityCooldown = 20.0f;
		yog->summonCooldown = 20.0f;
		yog->damage(100, actors::Char::DamageSource("com.test.Hit"));
		checkEq(yog->phase, 2, "100 damage at phase 2 crosses nothing");
		checkBits(yog->abilityCooldown, 10.0f,
		          "10 damage taken drains 1 ability cooldown");
		checkBits(yog->summonCooldown, 10.0f,
		          "10 damage taken drains 1 summon cooldown");
	}

	// Phase 4 floors HP at 100 and does not advance.
	{
		openLevel();
		const auto yog = spd::makeRef<mobs::YogDzewa>();
		yog->pos = 33;
		yog->phase = 4;
		yog->HP = yog->HT = 1000;
		yog->damage(901, actors::Char::DamageSource("com.test.Hit"));
		checkEq(yog->phase, 4, "phase 4 does not advance");
		checkEq(yog->HP, 100, "phase 4 floors HP at 100");

		// isAlive() stays true at 0 HP until the last fist dies.
		yog->HP = 0;
		check(yog->isAlive(), "phase 4 is alive at 0 HP");

		yog->processFistDeath();
		checkEq(yog->phase, 5, "the last fist's death enters phase 5");
		checkBits(yog->summonCooldown, -15.0f,
		          "phase 5 starts with a summon burst");
		check(!yog->isAlive(), "phase 5 at 0 HP is dead");

		// With a fist still alive, processFistDeath does nothing.
		const auto fist = spd::makeRef<TestFist>();
		fist->pos = 43;
		actors::Actor::add(fist);
		yog->phase = 4;
		yog->summonCooldown = 3.0f;
		yog->processFistDeath();
		checkEq(yog->phase, 4, "a living fist blocks phase 5");
		checkBits(yog->summonCooldown, 3.0f,
		          "a living fist leaves the summon cooldown alone");
	}
}

// ---------------------------------------------------------------------------
// 5. Larva stats, combat values and the registry
// ---------------------------------------------------------------------------

void testLarva() {
	resetWorld();
	const auto larva = spd::makeRef<mobs::YogDzewa::Larva>();
	checkEq(larva->HP, 20, "Larva HP");
	checkEq(larva->HT, 20, "Larva HT");
	checkEq(larva->defenseSkill_, 12, "Larva defenseSkill");
	checkEq(larva->viewDistance, buffs::Light::DISTANCE, "Larva viewDistance");
	checkEq(larva->EXP, 5, "Larva EXP");
	checkEq(larva->maxLvl, -2, "Larva maxLvl");
	check(larva->properties().contains(actors::Char::Property::DEMONIC),
	      "Larva has the DEMONIC property");
	check(larva->properties().contains(actors::Char::Property::BOSS_MINION),
	      "Larva has the BOSS_MINION property");
	check(std::strcmp(larva->javaClassName(), kLarvaName) == 0,
	      "Larva javaClassName");

	checkEq(larva->attackSkill(nullptr), 30, "Larva attackSkill is 30");

	const int64_t seed = 0x5151;
	std::vector<int32_t> gotRolls;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < 20; i++) gotRolls.push_back(larva->damageRoll());
	watabou::Random::popGenerator();
	std::vector<int32_t> wantRolls;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < 20; i++) {
		wantRolls.push_back(watabou::Random::NormalIntRange(15, 25));
	}
	watabou::Random::popGenerator();
	check(gotRolls == wantRolls,
	      "Larva damageRoll is exactly NormalIntRange(15,25)");

	watabou::Random::pushGenerator(seed);
	const int32_t wantDr =
		larva->Char::drRoll() + watabou::Random::NormalIntRange(0, 4);
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(seed);
	const int32_t gotDr = larva->drRoll();
	watabou::Random::popGenerator();
	checkEq(gotDr, wantDr, "Larva drRoll is Char's plus NormalIntRange(0,4)");

	spd::Bundlable* const raw = spd::newInstance(kLarvaName);
	check(raw != nullptr, "Larva is registered");
	if (raw != nullptr) {
		check(std::strcmp(raw->javaClassName(), kLarvaName) == 0,
		      "the registry builds a Larva");
		delete raw;
	}
}

// ---------------------------------------------------------------------------
// 6. Larva summoning in act()
// ---------------------------------------------------------------------------

void testLarvaSummon() {
	const auto level = openLevel();
	installHero(25);  // (5,2)
	const auto yog = spd::makeRef<mobs::YogDzewa>();
	yog->pos = 33;  // (3,3)
	yog->phase = 1;
	yog->abilityCooldown = 100.0f;
	yog->summonCooldown = 0.0f;
	yog->regularSummons = {kLarvaName, kYogEyeName};

	check(yog->act(), "Yog::act returns true");
	checkBits(yog->abilityCooldown, 99.0f,
	          "the ability cooldown ticks when not ready");
	check(yog->summonCooldown > 0.0f, "the summon cooldown is reset");
	checkEq(yog->regularSummons.front(), std::string(kYogEyeName),
	        "the summon rotation advances");

	mobs::Mob* spawned = nullptr;
	for (const spd::Ref<mobs::Mob>& m : level->mobs) {
		if (std::strcmp(m->javaClassName(), kLarvaName) == 0) {
			spawned = m.get();
		}
	}
	check(spawned != nullptr, "act summons a Larva");
	if (spawned != nullptr) {
		checkEq(spawned->pos, 24,
		        "the Larva takes the free neighbour closest to the hero");
		checkEq(spawned->HP, 20, "the summoned Larva has Larva stats");
	}

	// Every neighbour occupied by a non-sheep: no spawn, cooldown unchanged.
	openLevel();
	installHero(25);
	const auto blocked = spd::makeRef<mobs::YogDzewa>();
	blocked->pos = 33;
	blocked->phase = 1;
	blocked->abilityCooldown = 100.0f;
	blocked->summonCooldown = 0.0f;
	blocked->regularSummons = {kLarvaName};
	for (const int32_t i : watabou::PathFinder::NEIGHBOURS8) {
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = 33 + i;
		actors::Actor::add(enemy);
	}
	const std::size_t before = game::Dungeon::level->mobs.size();
	(void)blocked->act();
	checkEq(static_cast<long long>(game::Dungeon::level->mobs.size()),
	        static_cast<long long>(before),
	        "no summon when every neighbour is occupied");
	check(blocked->summonCooldown <= 0.0f,
	      "the failed summon leaves the cooldown unpushed");
}

// ---------------------------------------------------------------------------
// 7. updateVisibility with a real Hero and the Light buff
// ---------------------------------------------------------------------------

void testUpdateVisibility() {
	const auto level = openLevel();
	const auto h = installRealHero(44);
	ObserveScope observe;
	const auto yog = spd::makeRef<mobs::YogDzewa>();

	yog->phase = 1;
	yog->updateVisibility(*level);
	checkEq(level->viewDistance, 4, "phase 1 view distance is 4");
	checkEq(h->viewDistance, 4, "the hero's view distance follows");
	checkEq(g_observeCount, 1, "updateVisibility observes once");

	yog->phase = 3;
	yog->updateVisibility(*level);
	checkEq(level->viewDistance, 2, "phase 3 view distance is 2");
	checkEq(h->viewDistance, 2, "the hero's view distance follows again");

	game::Dungeon::challenges = game::Challenges::DARKNESS;
	yog->phase = 1;
	yog->updateVisibility(*level);
	checkEq(level->viewDistance, 2,
	        "DARKNESS caps the phase-1 view distance at 2");
	game::Dungeon::challenges = 0;

	// Light holds the hero's view distance.
	const auto light = spd::makeRef<buffs::Light>();
	check(light->attachTo(*h), "Light attaches to the hero");
	checkEq(h->viewDistance, buffs::Light::DISTANCE,
	        "Light raises the hero's view distance");
	yog->phase = 3;
	yog->updateVisibility(*level);
	checkEq(level->viewDistance, 2, "the level view distance still drops");
	checkEq(h->viewDistance, buffs::Light::DISTANCE,
	        "Light keeps the hero's view distance");
	light->detach();
}

// ---------------------------------------------------------------------------
// 8. Bundle round-trips and the LockedFloor credit
// ---------------------------------------------------------------------------

void testBundleRoundTrip() {
	resetWorld();
	const auto yog = spd::makeRef<mobs::YogDzewa>();
	yog->phase = 3;
	yog->abilityCooldown = 2.5f;
	yog->summonCooldown = 7.25f;
	yog->HP = 500;
	yog->HT = 1000;
	yog->fistSummons = {kBurningFist};
	yog->challengeSummons = {kSoiledFist};
	yog->regularSummons = {kLarvaName, kYogEyeName};
	yog->targetedCells = {12, 34};

	spd::Bundle parent;
	parent.putBundlable("y", yog.get());
	spd::Bundlable* const raw = parent.get("y");
	check(raw != nullptr, "YogDzewa is registered");
	if (raw == nullptr) return;

	auto* const restored = static_cast<mobs::YogDzewa*>(raw);
	spd::Bundle inner = parent.getBundle("y");
	restored->restoreFromBundle(inner);

	check(std::strcmp(restored->javaClassName(), kYogName) == 0,
	      "the registry builds a YogDzewa");
	checkEq(restored->phase, 3, "phase round-trips");
	checkBits(restored->abilityCooldown, 2.5f,
	          "the ability cooldown round-trips");
	checkBits(restored->summonCooldown, 7.25f,
	          "the summon cooldown round-trips");
	checkEq(restored->HP, 500, "HP round-trips through Mob/Char");
	checkEq(restored->HT, 1000, "HT round-trips through Mob/Char");
	check(restored->fistSummons == yog->fistSummons,
	      "the fist summons round-trip (unregistered names survive)");
	check(restored->challengeSummons == yog->challengeSummons,
	      "the challenge summons round-trip");
	check(restored->regularSummons == yog->regularSummons,
	      "the regular summons round-trip");
	check(restored->targetedCells == yog->targetedCells,
	      "the targeted cells round-trip");

	// A Larva round-trips through the same registry.
	const auto larva = spd::makeRef<mobs::YogDzewa::Larva>();
	larva->HP = 13;
	spd::Bundle larvaParent;
	larvaParent.putBundlable("l", larva.get());
	spd::Bundlable* const larvaRaw = larvaParent.get("l");
	check(larvaRaw != nullptr, "the registry builds a Larva for restore");
	if (larvaRaw != nullptr) {
		spd::Bundle larvaInner = larvaParent.getBundle("l");
		larvaRaw->restoreFromBundle(larvaInner);
		checkEq(static_cast<mobs::Mob*>(larvaRaw)->HP, 13,
		        "Larva HP round-trips");
	}
}

void testLockedFloorCredit() {
	const auto level = openLevel();
	const auto h = installHero(44);
	const auto lock = spd::makeRef<buffs::LockedFloor>();
	check(lock->attachTo(*h), "LockedFloor attaches to the hero stand-in");
	level->locked = true;

	const auto yog = spd::makeRef<mobs::YogDzewa>();
	yog->pos = 33;
	yog->phase = 1;
	yog->HP = yog->HT = 1000;

	lock->removeTime(20.0f);
	checkBits(lockLeft(lock), 30.0f, "LockedFloor lowered to 30");
	yog->damage(10, actors::Char::DamageSource("com.test.Hit"));
	checkBits(lockLeft(lock), 35.0f, "10 damage credits 5 LockedFloor time");

	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	lock->removeTime(5.0f);
	checkBits(lockLeft(lock), 30.0f, "LockedFloor back at 30");
	yog->HP = 1000;
	yog->damage(10, actors::Char::DamageSource("com.test.Hit"));
	checkBits(lockLeft(lock), 30.0f + 10.0f / 3.0f,
	          "under the challenge 10 damage credits 10/3");
}

}  // namespace

int main() {
	testDefaults();
	testNotice();
	testFistInvulnerability();
	testPhaseProgression();
	testLarva();
	testLarvaSummon();
	testUpdateVisibility();
	testBundleRoundTrip();
	testLockedFloorCredit();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
