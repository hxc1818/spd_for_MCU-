// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist
// and its six nested fists: BurningFist, SoiledFist, RottingFist, RustedFist,
// BrightFist and DarkFist.
//
// WHAT THIS PINS (YogFist.java v4.0.3, 645 lines)
//  1. The base initializer (:67-81): HP == HT == 300, defenseSkill 20,
//     viewDistance Light.DISTANCE, EXP 25, maxLvl -2, HUNTING, BOSS+DEMONIC,
//     plus the Sleep immunity (:193-195) and the zero rangedCooldown.
//  2. Every subclass initializer: sprite names, FIERY/ACIDIC/ELECTRIC/
//     LARGE+INORGANIC properties, Frost/ToxicGas immunities and the
//     StormCloud/GeyserTrap resistances, and the no-ranged-cooldown fists.
//  3. attackSkill 36, damageRoll NormalIntRange(18,36) (22-44 for Rusted) and
//     drRoll = Char::drRoll() then NormalIntRange(0,15), replayed draw by draw.
//  4. act(): the rangedCooldown tick (paralysed and non-positive guards) and
//     the WANDERING -> HUNTING beckon when an invisible hero is not;
//  5. canAttack(): a MAGIC_BOLT line while the cooldown is spent, the
//     Mob::canAttack fallback otherwise.
//  6. doAttack(): adjacent melee, ranged zap + cooldown increment, and
//     BrightFist/DarkFist's no-op increment (:511-514, :577-580).
//  7. isNearYog()/isInvulnerable(): the exit + 3*width anchor with distance 4
//     (:114-126), and the base buff-driven invulnerability away from it.
//  8. damage(): the LockedFloor addTime(dmgTaken/2f), the STRONGER_BOSSES /4f
//     variant, and the immunity/invulnerability gates (:148-159).
//  9. BurningFist (:216-287): water evaporation, Fire seeding around the fist,
//     the burning zap and the water-target branch.
// 10. SoiledFist (:289-397): grass furrowing and spreading, the Yog-distance
//     and solid/grass exclusions, the grass-count damage reduction, the exact
//     Burning exemption, incomingDOT's Burning subtraction, and the Roots zap.
// 11. RottingFist (:399-464): ToxicGas seeding, water healing, the Bleeding
//     conversion (HP untouched), the Bleeding/Sickle bypasses, the 100-seed
//     zap and the Ooze melee proc.
// 12. RustedFist (:466-499): the 22-44 roll, the Viscosity$DeferedDamage
//     source passing through, the Cripple zap and the invulnerable gate.
// 13. BrightFist (:501-567) and DarkFist (:569-643): the blinding/light-
//     weakening zaps, and the half-HP clamp + teleport to WANDERING.
// 14. Bundle round-trips: ranged_cooldown through each fist's own save, and a
//     registry-built fist restored through putBundlable/get.
//
// FATAL PATHS, NOT RUN IN-PROCESS
//   * YogFist::doAttack(null): the null-enemy guard throws (re-exec case).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <climits>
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
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Sleep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/YogFist.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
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
namespace levels = game::levels;
namespace features = levels::features;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestHero;
using testmobs::TestLevel;

const char* const kBurningFistName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"BurningFist";
const char* const kSoiledFistName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"SoiledFist";
const char* const kRottingFistName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"RottingFist";
const char* const kRustedFistName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"RustedFist";
const char* const kBrightFistName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"BrightFist";
const char* const kDarkFistName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"DarkFist";

const char* const kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kBleedingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kRootsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";
const char* const kLightName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Light";
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kToxicGasName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kStormCloudName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StormCloud";
const char* const kGeyserTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GeyserTrap";
const char* const kDeferredDamageName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	"Viscosity$DeferedDamage";
const char* const kHarvestBleedTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sickle$HarvestBleedTracker";

int g_failures = 0;
int g_checks = 0;
int g_observes = 0;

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

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (got == nullptr || std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got %s, want %s)\n", what,
		             got == nullptr ? "<null>" : got, want);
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

void countObserve() { ++g_observes; }

// Dungeon::observe() is a loud stub in this build; tests that run a body which
// calls it install this recording no-op (Dungeon.h's test seam).
struct ObserveScope {
	ObserveScope() { game::Dungeon::setObserveHookForTest(&countObserve); }
	~ObserveScope() { game::Dungeon::setObserveHookForTest(nullptr); }
};

bool hasProp(const actors::Char& ch, actors::Char::Property p) {
	return ch.properties().contains(p);
}

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, no limited drops, no challenges, a fresh scoreboard and the
// default RNG stack. The observe hook is owned by each test's ObserveScope
// (clearing it here would undo a scope installed before openLevel()).
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::LimitedDrops::reset();
	game::Dungeon::challenges = 0;
	game::Dungeon::depth = 0;
	game::Statistics::reset();
	g_observes = 0;
	watabou::Random::resetGenerators();
}

// A 9x9 open floor installed as Dungeon.level. When exitCell >= 0 it is added
// as the REGULAR_EXIT transition, which fixes Level::exit() (the Yog anchor and
// the teleport-reachability checks read it). Interior cells are 1..7.
spd::Ref<TestLevel> openLevel(int exitCell = -1) {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	if (exitCell >= 0) {
		level->transitions.add(spd::makeRef<features::LevelTransition>(
			*level, exitCell, features::LevelTransition::Type::REGULAR_EXIT));
	}
	game::Dungeon::level = level;
	return level;
}

spd::Ref<TestHero> installHero(int pos = 14) {
	const auto hero = spd::makeRef<TestHero>();
	hero->pos = pos;
	hero->HP = 100;
	hero->HT = 100;
	testmobs::heroSlot() = hero.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);
	return hero;
}

spd::Ref<buffs::LockedFloor> attachLock(const spd::Ref<TestHero>& hero) {
	const auto lock = spd::makeRef<buffs::LockedFloor>();
	const bool attached = lock->attachTo(*hero);
	check(attached, "LockedFloor attaches to the hero stand-in");
	return lock;
}

// LockedFloor.left is private; its own save key is the observable.
float lockLeft(const spd::Ref<buffs::LockedFloor>& lock) {
	spd::Bundle bundle;
	lock->storeInBundle(bundle);
	return bundle.getFloat("left");
}

// A buff that grants immunity to one damage-source class name.
class ImmuneBuff : public testmobs::bufftest::NamedBuff {
public:
	explicit ImmuneBuff(const char* source)
		: NamedBuff("com.test.YogImmuneBuff"), source_(source) {}

	spd::ArrayList<spd::String> immunities() const override {
		spd::ArrayList<spd::String> list =
			testmobs::bufftest::NamedBuff::immunities();
		list.add(spd::String(source_));
		return list;
	}

private:
	const char* source_;
};

// First seed whose first Random draw is Int(bound) == want.
int64_t seedWithInt(int32_t bound, int32_t want) {
	for (int64_t seed = 1; seed < 100000; ++seed) {
		watabou::Random::pushGenerator(seed);
		const int32_t got = watabou::Random::Int(bound);
		watabou::Random::popGenerator();
		if (got == want) {
			return seed;
		}
	}
	return -1;
}

const spd::Class* fireClass() {
	return spd::findClass(kFireName);
}

const spd::Class* toxicGasClass() {
	return spd::findClass(kToxicGasName);
}

// ---------------------------------------------------------------------------
// Probes: expose Java's protected surface the way a Java test subclass would.
// ---------------------------------------------------------------------------

class ExposedBurningFist : public mobs::YogFist::BurningFist {
public:
	void castZap() { zap(); }
	float cooldownValue() const { return rangedCooldown; }
	void setCooldown(float value) { rangedCooldown = value; }
	bool canRangedInMeleeValue() const { return canRangedInMelee; }
	bool nearYog() { return isNearYog(); }
	void addCooldown() { incrementRangedCooldown(); }
};

class ExposedSoiledFist : public mobs::YogFist::SoiledFist {
public:
	void castZap() { zap(); }
	float cooldownValue() const { return rangedCooldown; }
	void setCooldown(float value) { rangedCooldown = value; }
};

class ExposedRottingFist : public mobs::YogFist::RottingFist {
public:
	void castZap() { zap(); }
	float cooldownValue() const { return rangedCooldown; }
	void setCooldown(float value) { rangedCooldown = value; }
};

class ExposedRustedFist : public mobs::YogFist::RustedFist {
public:
	void castZap() { zap(); }
	float cooldownValue() const { return rangedCooldown; }
	void setCooldown(float value) { rangedCooldown = value; }
};

class ExposedBrightFist : public mobs::YogFist::BrightFist {
public:
	void castZap() { zap(); }
	float cooldownValue() const { return rangedCooldown; }
	void setCooldown(float value) { rangedCooldown = value; }
	bool canRangedInMeleeValue() const { return canRangedInMelee; }
	void addCooldown() { incrementRangedCooldown(); }
};

class ExposedDarkFist : public mobs::YogFist::DarkFist {
public:
	void castZap() { zap(); }
	float cooldownValue() const { return rangedCooldown; }
	void setCooldown(float value) { rangedCooldown = value; }
	bool canRangedInMeleeValue() const { return canRangedInMelee; }
	void addCooldown() { incrementRangedCooldown(); }
};

// ---------------------------------------------------------------------------
// 1. Base defaults and the Sleep immunity
// ---------------------------------------------------------------------------

void testBaseDefaults() {
	openLevel();
	const auto fist = spd::makeRef<ExposedBurningFist>();

	checkEq(fist->HP, 300, "YogFist HP is 300");
	checkEq(fist->HT, 300, "YogFist HT is 300");
	checkEq(fist->defenseSkill_, 20, "YogFist defenseSkill field is 20");
	checkEq(fist->EXP, 25, "YogFist EXP is 25");
	checkEq(fist->maxLvl, -2, "YogFist maxLvl is -2");
	checkEq(fist->viewDistance, buffs::Light::DISTANCE,
	        "YogFist viewDistance is Light.DISTANCE");
	check(fist->state == fist->HUNTING, "YogFist starts HUNTING");
	check(fist->alignment == actors::Char::Alignment::ENEMY,
	      "YogFist alignment is ENEMY (Mob's constructor)");
	check(hasProp(*fist, actors::Char::Property::BOSS),
	      "YogFist has the BOSS property");
	check(hasProp(*fist, actors::Char::Property::DEMONIC),
	      "YogFist has the DEMONIC property");
	checkBits(fist->cooldownValue(), 0.0f, "YogFist starts with no cooldown");

	check(fist->isImmune(*spd::makeRef<buffs::Sleep>()),
	      "YogFist is immune to Sleep");
	// BurningFist carries Property.FIERY, which immunises Burning in Java.
	check(fist->isImmune(*spd::makeRef<buffs::Burning>()),
	      "BurningFist is immune to Burning");
}

// ---------------------------------------------------------------------------
// 2. Subclass identity: sprite names, properties, immunities, resistances
// ---------------------------------------------------------------------------

void testSubclassIdentity() {
	{
		openLevel();
		const auto fist = spd::makeRef<mobs::YogFist::BurningFist>();
		checkStr(fist->spriteClass,
		         "com.shatteredpixel.shatteredpixeldungeon.sprites."
		         "FistSprite$Burning",
		         "BurningFist spriteClass");
		checkStr(fist->javaClassName(), kBurningFistName,
		         "BurningFist javaClassName");
		check(hasProp(*fist, actors::Char::Property::FIERY),
		      "BurningFist has FIERY");
		check(fist->isImmune(*spd::makeRef<buffs::Frost>()),
		      "BurningFist is immune to Frost");
		checkBits(fist->resist(actors::Char::DamageSource(kStormCloudName)),
		          0.5f, "BurningFist resists StormCloud");
		checkBits(fist->resist(actors::Char::DamageSource(kGeyserTrapName)),
		          0.5f, "BurningFist resists GeyserTrap");
	}
	{
		openLevel();
		const auto fist = spd::makeRef<mobs::YogFist::SoiledFist>();
		checkStr(fist->spriteClass,
		         "com.shatteredpixel.shatteredpixeldungeon.sprites."
		         "FistSprite$Soiled",
		         "SoiledFist spriteClass");
		checkStr(fist->javaClassName(), kSoiledFistName,
		         "SoiledFist javaClassName");
	}
	{
		openLevel();
		const auto fist = spd::makeRef<mobs::YogFist::RottingFist>();
		checkStr(fist->spriteClass,
		         "com.shatteredpixel.shatteredpixeldungeon.sprites."
		         "FistSprite$Rotting",
		         "RottingFist spriteClass");
		checkStr(fist->javaClassName(), kRottingFistName,
		         "RottingFist javaClassName");
		check(hasProp(*fist, actors::Char::Property::ACIDIC),
		      "RottingFist has ACIDIC");
		check(fist->isImmune(actors::Char::DamageSource(kToxicGasName)),
		      "RottingFist is immune to ToxicGas");
	}
	{
		openLevel();
		const auto fist = spd::makeRef<mobs::YogFist::RustedFist>();
		checkStr(fist->spriteClass,
		         "com.shatteredpixel.shatteredpixeldungeon.sprites."
		         "FistSprite$Rusted",
		         "RustedFist spriteClass");
		checkStr(fist->javaClassName(), kRustedFistName,
		         "RustedFist javaClassName");
		check(hasProp(*fist, actors::Char::Property::LARGE),
		      "RustedFist has LARGE");
		check(hasProp(*fist, actors::Char::Property::INORGANIC),
		      "RustedFist has INORGANIC");
	}
	{
		openLevel();
		const auto fist = spd::makeRef<ExposedBrightFist>();
		checkStr(fist->spriteClass,
		         "com.shatteredpixel.shatteredpixeldungeon.sprites."
		         "FistSprite$Bright",
		         "BrightFist spriteClass");
		checkStr(fist->javaClassName(), kBrightFistName,
		         "BrightFist javaClassName");
		check(hasProp(*fist, actors::Char::Property::ELECTRIC),
		      "BrightFist has ELECTRIC");
		check(!fist->canRangedInMeleeValue(),
		      "BrightFist cannot range in melee");
	}
	{
		openLevel();
		const auto fist = spd::makeRef<ExposedDarkFist>();
		checkStr(fist->spriteClass,
		         "com.shatteredpixel.shatteredpixeldungeon.sprites."
		         "FistSprite$Dark",
		         "DarkFist spriteClass");
		checkStr(fist->javaClassName(), kDarkFistName,
		         "DarkFist javaClassName");
		check(!fist->canRangedInMeleeValue(), "DarkFist cannot range in melee");
	}
}

// ---------------------------------------------------------------------------
// 3. attackSkill / damageRoll / drRoll
// ---------------------------------------------------------------------------

void testBaseStats() {
	openLevel();
	const auto fist = spd::makeRef<ExposedBurningFist>();

	checkEq(fist->attackSkill(nullptr), 36, "attackSkill is 36");

	const int64_t seed = 0x70f157a1;
	constexpr int kDraws = 200;
	std::vector<int32_t> got;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; ++i) got.push_back(fist->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> want;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; ++i) {
		want.push_back(watabou::Random::NormalIntRange(18, 36));
	}
	watabou::Random::popGenerator();
	check(got == want, "base damageRoll is exactly NormalIntRange(18,36)");

	const int64_t drSeed = 0x70fd4;
	watabou::Random::pushGenerator(drSeed);
	const int32_t base = fist->Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 15);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 16);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(drSeed);
	const int32_t gotDr = fist->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 16);
	watabou::Random::popGenerator();
	checkEq(gotDr, base + extra,
	        "drRoll = Char::drRoll() then NormalIntRange(0,15)");
	checkEq(nextGot, nextExpected, "drRoll consumes exactly those two draws");

	const auto rusted = spd::makeRef<mobs::YogFist::RustedFist>();
	std::vector<int32_t> rustedGot;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; ++i) rustedGot.push_back(rusted->damageRoll());
	watabou::Random::popGenerator();
	std::vector<int32_t> rustedWant;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; ++i) {
		rustedWant.push_back(watabou::Random::NormalIntRange(22, 44));
	}
	watabou::Random::popGenerator();
	check(rustedGot == rustedWant,
	      "RustedFist damageRoll is exactly NormalIntRange(22,44)");
}

// ---------------------------------------------------------------------------
// 4. act(): the cooldown tick and the WANDERING beckon
// ---------------------------------------------------------------------------

void testActCooldownAndBeckon() {
	openLevel(40);
	const auto fist = spd::makeRef<ExposedBurningFist>();
	fist->pos = 10;

	fist->state = fist->PASSIVE;
	fist->setCooldown(5.0f);
	check(fist->act(), "act returns Mob::act's result");
	checkBits(fist->cooldownValue(), 4.0f, "act ticks the ranged cooldown");

	fist->paralysed = 1;
	fist->setCooldown(5.0f);
	(void)fist->act();
	checkBits(fist->cooldownValue(), 5.0f,
	          "a paralysed fist does not tick the cooldown");

	fist->paralysed = 0;
	fist->setCooldown(0.5f);
	(void)fist->act();
	checkBits(fist->cooldownValue(), -0.5f,
	          "a positive fractional cooldown decrements exactly like Java");

	fist->setCooldown(0.0f);
	(void)fist->act();
	checkBits(fist->cooldownValue(), 0.0f,
	          "a non-positive cooldown is left alone");

	// WANDERING with a visible hero: beckon + HUNTING + enemy.
	const auto hero = installHero(30);
	fist->paralysed = 1;
	fist->state = fist->WANDERING;
	fist->enemy = nullptr;
	fist->target = -1;
	(void)fist->act();
	check(fist->state == fist->HUNTING,
	      "act turns WANDERING into HUNTING when the hero is visible");
	check(fist->enemy == hero.get(), "act targets the visible hero");
	checkEq(fist->target, hero->pos, "beckon sets target to the hero cell");

	// An invisible hero does not trigger it.
	hero->invisible = 1;
	fist->state = fist->WANDERING;
	fist->enemy = nullptr;
	fist->target = -1;
	(void)fist->act();
	check(fist->state == fist->WANDERING,
	      "an invisible hero leaves the fist WANDERING");
	check(fist->enemy == nullptr, "no target is picked for an invisible hero");
}

// ---------------------------------------------------------------------------
// 5-6. canAttack and doAttack
// ---------------------------------------------------------------------------

void testCanAttack() {
	openLevel(40);
	const auto fist = spd::makeRef<ExposedBurningFist>();
	fist->pos = 10;  // (1,1)
	fist->setCooldown(0.0f);

	const auto farEnemy = spd::makeRef<TestEnemy>();
	farEnemy->pos = 14;  // (5,1): a clear MAGIC_BOLT line
	actors::Actor::add(farEnemy);
	check(fist->canAttack(farEnemy.get()),
	      "a clear MAGIC_BOLT line is attackable while the cooldown is spent");

	const auto blocker = spd::makeRef<TestEnemy>();
	blocker->pos = 11;  // (2,1) between
	actors::Actor::add(blocker);
	check(!fist->canAttack(farEnemy.get()),
	      "a char between the fist and its target blocks MAGIC_BOLT");

	fist->setCooldown(1.0f);
	const auto adjacent = spd::makeRef<TestEnemy>();
	adjacent->pos = 19;  // (1,2), adjacent to 10
	check(fist->canAttack(adjacent.get()),
	      "a positive cooldown falls back to Mob::canAttack (melee reach)");
}

void testDoAttack() {
	openLevel(40);
	const auto fist = spd::makeRef<ExposedBurningFist>();
	fist->pos = 10;
	fist->setCooldown(1.0f);

	const auto adjacent = spd::makeRef<TestEnemy>();
	adjacent->pos = 11;
	adjacent->HP = adjacent->HT = 100000;
	const bool meleed = fist->doAttack(adjacent.get());
	check(meleed, "adjacent doAttack returns Mob::doAttack's result");
	check(adjacent->HP < 100000, "adjacent doAttack deals melee damage");
	checkBits(fist->cooldown(), 1.0f, "the melee attack spends attackDelay");

	// A spent cooldown at range zaps and increments the cooldown first.
	fist->setCooldown(0.0f);
	const auto farEnemy = spd::makeRef<TestEnemy>();
	farEnemy->pos = 14;
	farEnemy->HP = farEnemy->HT = 100000;
	fist->enemy = farEnemy.get();

	const int64_t seed = 0x70fa77;
	watabou::Random::pushGenerator(seed);
	const float expected = watabou::Random::NormalFloat(8.0f, 12.0f);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const bool zapped = fist->doAttack(farEnemy.get());
	watabou::Random::popGenerator();
	check(zapped, "ranged doAttack returns true in the headless zap branch");
	checkBits(fist->cooldownValue(), expected,
	          "incrementRangedCooldown adds NormalFloat(8,12)");
	check(farEnemy->buff(kBurningName) != nullptr,
	      "BurningFist's ranged zap ignites a dry target");

	// BrightFist's increment is a no-op.
	const auto bright = spd::makeRef<ExposedBrightFist>();
	bright->pos = 10;
	bright->setCooldown(0.0f);
	bright->invisible = 1;  // guaranteed hit
	const auto foe = spd::makeRef<TestEnemy>();
	foe->pos = 14;
	foe->HP = foe->HT = 100;
	bright->enemy = foe.get();
	(void)bright->doAttack(foe.get());
	checkBits(bright->cooldownValue(), 0.0f,
	          "BrightFist's ranged attack has no cooldown");
	bright->addCooldown();
	checkBits(bright->cooldownValue(), 0.0f,
	          "BrightFist::incrementRangedCooldown is a no-op");
	check(foe->HP < 100, "BrightFist's zap damages the target");

	const auto dark = spd::makeRef<ExposedDarkFist>();
	dark->addCooldown();
	checkBits(dark->cooldownValue(), 0.0f,
	          "DarkFist::incrementRangedCooldown is a no-op");
}

// ---------------------------------------------------------------------------
// 7. isNearYog / isInvulnerable
// ---------------------------------------------------------------------------

void testInvulnerabilityNearYog() {
	openLevel(40);  // yogPos = 40 + 3*9 = 67
	const auto fist = spd::makeRef<ExposedBurningFist>();

	fist->pos = 67;
	check(fist->nearYog(), "exit + 3*width is the Yog anchor");
	check(fist->isInvulnerable("com.test.Source"),
	      "a fist on the anchor is invulnerable");

	fist->pos = 66;  // distance 1
	check(fist->nearYog(), "distance 1 is still near");
	fist->pos = 31;  // (4,3): distance 4
	check(fist->nearYog(), "distance 4 is the inclusive boundary");
	fist->pos = 22;  // (4,2): distance 5
	check(!fist->nearYog(), "distance 5 is not near");

	fist->pos = 10;
	check(!fist->isInvulnerable("com.test.Source"),
	      "away from Yog the base buff check applies");

	const auto invuln = spd::makeRef<testmobs::bufftest::NamedBuff>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
		"Invulnerability");
	check(invuln->attachTo(*fist), "Invulnerability attaches to a fist");
	check(fist->isInvulnerable("com.test.Source"),
	      "the Invulnerability buff makes a fist invulnerable away from Yog");
	invuln->detach();
}

// ---------------------------------------------------------------------------
// 8. damage(): the LockedFloor credit and its gates
// ---------------------------------------------------------------------------

void testLockedFloorCredit() {
	openLevel(40);
	const auto hero = installHero(30);
	const auto lock = attachLock(hero);
	const auto fist = spd::makeRef<ExposedBurningFist>();
	fist->pos = 10;
	fist->HP = fist->HT = 300;

	// addTime caps at 50, so start below the cap.
	lock->removeTime(20.0f);
	checkBits(lockLeft(lock), 30.0f, "LockedFloor lowered to 30");

	fist->damage(10, actors::Char::DamageSource("com.test.YogHit"));
	check(fist->HP < 300, "a plain source damages the fist");
	checkBits(lockLeft(lock), 35.0f,
	          "10 damage credits dmgTaken/2 LockedFloor time");

	lock->addTime(100.0f);
	lock->removeTime(20.0f);
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	fist->HP = 300;
	fist->damage(10, actors::Char::DamageSource("com.test.YogHit"));
	checkBits(lockLeft(lock), 32.5f,
	          "STRONGER_BOSSES credits dmgTaken/4 instead");

	game::Dungeon::challenges = 0;
	lock->addTime(100.0f);
	lock->removeTime(20.0f);
	const auto immune = spd::makeRef<ImmuneBuff>("com.test.YogImmuneHit");
	check(immune->attachTo(*fist), "the immunity buff attaches to the fist");
	fist->HP = 300;
	fist->damage(10, actors::Char::DamageSource("com.test.YogImmuneHit"));
	checkEq(fist->HP, 300, "an immune source deals no damage");
	checkBits(lockLeft(lock), 30.0f,
	          "an immune source credits no LockedFloor time");

	// Invulnerable (near Yog) takes and credits nothing.
	fist->pos = 67;
	fist->HP = 300;
	fist->damage(10, actors::Char::DamageSource("com.test.YogHit"));
	checkEq(fist->HP, 300, "an invulnerable fist takes no damage");
	checkBits(lockLeft(lock), 30.0f,
	          "an invulnerable fist credits no LockedFloor time");
}

// ---------------------------------------------------------------------------
// 9. BurningFist
// ---------------------------------------------------------------------------

void testBurningFist() {
	// act() evaporates the water it stands on.
	{
		const auto level = openLevel(40);
		const auto fist = spd::makeRef<ExposedBurningFist>();
		fist->pos = 10;
		fist->paralysed = 1;
		level->map[10] = levels::Terrain::WATER;
		(void)fist->act();
		checkEq(level->map[10], levels::Terrain::EMPTY,
		        "BurningFist act evaporates the water under it");
	}
	// act() seeds Fire 4 around the fist (NEIGHBOURS9, dry, non-solid).
	{
		openLevel(40);
		const auto fist = spd::makeRef<ExposedBurningFist>();
		fist->pos = 40;
		fist->paralysed = 1;
		(void)fist->act();
		const spd::Class* const fire = fireClass();
		checkEq(blobs::Blob::volumeAt(40, fire), 4,
		        "act seeds Fire 4 on the fist cell");
		checkEq(blobs::Blob::volumeAt(41, fire), 4,
		        "act seeds Fire 4 on a neighbour");
		checkEq(blobs::Blob::volumeAt(31, fire), 4,
		        "act seeds Fire 4 on the previous row");
		(void)fist->act();
		checkEq(blobs::Blob::volumeAt(40, fire), 4,
		        "a cell already at volume 4 is not re-seeded");
	}
	// zap(): dry target ignites, water target evaporates instead.
	{
		openLevel(40);
		const auto fist = spd::makeRef<ExposedBurningFist>();
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 40;
		foe->HP = foe->HT = 1000;
		fist->enemy = foe.get();
		fist->castZap();
		check(foe->buff(kBurningName) != nullptr,
		      "BurningFist zap ignites a dry target");
	}
	{
		const auto level = openLevel(40);
		const auto fist = spd::makeRef<ExposedBurningFist>();
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 40;
		foe->HP = foe->HT = 1000;
		fist->enemy = foe.get();
		level->map[40] = levels::Terrain::WATER;
		fist->castZap();
		checkEq(level->map[40], levels::Terrain::EMPTY,
		        "BurningFist zap evaporates water on the target cell");
		check(foe->buff(kBurningName) == nullptr,
		      "a water target is not ignited");
	}
}

// ---------------------------------------------------------------------------
// 10. SoiledFist
// ---------------------------------------------------------------------------

void testSoiledFist() {
	const ObserveScope observe;

	// act() spreads grass to every spreadable neighbour.
	{
		const auto level = openLevel();  // exit 0 -> yogPos 27 (0,3)
		const auto fist = spd::makeRef<ExposedSoiledFist>();
		// (6,6): every neighbour is interior and more than Chebyshev
		// distance 4 from Yog (Level.distance is max(|dx|,|dy|)).
		fist->pos = 60;
		fist->paralysed = 1;
		(void)fist->act();
		checkEq(g_observes, 1, "SoiledFist act calls Dungeon.observe once");
		int grass = 0;
		for (const int32_t i : watabou::PathFinder::NEIGHBOURS9) {
			if (level->map[static_cast<std::size_t>(60 + i)] ==
			    levels::Terrain::GRASS) {
				++grass;
			}
		}
		checkEq(grass, 9, "act turns all nine neighbours into GRASS");
	}
	// act() furrows existing grass.
	{
		const auto level = openLevel(40);
		const auto fist = spd::makeRef<ExposedSoiledFist>();
		fist->pos = 10;
		fist->paralysed = 1;
		for (const int32_t i : watabou::PathFinder::NEIGHBOURS9) {
			level->map[static_cast<std::size_t>(10 + i)] =
				levels::Terrain::GRASS;
		}
		(void)fist->act();
		int furrowed = 0;
		for (const int32_t i : watabou::PathFinder::NEIGHBOURS9) {
			if (level->map[static_cast<std::size_t>(10 + i)] ==
			    levels::Terrain::FURROWED_GRASS) {
				++furrowed;
			}
		}
		check(furrowed >= 1,
		      "act furrows at least one GRASS tile (chances never picks 0)");
	}
	// The Yog-distance gate: cells within 4 stay untouched.
	{
		const auto level = openLevel(40);  // yogPos = 67 (4,7)
		const auto fist = spd::makeRef<ExposedSoiledFist>();
		fist->pos = 31;  // (4,3)
		fist->paralysed = 1;
		(void)fist->act();
		checkEq(level->map[22], levels::Terrain::GRASS,
		        "a cell 5 away from Yog is spread");  // (4,2)
		checkEq(level->map[32], levels::Terrain::EMPTY,
		        "a cell 4 away from Yog is left alone");  // (4,3)
	}
	// damage(): six grass neighbours null the damage.
	{
		openLevel();
		const auto fist = spd::makeRef<ExposedSoiledFist>();
		fist->pos = 60;  // far enough from Yog not to be invulnerable
		fist->HP = fist->HT = 300;
		fist->damage(12, actors::Char::DamageSource("com.test.YogHit"));
		checkEq(fist->HP, 288, "with no grass the full damage lands");
	}
	{
		const auto level = openLevel();
		const auto fist = spd::makeRef<ExposedSoiledFist>();
		fist->pos = 60;
		fist->HP = fist->HT = 300;
		int placed = 0;
		for (const int32_t i : watabou::PathFinder::NEIGHBOURS9) {
			if (placed == 6) break;
			level->map[static_cast<std::size_t>(60 + i)] =
				levels::Terrain::FURROWED_GRASS;
			++placed;
		}
		fist->damage(12, actors::Char::DamageSource("com.test.YogHit"));
		checkEq(fist->HP, 300,
		        "six grass neighbours scale the damage to zero");
	}
	// A Burning source is exempt (exact class).
	{
		openLevel();
		const auto fist = spd::makeRef<ExposedSoiledFist>();
		fist->pos = 60;
		fist->HP = fist->HT = 300;
		const auto burning = spd::makeRef<buffs::Burning>();
		fist->damage(12, actors::Char::DamageSource(*burning));
		checkEq(fist->HP, 300,
		        "an exact Burning source deals no damage to SoiledFist");
	}
	// incomingDOT() subtracts the attached Burning from the base total.
	{
		openLevel(40);
		const auto fist = spd::makeRef<ExposedSoiledFist>();
		const spd::Ref<buffs::Burning> burning =
			buffs::Buff::affect<buffs::Burning>(fist, kBurningName);
		// A fresh Burning has left == 0; reigniting gives it its 8-turn
		// duration so totalIncomingDMG is positive, as in real play.
		burning->reignite(*fist);
		check(fist->buff(kBurningName) != nullptr,
		      "Burning attached to the SoiledFist");
		fist->needsIncomingDOTUpdate = true;
		checkEq(fist->incomingDOT(), 0,
		        "SoiledFist incomingDOT ignores Burning's total");
		fist->needsIncomingDOTUpdate = true;
		check(static_cast<actors::Char&>(*fist).incomingDOT() > 0,
		      "the base incomingDOT still counts Burning");
	}
	// zap(): a guaranteed hit roots the enemy and spreads grass around it.
	{
		const auto level = openLevel(40);
		const auto fist = spd::makeRef<ExposedSoiledFist>();
		fist->pos = 10;
		fist->invisible = 1;  // guaranteed hit
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 12;  // (3,1): every neighbour is > 4 from Yog
		foe->HP = foe->HT = 1000;
		fist->enemy = foe.get();
		const int observesBefore = g_observes;
		fist->castZap();
		check(foe->buff(kRootsName) != nullptr,
		      "SoiledFist zap roots the target");
		check(g_observes == observesBefore + 1,
		      "SoiledFist zap calls Dungeon.observe once");
		int grass = 0;
		for (const int32_t i : watabou::PathFinder::NEIGHBOURS9) {
			const int32_t terrain =
				level->map[static_cast<std::size_t>(12 + i)];
			if (terrain == levels::Terrain::GRASS ||
			    terrain == levels::Terrain::FURROWED_GRASS) {
				++grass;
			}
		}
		check(grass >= 1, "SoiledFist zap spreads grass around the target");
	}
}

// ---------------------------------------------------------------------------
// 11. RottingFist
// ---------------------------------------------------------------------------

void testRottingFist() {
	// act() seeds ToxicGas and heals in water.
	{
		const auto level = openLevel(40);
		const auto fist = spd::makeRef<ExposedRottingFist>();
		fist->pos = 40;
		fist->HP = 100;
		fist->HT = 300;
		fist->paralysed = 1;
		level->water[40] = 1;
		(void)fist->act();
		checkEq(fist->HP, 106, "RottingFist heals HT/50 while standing in water");
		check(level->blobs.get(toxicGasClass()) != nullptr,
		      "act seeds a ToxicGas blob");
		level->water[40] = 0;
		(void)fist->act();
		checkEq(fist->HP, 106, "no healing outside water");
	}
	// damage() converts direct damage to Bleeding.
	{
		openLevel();
		const auto fist = spd::makeRef<ExposedRottingFist>();
		fist->pos = 60;  // far enough from Yog not to be invulnerable
		fist->HP = fist->HT = 300;
		fist->damage(10, actors::Char::DamageSource("com.test.YogHit"));
		checkEq(fist->HP, 300, "the converted hit costs no HP");
		const spd::Ref<buffs::Buff> bleeding = fist->buff(kBleedingName);
		check(bleeding != nullptr, "RottingFist converts damage to Bleeding");
		if (bleeding != nullptr) {
			const float level = static_cast<buffs::Bleeding*>(bleeding.get())
			                        ->level();
			check(level >= 3.0f && level <= 6.0f,
			      "Bleeding level is the NormalFloat(3,6) of set(6)");

			// A Bleeding source bypasses the conversion.
			fist->HP = 300;
			fist->damage(10, actors::Char::DamageSource(*bleeding));
			checkEq(fist->HP, 290, "a Bleeding source damages normally");
		}

		// A Sickle HarvestBleedTracker bypasses it too.
		const auto tracker =
			spd::makeRef<testmobs::bufftest::NamedBuff>(
				kHarvestBleedTrackerName);
		check(tracker->attachTo(*fist), "HarvestBleedTracker attaches");
		fist->HP = 300;
		fist->damage(10, actors::Char::DamageSource("com.test.YogHit"));
		checkEq(fist->HP, 290,
		        "with the Sickle tracker attached damage is not converted");
		tracker->detach();
	}
	// zap() seeds 100 ToxicGas on the target cell.
	{
		const auto level = openLevel(40);
		const auto fist = spd::makeRef<ExposedRottingFist>();
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 40;
		fist->enemy = foe.get();
		fist->castZap();
		const auto gas = level->blobs.get(toxicGasClass());
		check(gas != nullptr, "RottingFist zap creates the ToxicGas blob");
		if (gas != nullptr) {
			checkEq(gas->cur[40], 100, "the zap seeds exactly 100 ToxicGas");
		}
	}
	// attackProc() oozes on Int(2) == 0.
	{
		openLevel(40);
		const auto fist = spd::makeRef<ExposedRottingFist>();
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 40;
		foe->HP = foe->HT = 1000;
		const int64_t seed = seedWithInt(2, 0);
		check(seed != -1, "found an Int(2)==0 seed");
		if (seed != -1) {
			watabou::Random::pushGenerator(seed);
			(void)fist->attackProc(foe.get(), 5);
			watabou::Random::popGenerator();
			const spd::Ref<buffs::Buff> ooze = foe->buff(
				"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze");
			check(ooze != nullptr, "RottingFist melee applies Ooze");
			if (ooze != nullptr) {
				spd::Bundle b;
				ooze->storeInBundle(b);
				checkBits(b.getFloat("left"), buffs::Ooze::DURATION,
				          "Ooze is set to Ooze.DURATION");
			}
		}
	}
}

// ---------------------------------------------------------------------------
// 12. RustedFist
// ---------------------------------------------------------------------------

void testRustedFist() {
	// A source already named Viscosity$DeferedDamage takes the else branch.
	{
		openLevel();
		const auto fist = spd::makeRef<ExposedRustedFist>();
		fist->pos = 60;  // far enough from Yog not to be invulnerable
		fist->HP = fist->HT = 300;
		fist->damage(10, actors::Char::DamageSource(kDeferredDamageName));
		checkEq(fist->HP, 290,
		        "a DeferedDamage source goes through super.damage");
	}
	// While invulnerable (near Yog) a plain source is a no-op, not a refusal.
	{
		openLevel(13);  // yogPos = 13 + 27 = 40
		const auto fist = spd::makeRef<ExposedRustedFist>();
		fist->pos = 40;
		fist->HP = fist->HT = 300;
		fist->damage(10, actors::Char::DamageSource("com.test.YogHit"));
		checkEq(fist->HP, 300,
		        "an invulnerable RustedFist takes no damage");
	}
	// A plain hit away from Yog routes into the ported
	// Viscosity.DeferedDamage instead of refusing.
	{
		openLevel(40);
		const auto fist = spd::makeRef<ExposedRustedFist>();
		fist->pos = 10;
		fist->HP = fist->HT = 300;
		fist->damage(10, actors::Char::DamageSource("com.test.YogHit"));
		check(fist->buff(kDeferredDamageName) != nullptr,
		      "a plain hit attaches Viscosity$DeferedDamage");
		checkEq(fist->HP, 300,
		        "the deferred hit itself deals no immediate HP loss");
	}
	// zap() applies Cripple for 4 turns.
	{
		openLevel(40);
		const auto fist = spd::makeRef<ExposedRustedFist>();
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 40;
		foe->HP = foe->HT = 1000;
		fist->enemy = foe.get();
		fist->castZap();
		const spd::Ref<buffs::Buff> cripple = foe->buff(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple");
		check(cripple != nullptr, "RustedFist zap applies Cripple");
		if (cripple != nullptr) {
			// affect(..., duration) spends, so cooldown is duration - now.
			checkBits(cripple->cooldown(), 4.0f - actors::Actor::now(),
			          "Cripple is applied for 4 turns");
		}
	}
}

// ---------------------------------------------------------------------------
// 13. BrightFist and DarkFist
// ---------------------------------------------------------------------------

void testBrightFist() {
	// zap() blinds a hit target.
	{
		openLevel(40);
		const auto fist = spd::makeRef<ExposedBrightFist>();
		fist->pos = 10;
		fist->invisible = 1;  // guaranteed hit
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 40;
		foe->HP = foe->HT = 100;
		fist->enemy = foe.get();
		fist->castZap();
		check(foe->HP >= 80 && foe->HP <= 90,
		      "BrightFist zap deals NormalIntRange(10,20)");
		const spd::Ref<buffs::Buff> blind = foe->buff(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
			"Blindness");
		check(blind != nullptr, "BrightFist zap applies Blindness");
		if (blind != nullptr) {
			checkBits(blind->cooldown(), buffs::Blindness::DURATION / 2.0f,
			          "Blindness lasts half its DURATION");
		}
	}
	// Crossing half HP clamps, teleports and goes WANDERING; the hero is
	// blinded when one exists.
	{
		openLevel(40);
		const auto hero = installHero(30);
		const auto fist = spd::makeRef<ExposedBrightFist>();
		fist->pos = 10;
		fist->HP = fist->HT = 300;
		fist->damage(160, actors::Char::DamageSource("com.test.BigHit"));
		checkEq(fist->HP, 150, "BrightFist clamps to half HP");
		check(fist->state == fist->WANDERING,
		      "BrightFist teleports into WANDERING");
		const spd::Ref<buffs::Buff> blind = hero->buff(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
			"Blindness");
		check(blind != nullptr, "the half-HP reaction blinds the hero");
		if (blind != nullptr) {
			checkBits(blind->cooldown(), buffs::Blindness::DURATION * 1.5f,
			          "the hero's Blindness lasts 1.5x DURATION");
		}
	}
}

void testDarkFist() {
	const ObserveScope observe;

	// zap() weakens an attached Light by 50.
	{
		openLevel(40);
		const auto fist = spd::makeRef<ExposedDarkFist>();
		fist->pos = 10;
		fist->invisible = 1;  // guaranteed hit
		const auto foe = spd::makeRef<TestEnemy>();
		foe->pos = 40;
		foe->HP = foe->HT = 100;
		const spd::Ref<buffs::Light> light =
			buffs::Buff::affect<buffs::Light>(foe, kLightName);
		const float before = light->cooldown();
		fist->enemy = foe.get();
		fist->castZap();
		check(foe->HP >= 80 && foe->HP <= 90,
		      "DarkFist zap deals NormalIntRange(10,20)");
		checkBits(light->cooldown(), before - 50.0f,
		          "DarkFist zap weakens Light by 50");
	}
	// Crossing half HP detaches the hero's Light and teleports.
	{
		openLevel(40);
		const auto hero = installHero(30);
		buffs::Buff::affect<buffs::Light>(hero, kLightName);
		check(hero->buff(kLightName) != nullptr, "the hero carries Light");
		const auto fist = spd::makeRef<ExposedDarkFist>();
		fist->pos = 10;
		fist->HP = fist->HT = 300;
		fist->damage(160, actors::Char::DamageSource("com.test.BigHit"));
		checkEq(fist->HP, 150, "DarkFist clamps to half HP");
		check(fist->state == fist->WANDERING,
		      "DarkFist teleports into WANDERING");
		check(hero->buff(kLightName) == nullptr,
		      "the half-HP reaction detaches the hero's Light");
	}
}

// ---------------------------------------------------------------------------
// 14. Bundle round-trips
// ---------------------------------------------------------------------------

void testBundleRoundTrip() {
	// ranged_cooldown through each concrete class's own save.
	{
		openLevel();
		const auto burning = spd::makeRef<ExposedBurningFist>();
		burning->setCooldown(7.5f);
		spd::Bundle b;
		burning->storeInBundle(b);
		checkBits(b.getFloat("ranged_cooldown"), 7.5f,
		          "BurningFist saves ranged_cooldown");
		const auto restored = spd::makeRef<ExposedBurningFist>();
		restored->restoreFromBundle(b);
		checkBits(restored->cooldownValue(), 7.5f,
		          "BurningFist restores ranged_cooldown");
	}
	{
		openLevel();
		const auto fist = spd::makeRef<ExposedSoiledFist>();
		fist->setCooldown(3.25f);
		spd::Bundle b;
		fist->storeInBundle(b);
		const auto restored = spd::makeRef<ExposedSoiledFist>();
		restored->restoreFromBundle(b);
		checkBits(restored->cooldownValue(), 3.25f,
		          "SoiledFist round-trips ranged_cooldown");
	}
	{
		openLevel();
		const auto fist = spd::makeRef<ExposedRottingFist>();
		fist->setCooldown(1.5f);
		spd::Bundle b;
		fist->storeInBundle(b);
		const auto restored = spd::makeRef<ExposedRottingFist>();
		restored->restoreFromBundle(b);
		checkBits(restored->cooldownValue(), 1.5f,
		          "RottingFist round-trips ranged_cooldown");
	}
	{
		openLevel();
		const auto fist = spd::makeRef<ExposedRustedFist>();
		fist->setCooldown(9.0f);
		spd::Bundle b;
		fist->storeInBundle(b);
		const auto restored = spd::makeRef<ExposedRustedFist>();
		restored->restoreFromBundle(b);
		checkBits(restored->cooldownValue(), 9.0f,
		          "RustedFist round-trips ranged_cooldown");
	}
	{
		openLevel();
		const auto fist = spd::makeRef<ExposedBrightFist>();
		fist->setCooldown(2.0f);
		spd::Bundle b;
		fist->storeInBundle(b);
		const auto restored = spd::makeRef<ExposedBrightFist>();
		restored->restoreFromBundle(b);
		checkBits(restored->cooldownValue(), 2.0f,
		          "BrightFist round-trips ranged_cooldown");
	}
	{
		openLevel();
		const auto fist = spd::makeRef<ExposedDarkFist>();
		fist->setCooldown(4.5f);
		spd::Bundle b;
		fist->storeInBundle(b);
		const auto restored = spd::makeRef<ExposedDarkFist>();
		restored->restoreFromBundle(b);
		checkBits(restored->cooldownValue(), 4.5f,
		          "DarkFist round-trips ranged_cooldown");
	}

	// Every JVM binary name is registered, and the abstract base is not.
	{
		resetWorld();
		const char* const names[] = {
			kBurningFistName, kSoiledFistName, kRottingFistName,
			kRustedFistName,  kBrightFistName, kDarkFistName};
		for (const char* name : names) {
			spd::Bundlable* const raw = spd::newInstance(name);
			check(raw != nullptr, "YogFist subclass is registered");
			if (raw == nullptr) continue;
			auto* const mob = static_cast<mobs::Mob*>(raw);
			checkStr(mob->javaClassName(), name,
			         "the registry built the named fist");
			delete raw;
		}
		check(spd::newInstance(
		          "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
		          "YogFist") == nullptr,
		      "the abstract YogFist base is not registered");
	}

	// putBundlable/get round-trip through the registry entry.
	{
		resetWorld();
		spd::Bundlable* const raw = spd::newInstance(kBurningFistName);
		if (raw == nullptr) return;
		auto* const fist = static_cast<mobs::Mob*>(raw);
		fist->maxLvl = 42;
		spd::Bundle parent;
		parent.putBundlable("fist", fist);
		spd::Bundlable* const raw2 = parent.get("fist");
		check(raw2 != nullptr, "the BurningFist registry name resolves");
		if (raw2 == nullptr) return;
		spd::Bundle inner = parent.getBundle("fist");
		raw2->restoreFromBundle(inner);
		checkEq(static_cast<mobs::Mob*>(raw2)->maxLvl, 42,
		        "BurningFist bundle fields round-trip");
		checkEq(static_cast<mobs::Mob*>(raw2)->HT, 300,
		        "BurningFist bundle HT");
		delete raw2;
	}
}

// ---------------------------------------------------------------------------
// Fatal cases (re-exec)
// ---------------------------------------------------------------------------

void caseDoAttackNullEnemy() {
	openLevel();
	const auto fist = spd::makeRef<ExposedRustedFist>();
	fist->doAttack(nullptr);  // the null-enemy guard throws
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"do-attack-null-enemy", caseDoAttackNullEnemy},
};

// -- re-exec plumbing (same shape as tests/mobs/test_elemental.cpp) ----------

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
	return std::string(buf, static_cast<std::size_t>(n));
#endif
}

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

	testBaseDefaults();
	testSubclassIdentity();
	testBaseStats();
	testActCooldownAndBeckon();
	testCanAttack();
	testDoAttack();
	testInvulnerabilityNearYog();
	testLockedFloorCredit();
	testBurningFist();
	testSoiledFist();
	testRottingFist();
	testRustedFist();
	testBrightFist();
	testDarkFist();
	testBundleRoundTrip();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	g_failures += runParent(exe);

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
