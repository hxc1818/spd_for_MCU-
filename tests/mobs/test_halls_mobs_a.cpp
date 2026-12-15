// Unit tests for the Halls wave-22B mobs:
//   com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Succubus,
//   ...Scorpio and ...Acidic.
//
// WHAT THIS PINS (SPN v4.0.3: Succubus.java 199 lines, Scorpio.java 117,
// Acidic.java 60)
//  1. Succubus's instance initializer (:55-69): HP/HT 80, defenseSkill 25,
//     EXP 12, maxLvl 25, the SCROLL loot category, lootChance 0.33f,
//     viewDistance = Light.DISTANCE (6), DEMONIC, SuccubusSprite, the Charm
//     immunity (:182-184) and blinkCooldown 0.
//  2. Succubus attackProc's charm proc (:97-105): exactly one Int(3) draw;
//     on 0 the enemy gets a Charm at half DURATION whose object is the
//     succubus id and whose ignoreNextHit is set; on 1/2 nothing is applied.
//  3. Succubus attackProc's barrier/heal bookkeeping (:80-96) when the enemy
//     is already charmed: shield > 0 resets HP to HT and attaches Barrier with
//     the computed shield (both the < 5 and the >= 5 branch); shield <= 0
//     heals HP by 5 + damage and attaches nothing. This branch draws no RNG.
//  4. Succubus getCloser/blink (:110-160): a visible target farther than 2
//     blinks onto it, spends -1/speed() and re-rolls IntRange(4,6); a positive
//     cooldown, an unseen target and rooted all fall through to Mob's step
//     (cooldown decremented); a blink onto an occupied cell lands one cell
//     short; a LARGE succubus in a one-wide corridor finds no candidate and
//     fails with a fresh cooldown and no movement.
//  5. Succubus createLoot (:172-180) never returns ScrollOfIdentify/Upgrade
//     and returns exactly the class the replayed Int draw selected; blink_cd
//     round-trips through the bundle and the registry rebuilds a Succubus.
//  6. Scorpio's initializer (:41-55): HP/HT 110, defenseSkill 24, EXP 14,
//     maxLvl 27, POTION category, lootChance 0.5f, Light.DISTANCE, DEMONIC.
//  7. Scorpio damageRoll is exactly NormalIntRange(30,40), attackSkill 36,
//     drRoll is Char::drRoll then NormalIntRange(0,16).
//  8. Scorpio canAttack (:72-76): false when adjacent, true for a
//     non-adjacent enemy on a clear PROJECTILE line, false when a char blocks.
//  9. Scorpio attackProc's Cripple proc (:78-86): exactly one Int(2) draw and
//     a Cripple at DURATION iff it rolls 0.
// 10. Scorpio getCloser (:88-95): while HUNTING and seeing the enemy it
//     retreats (getFurther), without the enemy seen it does nothing, and in
//     any other state it takes Mob's approach step. aggro (:97-105) only
//     accepts a char inside the field of view (or when the FOV is unusable).
// 11. Scorpio createLoot (:107-115) excludes Healing and Strength and
//     returns the replayed selection; the registry rebuilds a Scorpio.
// 12. Acidic's initializer (:34-41): Scorpio's stats plus AcidicSprite,
//     ACIDIC, PotionOfExperience loot and lootChance 1f (the category slot is
//     cleared, Java has one loot Object).
// 13. Acidic attackProc (:42-46) always applies Ooze at DURATION and then
//     runs Scorpio's Int(2) cripple roll; defenseProc (:48-54) applies Ooze
//     only when adjacent (and resets an existing Ooze), and returns Mob's
//     damage; createLoot is a PotionOfExperience.
// 14. All three dotted names are registered and an Acidic round-trips
//     through a bundle.
//
// NOT EXERCISED: the sprite-only status/emitter branches (the sprite package
// is unported; with the headless null sprite nothing is drawn). A selected
// scroll or potion class that is not ported refuses loudly by design; a fatal-
// path test would need a subprocess, see tests/mobs/test_mob_fatal.cpp.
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
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Acidic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Scorpio.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Succubus.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfExperience.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfFrost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfInvisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLevitation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLiquidFlame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfMindVision.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfParalyticGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfStrength.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfLullaby.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRetribution.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTerror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace items = game::items;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestLevel;

const char* const kSuccubusName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Succubus";
const char* const kScorpioName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Scorpio";
const char* const kAcidicName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Acidic";
const char* const kCharmName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kBarrierName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kCrippleName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kOozeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kPotionOfExperience =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfExperience";
const char* const kPotionOfHealing =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing";
const char* const kPotionOfStrength =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfStrength";
const char* const kScrollOfIdentify =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfIdentify";
const char* const kScrollOfUpgrade =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfUpgrade";

// The item classes whose TUs are in this link. The loot tests below construct
// every scroll and potion probe, which pulls in the hand-ported scroll TUs and
// each hand-ported potion TU, so every class listed
// here has a real factory. findClass() alone is NOT a portedness check: the
// generated registry also lists unported classes, with a stub factory that
// aborts ("... is in the Java save registry but has no C++ port yet").
const char* const kPortedScrolls[] = {
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfLullaby",
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRage",
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRetribution",
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTerror",
};
const char* const kPortedPotions[] = {
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfExperience",
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost",
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHaste",
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing",
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfInvisibility",
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLevitation",
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLiquidFlame",
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfMindVision",
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfParalyticGas",
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfStrength",
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfToxicGas",
};

bool isPorted(const char* javaClassName, const char* const* ported,
              size_t portedCount) {
	if (spd::findClass(javaClassName) == nullptr) return false;
	for (size_t i = 0; i < portedCount; i++) {
		if (std::strcmp(javaClassName, ported[i]) == 0) return true;
	}
	return false;
}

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

// A fully open 9x9 floor installed as Dungeon.level (interior 1..7).
spd::Ref<TestLevel> openLevel() {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

// A Succubus with the LARGE property, so blink's openSpace check is live.
class LargeSuccubus : public mobs::Succubus {
public:
	LargeSuccubus() { properties_.add(actors::Char::Property::LARGE); }
	const char* javaClassName() const override {
		return "com.testmobs.LargeSuccubus";
	}
};

// The first seed in [start, start+512) for which `predicate` is true while it
// runs on a freshly pushed generator. -1 when none.
template <typename F>
int64_t firstSeed(int64_t start, F&& predicate) {
	for (int64_t s = start; s < start + 512; s++) {
		watabou::Random::pushGenerator(s);
		const bool ok = predicate();
		watabou::Random::popGenerator();
		if (ok) return s;
	}
	return -1;
}

// ---------------------------------------------------------------------------
// Succubus
// ---------------------------------------------------------------------------

// 1. Constructor defaults.
void testSuccubusDefaults() {
	resetWorld();
	const auto succubus = spd::makeRef<mobs::Succubus>();

	checkEq(succubus->HP, 80, "Succubus HP");
	checkEq(succubus->HT, 80, "Succubus HT");
	checkEq(succubus->defenseSkill_, 25, "Succubus defenseSkill field");
	checkEq(succubus->EXP, 12, "Succubus EXP");
	checkEq(succubus->maxLvl, 25, "Succubus maxLvl");
	check(succubus->loot == nullptr, "Succubus Class loot slot stays null");
	check(succubus->lootCategory.has_value() &&
	          *succubus->lootCategory ==
	              items::Generator::Category::SCROLL,
	      "Succubus lootCategory is SCROLL");
	checkBits(succubus->lootChance_, bits(0.33f),
	          "Succubus lootChance 0.33f");
	checkEq(succubus->viewDistance, buffs::Light::DISTANCE,
	        "Succubus viewDistance = Light.DISTANCE");
	checkEq(buffs::Light::DISTANCE, 6, "Light.DISTANCE is 6");
	checkEq(succubus->blinkCooldown, 0, "Succubus blinkCooldown starts 0");
	check(succubus->properties().contains(actors::Char::Property::DEMONIC),
	      "Succubus has the DEMONIC property");
	check(!succubus->properties().contains(actors::Char::Property::ACIDIC),
	      "Succubus is not ACIDIC");
	check(succubus->spriteClass != nullptr &&
	          std::strcmp(succubus->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "SuccubusSprite") == 0,
	      "Succubus spriteClass is SuccubusSprite");
	check(succubus->alignment == actors::Char::Alignment::ENEMY,
	      "Succubus alignment ENEMY (Mob's constructor)");
	check(std::strcmp(succubus->javaClassName(), kSuccubusName) == 0,
	      "Succubus javaClassName");

	// Java: { immunities.add( Charm.class ); } (:182-184)
	const auto charm = spd::makeRef<buffs::Charm>();
	check(succubus->isImmune(*charm), "Succubus is immune to Charm");
	const auto plain = spd::makeRef<buffs::Buff>();
	check(!succubus->isImmune(*plain),
	      "the Charm immunity does not cover every buff");
}

// 2. attackProc's charm proc.
void testSuccubusCharmProc() {
	const int64_t zeroSeed =
		firstSeed(0x5cc0a00, [] { return watabou::Random::Int(3) == 0; });
	const int64_t otherSeed =
		firstSeed(0x5cc0a00, [] { return watabou::Random::Int(3) != 0; });
	check(zeroSeed >= 0, "found a seed with Int(3) == 0");
	check(otherSeed >= 0, "found a seed with Int(3) != 0");

	// Int(3) == 0: the enemy is charmed for half the duration.
	if (zeroSeed >= 0) {
		resetWorld();
		openLevel();
		const auto succubus = spd::makeRef<mobs::Succubus>();
		succubus->pos = 40;
		const auto enemy = spd::makeRef<TestEnemy>();

		watabou::Random::pushGenerator(zeroSeed);
		const int32_t got = succubus->attackProc(enemy.get(), 7);
		const int32_t nextGot = watabou::Random::NormalIntRange(0, 1000);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(zeroSeed);
		const int32_t roll = watabou::Random::Int(3);
		const int32_t nextExpected =
			watabou::Random::NormalIntRange(0, 1000);
		watabou::Random::popGenerator();

		checkEq(roll, 0, "the charm seed really rolls 0");
		checkEq(got, 7, "charm proc returns the incoming damage");
		checkEq(nextGot, nextExpected,
		        "charm proc consumes exactly one Int(3) draw");

		const spd::Ref<buffs::Buff> applied = enemy->buff(kCharmName);
		check(applied != nullptr, "Int(3) == 0 applies Charm");
		if (applied != nullptr) {
			const auto charm =
				std::static_pointer_cast<buffs::Charm>(applied);
			checkBits(charm->cooldown(), bits(5.0f),
			          "Charm duration is Charm.DURATION/2");
			checkEq(charm->object, succubus->id(),
			        "Charm.object is the succubus id");
			check(charm->ignoreNextHit,
			      "Charm.ignoreNextHit is set for the same hit");
		}
	}

	// Int(3) != 0: no charm.
	if (otherSeed >= 0) {
		resetWorld();
		openLevel();
		const auto succubus = spd::makeRef<mobs::Succubus>();
		succubus->pos = 40;
		const auto enemy = spd::makeRef<TestEnemy>();
		watabou::Random::pushGenerator(otherSeed);
		const int32_t got = succubus->attackProc(enemy.get(), 7);
		watabou::Random::popGenerator();
		checkEq(got, 7, "non-charm proc returns the incoming damage");
		check(enemy->buff(kCharmName) == nullptr,
		      "Int(3) != 0 applies no Charm");
	}
}

// 3. attackProc's barrier/heal bookkeeping while the enemy is charmed.
void testSuccubusBarrierProc() {
	// shield > 0 and >= 5: full HP, Barrier at 5 + damage.
	{
		resetWorld();
		openLevel();
		const auto succubus = spd::makeRef<mobs::Succubus>();
		succubus->pos = 40;
		const auto enemy = spd::makeRef<TestEnemy>();
		buffs::Buff::affect<buffs::Charm>(enemy, kCharmName);

		const int64_t seed = 0xba771;
		watabou::Random::pushGenerator(seed);
		const int32_t got = succubus->attackProc(enemy.get(), 10);
		const int32_t nextGot = watabou::Random::NormalIntRange(0, 1000);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		const int32_t nextExpected =
			watabou::Random::NormalIntRange(0, 1000);
		watabou::Random::popGenerator();

		checkEq(got, 10, "barrier proc returns the incoming damage");
		checkEq(succubus->HP, 80, "a positive shield leaves HP at HT");
		check(succubus->buff(kBarrierName) != nullptr,
		      "a positive shield attaches Barrier");
		checkEq(succubus->shielding(), 15, "Barrier shield is 5 + damage");
		checkEq(nextGot, nextExpected,
		        "the charmed branch draws no RNG");
	}

	// shield > 0 but < 5: HP was below HT, both are reset.
	{
		resetWorld();
		openLevel();
		const auto succubus = spd::makeRef<mobs::Succubus>();
		succubus->pos = 40;
		succubus->HP = 77;
		succubus->HT = 80;
		const auto enemy = spd::makeRef<TestEnemy>();
		buffs::Buff::affect<buffs::Charm>(enemy, kCharmName);

		succubus->attackProc(enemy.get(), 0);
		checkEq(succubus->HP, 80, "the small shield resets HP to HT");
		checkEq(succubus->shielding(), 2,
		        "the small shield is (HP-HT) + 5 + damage");
	}

	// shield <= 0: heal by 5 + damage, no Barrier.
	{
		resetWorld();
		openLevel();
		const auto succubus = spd::makeRef<mobs::Succubus>();
		succubus->pos = 40;
		succubus->HP = 50;
		succubus->HT = 80;
		const auto enemy = spd::makeRef<TestEnemy>();
		buffs::Buff::affect<buffs::Charm>(enemy, kCharmName);

		succubus->attackProc(enemy.get(), 10);
		checkEq(succubus->HP, 65, "a non-positive shield heals 5 + damage");
		check(succubus->buff(kBarrierName) == nullptr,
		      "a non-positive shield attaches no Barrier");
	}

	// An existing Barrier is reused and its shield replaced.
	{
		resetWorld();
		openLevel();
		const auto succubus = spd::makeRef<mobs::Succubus>();
		succubus->pos = 40;
		succubus->HP = 80;
		succubus->HT = 80;
		const auto enemy = spd::makeRef<TestEnemy>();
		buffs::Buff::affect<buffs::Charm>(enemy, kCharmName);

		const spd::Ref<buffs::Barrier> barrier =
			buffs::Buff::affect<buffs::Barrier>(succubus, kBarrierName);
		barrier->setShield(1);
		succubus->attackProc(enemy.get(), 4);
		check(succubus->buff(kBarrierName).get() == barrier.get(),
		      "affect reuses the existing Barrier");
		checkEq(succubus->shielding(), 9,
		        "setShield raises the old Barrier shield to the new value");
	}
}

// 4. getCloser/blink.
void testSuccubusBlink() {
	// A visible target farther than 2: blink onto it, spend -1/speed().
	{
		resetWorld();
		const auto level = openLevel();
		const auto succubus = spd::makeRef<mobs::Succubus>();
		succubus->pos = 10;  // (1,1)
		succubus->fieldOfView.assign(
			static_cast<size_t>(level->length()), 0);
		succubus->fieldOfView[14] = 1;  // (5,1)
		succubus->blinkCooldown = 0;

		const int64_t seed = 0x5cc0b1;
		watabou::Random::pushGenerator(seed);
		const int32_t expectedCd = watabou::Random::IntRange(4, 6);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		const bool blinked = succubus->getCloser(14);
		watabou::Random::popGenerator();

		check(blinked, "blink returns true for a reachable target");
		checkEq(succubus->pos, 14, "blink moves onto the target cell");
		checkEq(succubus->blinkCooldown, expectedCd,
		        "blink re-rolls IntRange(4,6) on the same seed");
		check(succubus->blinkCooldown >= 4 &&
		          succubus->blinkCooldown <= 6,
		      "blink cooldown is in [4,6]");
		// Actor::spend(-1) moves time_ back by one, so cooldown() is -1
		// (cooldown() is time_ - now_, and now_ is 0 here).
		checkBits(succubus->cooldown(), bits(-1.0f),
		          "a successful blink spends -1/speed()");
	}

	// A positive cooldown falls through: decrement and take Mob's step.
	{
		resetWorld();
		const auto level = openLevel();
		const auto succubus = spd::makeRef<mobs::Succubus>();
		succubus->pos = 10;
		succubus->fieldOfView.assign(
			static_cast<size_t>(level->length()), 0);
		succubus->fieldOfView[14] = 1;
		succubus->blinkCooldown = 3;

		const bool stepped = succubus->getCloser(14);
		check(stepped, "the cooldown path still steps normally");
		checkEq(succubus->blinkCooldown, 2, "the cooldown path decrements");
		check(succubus->pos != 10, "the cooldown path moves");
		check(level->distance(succubus->pos, 14) < 4,
		      "the cooldown path moves toward the target");
	}

	// An unseen target falls through too.
	{
		resetWorld();
		const auto level = openLevel();
		const auto succubus = spd::makeRef<mobs::Succubus>();
		succubus->pos = 10;
		succubus->fieldOfView.assign(
			static_cast<size_t>(level->length()), 0);
		succubus->blinkCooldown = 0;

		(void)succubus->getCloser(14);
		checkEq(succubus->blinkCooldown, -1,
		        "an unseen target decrements the cooldown");
		check(succubus->pos != 10, "an unseen target still takes Mob's step");
	}

	// Rooted: Mob::getCloser refuses to move and the cooldown decrements.
	{
		resetWorld();
		const auto level = openLevel();
		const auto succubus = spd::makeRef<mobs::Succubus>();
		succubus->pos = 10;
		succubus->fieldOfView.assign(
			static_cast<size_t>(level->length()), 0);
		succubus->fieldOfView[14] = 1;
		succubus->blinkCooldown = 0;
		succubus->rooted = true;

		check(!succubus->getCloser(14), "a rooted succubus cannot blink");
		checkEq(succubus->pos, 10, "a rooted succubus does not move");
		checkEq(succubus->blinkCooldown, -1,
		        "a rooted succubus decrements the cooldown");
	}

	// An occupied target cell: blink lands one cell short.
	{
		resetWorld();
		const auto level = openLevel();
		const auto succubus = spd::makeRef<mobs::Succubus>();
		succubus->pos = 10;
		succubus->fieldOfView.assign(
			static_cast<size_t>(level->length()), 0);
		succubus->fieldOfView[14] = 1;
		succubus->blinkCooldown = 0;
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = 14;
		actors::Actor::add(enemy);

		check(succubus->getCloser(14),
		      "blink to an occupied cell still succeeds");
		checkEq(succubus->pos, 13, "blink steps back one from the occupier");
		checkEq(enemy->pos, 14, "the occupying char does not move");
	}

	// The avoid branch picks a random open neighbour.
	{
		resetWorld();
		const auto level = openLevel();
		level->avoid[14] = 1;
		const auto succubus = spd::makeRef<mobs::Succubus>();
		succubus->pos = 10;
		succubus->fieldOfView.assign(
			static_cast<size_t>(level->length()), 0);
		succubus->fieldOfView[14] = 1;
		succubus->blinkCooldown = 0;

		std::vector<int32_t> candidates;
		for (const int32_t n : watabou::PathFinder::NEIGHBOURS8) {
			const int32_t cell = 14 + n;
			if (level->passable[static_cast<size_t>(cell)] &&
			    actors::Actor::findChar(cell) == nullptr) {
				candidates.push_back(cell);
			}
		}
		// The 9x9 border is not passable, so only the five interior
		// neighbours of (5,1) are candidates.
		checkEq(static_cast<long long>(candidates.size()), 5,
		        "the open map's border leaves five blink candidates");

		const int64_t seed = 0x5cc0a2;
		watabou::Random::pushGenerator(seed);
		const int32_t index =
			watabou::Random::Int(static_cast<int32_t>(candidates.size()));
		const int32_t expectedCd = watabou::Random::IntRange(4, 6);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		const bool blinked = succubus->getCloser(14);
		watabou::Random::popGenerator();

		check(blinked, "the avoid branch still blinks");
		checkEq(succubus->pos, candidates[static_cast<size_t>(index)],
		        "the avoid branch lands on Random.element(candidates)");
		checkEq(succubus->blinkCooldown, expectedCd,
		        "the avoid branch re-rolls the cooldown afterwards");
	}

	// LARGE in a one-wide corridor: no open-space candidate, blink fails.
	{
		resetWorld();
		const auto level = spd::makeRef<TestLevel>();
		testmobs::makeOpen(*level, 9, 9);
		for (int y = 0; y < 9; y++) {
			if (y == 4) continue;
			for (int x = 0; x < 9; x++) {
				level->map[static_cast<size_t>(x + y * 9)] =
					game::levels::Terrain::WALL;
			}
		}
		level->buildFlagMaps();
		game::Dungeon::level = level;

		const auto succubus = spd::makeRef<LargeSuccubus>();
		succubus->pos = 37;  // (1,4)
		succubus->fieldOfView.assign(
			static_cast<size_t>(level->length()), 0);
		succubus->fieldOfView[41] = 1;  // (5,4)
		succubus->blinkCooldown = 0;

		const int64_t seed = 0x5cc0a3;
		watabou::Random::pushGenerator(seed);
		const int32_t expectedCd = watabou::Random::IntRange(4, 6);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		const bool blinked = succubus->getCloser(41);
		watabou::Random::popGenerator();

		check(!blinked, "a LARGE succubus cannot blink in a corridor");
		checkEq(succubus->pos, 37, "a failed blink does not move");
		checkEq(succubus->blinkCooldown, expectedCd,
		        "a failed blink re-rolls the cooldown");
	}
}

// 5. createLoot and the bundle.
void testSuccubusLootAndBundle() {
	// Force every scroll TU into this link: createLoot resolves scroll
	// classes through the registry by name.
	resetWorld();
	const auto lullabyProbe = spd::makeRef<items::scrolls::ScrollOfLullaby>();
	const auto rageProbe = spd::makeRef<items::scrolls::ScrollOfRage>();
	const auto retributionProbe =
		spd::makeRef<items::scrolls::ScrollOfRetribution>();
	const auto terrorProbe = spd::makeRef<items::scrolls::ScrollOfTerror>();
	(void)lullabyProbe;
	(void)rageProbe;
	(void)retributionProbe;
	(void)terrorProbe;

	const auto succubus = spd::makeRef<mobs::Succubus>();
	const std::vector<const char*>& classes =
		items::Generator::info(items::Generator::Category::SCROLL).classes;

	int64_t seed = -1;
	const char* expected = nullptr;
	for (int64_t s = 0x5c401; s < 0x5c401 + 512; s++) {
		watabou::Random::pushGenerator(s);
		const char* pick = nullptr;
		do {
			pick = *watabou::Random::element(classes);
		} while (std::strcmp(pick, kScrollOfIdentify) == 0 ||
		         std::strcmp(pick, kScrollOfUpgrade) == 0);
		watabou::Random::popGenerator();
		if (isPorted(pick, kPortedScrolls,
		             sizeof(kPortedScrolls) / sizeof(kPortedScrolls[0]))) {
			seed = s;
			expected = pick;
			break;
		}
	}
	check(seed >= 0, "found a seed selecting a ported scroll");
	if (seed >= 0) {
		watabou::Random::pushGenerator(seed);
		const spd::Ref<items::Item> item = succubus->createLoot();
		watabou::Random::popGenerator();
		check(item != nullptr, "Succubus::createLoot returns an item");
		if (item != nullptr) {
			check(std::strcmp(item->javaClassName(), expected) == 0,
			      "createLoot returns the replayed scroll selection");
			check(std::strcmp(item->javaClassName(), kScrollOfIdentify) !=
			          0 &&
			          std::strcmp(item->javaClassName(),
			                      kScrollOfUpgrade) != 0,
			      "createLoot never returns Identify/Upgrade");
		}
	}

	// blink_cd round-trips.
	const auto saved = spd::makeRef<mobs::Succubus>();
	saved->blinkCooldown = 5;
	spd::Bundle bundle;
	saved->storeInBundle(bundle);
	check(bundle.contains("blink_cd"), "Succubus writes blink_cd");
	checkEq(bundle.getInt("blink_cd"), 5, "blink_cd stores the int");
	const auto restored = spd::makeRef<mobs::Succubus>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->blinkCooldown, 5, "blink_cd round-trips");

	// The registry rebuilds it.
	const std::unique_ptr<spd::Bundlable> raw(
		spd::newInstance(kSuccubusName));
	check(raw != nullptr, "Succubus is registered");
	if (raw != nullptr) {
		check(std::strcmp(raw->javaClassName(), kSuccubusName) == 0,
		      "registry built the Succubus");
		checkEq(static_cast<mobs::Succubus*>(raw.get())->HT, 80,
		        "newInstance Succubus HT");
	}
}

// ---------------------------------------------------------------------------
// Scorpio
// ---------------------------------------------------------------------------

// 6. Constructor defaults.
void testScorpioDefaults() {
	resetWorld();
	const auto scorpio = spd::makeRef<mobs::Scorpio>();

	checkEq(scorpio->HP, 110, "Scorpio HP");
	checkEq(scorpio->HT, 110, "Scorpio HT");
	checkEq(scorpio->defenseSkill_, 24, "Scorpio defenseSkill field");
	checkEq(scorpio->EXP, 14, "Scorpio EXP");
	checkEq(scorpio->maxLvl, 27, "Scorpio maxLvl");
	check(scorpio->loot == nullptr, "Scorpio Class loot slot stays null");
	check(scorpio->lootCategory.has_value() &&
	          *scorpio->lootCategory ==
	              items::Generator::Category::POTION,
	      "Scorpio lootCategory is POTION");
	checkBits(scorpio->lootChance_, bits(0.5f),
	          "Scorpio lootChance 0.5f");
	checkEq(scorpio->viewDistance, buffs::Light::DISTANCE,
	        "Scorpio viewDistance = Light.DISTANCE");
	check(scorpio->properties().contains(actors::Char::Property::DEMONIC),
	      "Scorpio has the DEMONIC property");
	check(scorpio->spriteClass != nullptr &&
	          std::strcmp(scorpio->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "ScorpioSprite") == 0,
	      "Scorpio spriteClass is ScorpioSprite");
	check(scorpio->alignment == actors::Char::Alignment::ENEMY,
	      "Scorpio alignment ENEMY (Mob's constructor)");
	check(std::strcmp(scorpio->javaClassName(), kScorpioName) == 0,
	      "Scorpio javaClassName");
}

// 7. damageRoll / attackSkill / drRoll.
void testScorpioCombatNumbers() {
	resetWorld();
	const auto scorpio = spd::makeRef<mobs::Scorpio>();
	const int64_t seed = 0x5c0b9;
	constexpr int kDraws = 200;

	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) first.push_back(scorpio->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(30, 40));
	}
	watabou::Random::popGenerator();

	bool inRange = true;
	for (const int32_t v : first) inRange = inRange && v >= 30 && v <= 40;
	check(inRange, "Scorpio damageRoll in [30,40] over 200 draws");
	check(first == expected,
	      "Scorpio damageRoll is exactly NormalIntRange(30,40)");

	checkEq(scorpio->attackSkill(nullptr), 36, "Scorpio attackSkill = 36");

	watabou::Random::pushGenerator(seed);
	const int32_t base = scorpio->Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 16);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = scorpio->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	checkEq(got, base + extra,
	        "Scorpio drRoll = Char::drRoll then NormalIntRange(0,16)");
	checkEq(nextGot, nextExpected,
	        "Scorpio drRoll consumes exactly those two draws");
}

// 8. canAttack.
void testScorpioCanAttack() {
	resetWorld();
	openLevel();

	const auto scorpio = spd::makeRef<mobs::Scorpio>();
	// Interior cells: the 9x9 level's outer ring is outside Level::insideMap,
	// so a Ballistica starting there has an empty path and collides with its
	// source. Cell 10 is (1,1) on a 9-wide map.
	scorpio->pos = 10;  // (1,1)

	const auto adjacent = spd::makeRef<TestEnemy>();
	adjacent->pos = 11;  // (2,1): adjacent
	check(!scorpio->canAttack(adjacent.get()),
	      "an adjacent enemy is not attackable (Scorpio keeps distance)");

	const auto farEnemy = spd::makeRef<TestEnemy>();
	farEnemy->pos = 14;  // (5,1), clear line
	actors::Actor::add(farEnemy);
	check(scorpio->canAttack(farEnemy.get()),
	      "a non-adjacent enemy on a clear PROJECTILE line is attackable");

	const auto blocker = spd::makeRef<TestEnemy>();
	blocker->pos = 12;  // (3,1), between
	actors::Actor::add(blocker);
	check(!scorpio->canAttack(farEnemy.get()),
	      "a char between blocks the projectile, so canAttack is false");
}

// 9. attackProc's Cripple proc.
void testScorpioCrippleProc() {
	const int64_t zeroSeed =
		firstSeed(0x5c0b0, [] { return watabou::Random::Int(2) == 0; });
	const int64_t otherSeed =
		firstSeed(0x5c0b0, [] { return watabou::Random::Int(2) != 0; });
	check(zeroSeed >= 0, "found a seed with Int(2) == 0");
	check(otherSeed >= 0, "found a seed with Int(2) != 0");

	if (zeroSeed >= 0) {
		resetWorld();
		const auto scorpio = spd::makeRef<mobs::Scorpio>();
		const auto enemy = spd::makeRef<TestEnemy>();

		watabou::Random::pushGenerator(zeroSeed);
		const int32_t got = scorpio->attackProc(enemy.get(), 5);
		const int32_t nextGot = watabou::Random::NormalIntRange(0, 1000);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(zeroSeed);
		const int32_t roll = watabou::Random::Int(2);
		const int32_t nextExpected =
			watabou::Random::NormalIntRange(0, 1000);
		watabou::Random::popGenerator();

		checkEq(roll, 0, "the cripple seed really rolls 0");
		checkEq(got, 5, "cripple proc returns the incoming damage");
		checkEq(nextGot, nextExpected,
		        "cripple proc consumes exactly one Int(2) draw");
		const spd::Ref<buffs::Buff> applied = enemy->buff(kCrippleName);
		check(applied != nullptr, "Int(2) == 0 applies Cripple");
		if (applied != nullptr) {
			checkBits(applied->cooldown(), bits(buffs::Cripple::DURATION),
			          "Cripple is prolonged by Cripple.DURATION");
		}
	}

	if (otherSeed >= 0) {
		resetWorld();
		const auto scorpio = spd::makeRef<mobs::Scorpio>();
		const auto enemy = spd::makeRef<TestEnemy>();
		watabou::Random::pushGenerator(otherSeed);
		scorpio->attackProc(enemy.get(), 5);
		watabou::Random::popGenerator();
		check(enemy->buff(kCrippleName) == nullptr,
		      "Int(2) != 0 applies no Cripple");
	}
}

// 10. getCloser's retreat and aggro's FOV gate.
void testScorpioRetreatAndAggro() {
	// HUNTING + enemySeen: retreat instead of approach.
	{
		resetWorld();
		const auto level = openLevel();
		const auto scorpio = spd::makeRef<mobs::Scorpio>();
		scorpio->pos = 40;  // (4,4)
		scorpio->fieldOfView.assign(
			static_cast<size_t>(level->length()), 1);
		scorpio->state = scorpio->HUNTING;
		scorpio->enemySeen = true;

		const int before = level->distance(scorpio->pos, 43);
		const bool moved = scorpio->getCloser(43);
		check(moved, "a hunting Scorpio that sees its enemy moves");
		check(scorpio->pos != 40, "it does not stay put");
		check(level->distance(scorpio->pos, 43) >= before,
		      "it retreats from the enemy");
	}

	// HUNTING but not seen: no move.
	{
		resetWorld();
		const auto level = openLevel();
		const auto scorpio = spd::makeRef<mobs::Scorpio>();
		scorpio->pos = 40;
		scorpio->fieldOfView.assign(
			static_cast<size_t>(level->length()), 1);
		scorpio->state = scorpio->HUNTING;
		scorpio->enemySeen = false;

		check(!scorpio->getCloser(43),
		      "an unseen enemy makes getCloser return false");
		checkEq(scorpio->pos, 40, "an unseen enemy causes no retreat");
	}

	// Any other state: Mob's approach step.
	{
		resetWorld();
		const auto level = openLevel();
		const auto scorpio = spd::makeRef<mobs::Scorpio>();
		scorpio->pos = 40;
		scorpio->fieldOfView.assign(
			static_cast<size_t>(level->length()), 1);
		scorpio->state = scorpio->WANDERING;

		const int before = level->distance(scorpio->pos, 43);
		check(scorpio->getCloser(43),
		      "a wandering Scorpio takes Mob's step");
		check(level->distance(scorpio->pos, 43) < before,
		      "the wandering step approaches");
	}

	// aggro only accepts a char it can see; a missing FOV skips the check.
	{
		resetWorld();
		const auto level = openLevel();
		const auto scorpio = spd::makeRef<mobs::Scorpio>();
		const auto ch = spd::makeRef<TestEnemy>();
		ch->pos = 40;

		scorpio->fieldOfView.assign(
			static_cast<size_t>(level->length()), 0);
		scorpio->aggro(ch.get());
		check(scorpio->enemy == nullptr,
		      "outside the FOV aggro is ignored");

		scorpio->fieldOfView[40] = 1;
		scorpio->aggro(ch.get());
		check(scorpio->enemy == ch.get(),
		      "inside the FOV aggro is accepted");
		check(scorpio->state == scorpio->HUNTING, "aggro enters HUNTING");

		scorpio->clearEnemy();
		check(scorpio->state == scorpio->WANDERING,
		      "clearEnemy leaves HUNTING for WANDERING");

		// A stale/absent FOV array skips the check (Java's length test).
		scorpio->fieldOfView.assign(3, 0);
		scorpio->aggro(ch.get());
		check(scorpio->enemy == ch.get(),
		      "a wrong-size FOV skips the visibility check");

		scorpio->fieldOfView.clear();
		scorpio->aggro(ch.get());
		check(scorpio->enemy == ch.get(),
		      "a null FOV skips the visibility check");

		scorpio->aggro(nullptr);
		check(scorpio->enemy == nullptr,
		      "aggro(null) is Mob's null assignment");
	}
}

// 11. createLoot and the registry.
void testScorpioLootAndRegistry() {
	resetWorld();
	// Force every potion TU into this link: createLoot resolves potion
	// classes through the registry by name.
	const auto experienceProbe =
		spd::makeRef<items::potions::PotionOfExperience>();
	const auto frostProbe = spd::makeRef<items::potions::PotionOfFrost>();
	const auto hasteProbe = spd::makeRef<items::potions::PotionOfHaste>();
	const auto healingProbe = spd::makeRef<items::potions::PotionOfHealing>();
	const auto invisibilityProbe =
		spd::makeRef<items::potions::PotionOfInvisibility>();
	const auto levitationProbe =
		spd::makeRef<items::potions::PotionOfLevitation>();
	const auto liquidFlameProbe =
		spd::makeRef<items::potions::PotionOfLiquidFlame>();
	const auto mindVisionProbe =
		spd::makeRef<items::potions::PotionOfMindVision>();
	const auto paralyticGasProbe =
		spd::makeRef<items::potions::PotionOfParalyticGas>();
	const auto strengthProbe = spd::makeRef<items::potions::PotionOfStrength>();
	const auto toxicGasProbe = spd::makeRef<items::potions::PotionOfToxicGas>();
	(void)experienceProbe;
	(void)frostProbe;
	(void)hasteProbe;
	(void)healingProbe;
	(void)invisibilityProbe;
	(void)levitationProbe;
	(void)liquidFlameProbe;
	(void)mindVisionProbe;
	(void)paralyticGasProbe;
	(void)strengthProbe;
	(void)toxicGasProbe;

	const auto scorpio = spd::makeRef<mobs::Scorpio>();
	const std::vector<const char*>& classes =
		items::Generator::info(items::Generator::Category::POTION).classes;

	int64_t seed = -1;
	const char* expected = nullptr;
	for (int64_t s = 0x5c0b1; s < 0x5c0b1 + 512; s++) {
		watabou::Random::pushGenerator(s);
		const char* pick = nullptr;
		do {
			pick = *watabou::Random::element(classes);
		} while (std::strcmp(pick, kPotionOfHealing) == 0 ||
		         std::strcmp(pick, kPotionOfStrength) == 0);
		watabou::Random::popGenerator();
		if (isPorted(pick, kPortedPotions,
		             sizeof(kPortedPotions) / sizeof(kPortedPotions[0]))) {
			seed = s;
			expected = pick;
			break;
		}
	}
	check(seed >= 0, "found a seed selecting a ported potion");
	if (seed >= 0) {
		watabou::Random::pushGenerator(seed);
		const spd::Ref<items::Item> item = scorpio->createLoot();
		watabou::Random::popGenerator();
		check(item != nullptr, "Scorpio::createLoot returns an item");
		if (item != nullptr) {
			check(std::strcmp(item->javaClassName(), expected) == 0,
			      "createLoot returns the replayed potion selection");
			check(std::strcmp(item->javaClassName(), kPotionOfHealing) !=
			          0 &&
			          std::strcmp(item->javaClassName(),
			                      kPotionOfStrength) != 0,
			      "createLoot never returns Healing/Strength");
		}
	}

	const std::unique_ptr<spd::Bundlable> raw(
		spd::newInstance(kScorpioName));
	check(raw != nullptr, "Scorpio is registered");
	if (raw != nullptr) {
		check(std::strcmp(raw->javaClassName(), kScorpioName) == 0,
		      "registry built the Scorpio");
		checkEq(static_cast<mobs::Scorpio*>(raw.get())->HT, 110,
		        "newInstance Scorpio HT");
	}

	// Scorpio adds no save fields of its own, but Mob's bundle round-trips
	// through its registered class.
	scorpio->maxLvl = 42;
	spd::Bundle parent;
	parent.putBundlable("mob", scorpio.get());
	const std::unique_ptr<spd::Bundlable> raw2(parent.get("mob"));
	check(raw2 != nullptr, "Scorpio registry name resolves in a bundle");
	if (raw2 != nullptr) {
		spd::Bundle inner = parent.getBundle("mob");
		raw2->restoreFromBundle(inner);
		const auto* const restored =
			static_cast<mobs::Scorpio*>(static_cast<mobs::Mob*>(raw2.get()));
		checkEq(restored->maxLvl, 42, "Scorpio bundle maxLvl round-trips");
		checkEq(restored->HT, 110, "restored Scorpio HT");
	}
}

// ---------------------------------------------------------------------------
// Acidic
// ---------------------------------------------------------------------------

// 12. Constructor defaults.
void testAcidicDefaults() {
	resetWorld();
	const auto acidic = spd::makeRef<mobs::Acidic>();

	checkEq(acidic->HP, 110, "Acidic HP inherited from Scorpio");
	checkEq(acidic->HT, 110, "Acidic HT inherited from Scorpio");
	checkEq(acidic->defenseSkill_, 24, "Acidic defenseSkill inherited");
	checkEq(acidic->EXP, 14, "Acidic EXP inherited");
	checkEq(acidic->maxLvl, 27, "Acidic maxLvl inherited");
	checkEq(acidic->viewDistance, buffs::Light::DISTANCE,
	        "Acidic viewDistance inherited");
	check(acidic->loot != nullptr &&
	          std::strcmp(acidic->loot, kPotionOfExperience) == 0,
	      "Acidic loot is PotionOfExperience");
	check(!acidic->lootCategory.has_value(),
	      "Acidic clears Scorpio's POTION category slot");
	checkBits(acidic->lootChance_, bits(1.0f), "Acidic lootChance 1f");
	check(acidic->properties().contains(actors::Char::Property::ACIDIC),
	      "Acidic has the ACIDIC property");
	check(acidic->properties().contains(actors::Char::Property::DEMONIC),
	      "Acidic keeps Scorpio's DEMONIC property");
	check(acidic->spriteClass != nullptr &&
	          std::strcmp(acidic->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "AcidicSprite") == 0,
	      "Acidic spriteClass is AcidicSprite");
	check(std::strcmp(acidic->javaClassName(), kAcidicName) == 0,
	      "Acidic javaClassName");
}

// 13. attackProc / defenseProc / createLoot.
void testAcidicProcs() {
	// attackProc: Ooze always, then Scorpio's Int(2) cripple roll.
	{
		resetWorld();
		const auto acidic = spd::makeRef<mobs::Acidic>();
		const auto enemy = spd::makeRef<TestEnemy>();

		const int64_t seed = 0xac1d1c;
		watabou::Random::pushGenerator(seed);
		const int32_t roll = watabou::Random::Int(2);
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(seed);
		const int32_t got = acidic->attackProc(enemy.get(), 5);
		watabou::Random::popGenerator();

		checkEq(got, 5, "Acidic attackProc returns the incoming damage");
		const spd::Ref<buffs::Buff> ooze = enemy->buff(kOozeName);
		check(ooze != nullptr, "Acidic attackProc applies Ooze");
		if (ooze != nullptr) {
			// iconFadePercent = (DURATION - left)/DURATION is exactly 0 iff
			// left == DURATION (Ooze keeps its time in `left`, not cooldown).
			checkBits(ooze->iconFadePercent(), bits(0.0f),
			          "the Ooze is set to Ooze.DURATION");
		}
		check((enemy->buff(kCrippleName) != nullptr) == (roll == 0),
		      "Acidic still runs Scorpio's Int(2) cripple roll");
	}

	// defenseProc: adjacent attacker gets Ooze (reset, not extended).
	{
		resetWorld();
		openLevel();
		const auto acidic = spd::makeRef<mobs::Acidic>();
		acidic->pos = 40;
		acidic->state = acidic->HUNTING;
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = 41;

		const spd::Ref<buffs::Ooze> existing =
			buffs::Buff::affect<buffs::Ooze>(enemy, kOozeName);
		existing->set(3.0f);

		const int32_t got = acidic->defenseProc(enemy.get(), 3);
		checkEq(got, 3, "Acidic defenseProc returns Mob's damage");
		const spd::Ref<buffs::Buff> applied = enemy->buff(kOozeName);
		check(applied.get() == existing.get(),
		      "defenseProc reuses the attached Ooze");
		checkBits(applied->iconFadePercent(), bits(0.0f),
		          "defenseProc resets Ooze to DURATION");
	}

	// defenseProc: a non-adjacent attacker gets nothing.
	{
		resetWorld();
		openLevel();
		const auto acidic = spd::makeRef<mobs::Acidic>();
		acidic->pos = 40;
		acidic->state = acidic->HUNTING;
		const auto enemy = spd::makeRef<TestEnemy>();
		enemy->pos = 45;

		acidic->defenseProc(enemy.get(), 3);
		check(enemy->buff(kOozeName) == nullptr,
		      "a non-adjacent attacker is not oozed");
	}

	// createLoot is always a PotionOfExperience.
	{
		const auto acidic = spd::makeRef<mobs::Acidic>();
		const spd::Ref<items::Item> item = acidic->createLoot();
		check(item != nullptr, "Acidic::createLoot returns an item");
		if (item != nullptr) {
			check(std::strcmp(item->javaClassName(),
			                  kPotionOfExperience) == 0,
			      "Acidic::createLoot is a PotionOfExperience");
		}
	}
}

// 14. Registry round-trip.
void testAcidicRegistry() {
	resetWorld();
	const auto probe = spd::makeRef<mobs::Acidic>();
	(void)probe;

	const std::unique_ptr<spd::Bundlable> raw(spd::newInstance(kAcidicName));
	check(raw != nullptr, "Acidic is registered");
	if (raw == nullptr) return;

	auto* const acidic = static_cast<mobs::Acidic*>(
		static_cast<mobs::Mob*>(raw.get()));
	check(std::strcmp(acidic->javaClassName(), kAcidicName) == 0,
	      "registry built the Acidic");
	checkEq(acidic->HP, 110, "registry Acidic HP");
	checkBits(acidic->lootChance_, bits(1.0f), "registry Acidic lootChance");
	check(acidic->properties().contains(actors::Char::Property::ACIDIC),
	      "registry Acidic keeps ACIDIC");
	acidic->maxLvl = 42;

	spd::Bundle parent;
	parent.putBundlable("mob", acidic);
	const std::unique_ptr<spd::Bundlable> raw2(parent.get("mob"));
	check(raw2 != nullptr, "Acidic registry name resolves in a bundle");
	if (raw2 == nullptr) return;
	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	const auto* const restored =
		static_cast<mobs::Acidic*>(static_cast<mobs::Mob*>(raw2.get()));
	checkEq(restored->maxLvl, 42, "Acidic bundle maxLvl round-trips");
	checkEq(restored->HT, 110, "restored Acidic HT");
	checkBits(restored->lootChance_, bits(1.0f),
	          "restored Acidic lootChance");
}

}  // namespace

int main() {
	testSuccubusDefaults();
	testSuccubusCharmProc();
	testSuccubusBarrierProc();
	testSuccubusBlink();
	testSuccubusLootAndBundle();

	testScorpioDefaults();
	testScorpioCombatNumbers();
	testScorpioCanAttack();
	testScorpioCrippleProc();
	testScorpioRetreatAndAggro();
	testScorpioLootAndRegistry();

	testAcidicDefaults();
	testAcidicProcs();
	testAcidicRegistry();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
