// Headless test for items/weapon/curses/*: all ten weapon curses.
//
// WHAT THIS PINS
//   * registration/identity: every curse (and the two concrete nested
//     Bundlables, Explosive$ExplosiveCurseBomb and Wayward$WaywardBuff) is in
//     the class registry, reports its JVM binary name, has curse() == true and
//     a Messages chain rooted at the curse then Weapon$Enchantment;
//   * proc() for all ten, with procChanceMultiplier overridden by a test
//     subclass so the random roll is deterministic:
//       - Annoying beckons the level's mobs;
//       - Dazzling blinds only the chars whose field of view covers the
//         defender;
//       - Displacing teleports the defender and resets HUNTING to WANDERING;
//       - Explosive spends its tracker, keeps it in the bundle, reports the
//         warm/hot description thresholds, explodes at 0 (damaging both chars)
//         and re-arms; a thrown missile copy inherits its parent stack's
//         tracker and resets its own; merge()/clear() are exact;
//       - Friendly charms both sides (object ids crossed) and a charmed
//         attacker deals 0 damage;
//       - Polarized either amplifies or nullifies the damage;
//       - Pressurized erupts a GeyserTrap that floods the defender's cell;
//       - Sacrificial bleeds the attacker;
//       - Wayward applies/detaches WaywardBuff and Weapon.accuracyFactor
//         drops to a fifth while it lasts;
//       - Wondrous leaves the damage alone when it does not proc (the
//         triggered CursedWand effect is unported and refuses loudly).
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_math.h"
#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Annoying.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Dazzling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Displacing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Explosive.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Friendly.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Polarized.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Pressurized.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Sacrificial.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Wayward.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Wondrous.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingKnife.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace levels = spdn::levels;
namespace items = spdn::items;
namespace curses = items::weapon::curses;
namespace melee = items::weapon::melee;
namespace missiles = items::weapon::missiles;
namespace wutils = spd::game::com::watabou::utils;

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

void checkStr(const std::string& got, const char* want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

bool approxEq(float got, float want) {
	const float diff = got - want;
	return (diff < 0 ? -diff : diff) < 1e-6f;
}

// ---------------------------------------------------------------------------
// Names
// ---------------------------------------------------------------------------

const char* const kEnchantmentName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon$Enchantment";

const char* const kAnnoyingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Annoying";
const char* const kDazzlingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Dazzling";
const char* const kDisplacingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Displacing";
const char* const kExplosiveName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Explosive";
const char* const kFriendlyName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Friendly";
const char* const kPolarizedName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Polarized";
const char* const kPressurizedName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Pressurized";
const char* const kSacrificialName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Sacrificial";
const char* const kWaywardName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Wayward";
const char* const kWondrousName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Wondrous";

const char* const kExplosiveBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	"Explosive$ExplosiveCurseBomb";
const char* const kWaywardBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	"Wayward$WaywardBuff";

const char* const kCharmName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kBleedingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";

// ---------------------------------------------------------------------------
// A curse whose proc chance multiplier is fixed, so proc() is deterministic:
// every Java curse computes `baseChance * procChanceMultiplier(attacker)`.
// ---------------------------------------------------------------------------

template <class T>
class ProbedCurse : public T {
public:
	explicit ProbedCurse(float multiplierValue) {
		multiplier = multiplierValue;
	}

	float procChanceMultiplier(actors::Char& attacker) override {
		(void)attacker;
		return multiplier;
	}

	float multiplier = 1.0f;
};

// ---------------------------------------------------------------------------
// Level/world scaffolding (same shape as tests/items/test_bomb.cpp)
// ---------------------------------------------------------------------------

class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.TestWeaponCursesLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<spdn::actors::hero::Hero> oldHero;
	int32_t oldDepth;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level),
	      oldHero(spdn::Dungeon::hero),
	      oldDepth(spdn::Dungeon::depth) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::depth = 1;
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::depth = oldDepth;
	}
};

spd::Ref<TestLevel> installLevel(int w = 7, int h = 7) {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(w, h);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;
	return level;
}

spd::Ref<mobs::Rat> addRat(int pos, int hp = 1000) {
	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = pos;
	rat->HP = hp;
	rat->HT = hp;
	actors::Actor::add(rat);
	return rat;
}

spd::Ref<melee::Dagger> makeWeapon() {
	return spd::makeRef<melee::Dagger>();
}

// ---------------------------------------------------------------------------
// Registration / identity / Messages
// ---------------------------------------------------------------------------

void testRegistrationAndIdentity() {
	const char* const names[] = {
		kAnnoyingName,  kDazzlingName, kDisplacingName, kExplosiveName,
		kFriendlyName,  kPolarizedName, kPressurizedName, kSacrificialName,
		kWaywardName,   kWondrousName,
	};

	for (const char* const name : names) {
		std::unique_ptr<spd::Bundlable> const holder(spd::newInstance(name));
		check(holder != nullptr, "every curse is in the registry");
		if (holder == nullptr) {
			continue;
		}
		checkStr(holder->javaClassName(), name,
		         "the registry entry constructs the same class");

		items::weapon::Weapon::Enchantment& ench =
			static_cast<items::weapon::Weapon::Enchantment&>(*holder);
		check(ench.curse(), "curse() is true");

		const spdn::messages::MessageClass* const chain =
			ench.messageClass();
		check(chain != nullptr &&
		          std::strcmp(chain->name, name) == 0,
		      "the Messages chain starts at the curse");
		check(chain != nullptr && chain->superclass != nullptr &&
		          std::strcmp(chain->superclass->name, kEnchantmentName) == 0,
		      "the Messages chain links onto Weapon$Enchantment");

		const std::string curseName = ench.name().str();
		check(curseName.find(spdn::messages::Messages::NO_TEXT_FOUND) ==
		          std::string::npos,
		      "name() resolves");
		const std::string curseDesc = ench.desc().str();
		check(curseDesc.find(spdn::messages::Messages::NO_TEXT_FOUND) ==
		          std::string::npos,
		      "desc() resolves");
	}

	// The concrete nested Bundlables register too.
	{
		std::unique_ptr<spd::Bundlable> const bomb(
			spd::newInstance(kExplosiveBombName));
		check(bomb != nullptr, "Explosive$ExplosiveCurseBomb is registered");
		if (bomb != nullptr) {
			checkStr(bomb->javaClassName(), kExplosiveBombName,
			         "the bomb entry constructs the bomb");
		}
	}
	{
		std::unique_ptr<spd::Bundlable> const waywardBuff(
			spd::newInstance(kWaywardBuffName));
		check(waywardBuff != nullptr, "Wayward$WaywardBuff is registered");
		if (waywardBuff != nullptr) {
			checkStr(waywardBuff->javaClassName(), kWaywardBuffName,
			         "the buff entry constructs the buff");
		}
	}
}

// ---------------------------------------------------------------------------
// Annoying
// ---------------------------------------------------------------------------

void testAnnoyingProc() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	const spd::Ref<mobs::Rat> attacker = addRat(24);
	const spd::Ref<mobs::Rat> defender = addRat(25);
	const spd::Ref<mobs::Rat> bystander = addRat(26);
	level->mobs.add(bystander);

	const spd::Ref<ProbedCurse<curses::Annoying>> curse =
		spd::makeRef<ProbedCurse<curses::Annoying>>(1000.0f);
	const spd::Ref<melee::Dagger> weapon = makeWeapon();

	checkEq(curse->proc(*weapon, *attacker, *defender, 7), 7,
	        "Annoying returns the damage untouched");
	checkEq(bystander->target, attacker->pos,
	        "Annoying beckons every mob on the level");
}

// ---------------------------------------------------------------------------
// Dazzling
// ---------------------------------------------------------------------------

void testDazzlingProc() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	const spd::Ref<mobs::Rat> attacker = addRat(24);
	const spd::Ref<mobs::Rat> defender = addRat(25);

	// The attacker sees the defender; the defender's fieldOfView stays empty
	// (Java null).
	attacker->fieldOfView.assign(static_cast<size_t>(level->length()),
	                             static_cast<uint8_t>(1));

	const spd::Ref<ProbedCurse<curses::Dazzling>> curse =
		spd::makeRef<ProbedCurse<curses::Dazzling>>(1000.0f);
	const spd::Ref<melee::Dagger> weapon = makeWeapon();

	checkEq(curse->proc(*weapon, *attacker, *defender, 3), 3,
	        "Dazzling returns the damage untouched");
	check(attacker->buff(kBlindnessName) != nullptr,
	      "Dazzling blinds a char whose FOV covers the defender");
	check(defender->buff(kBlindnessName) == nullptr,
	      "Dazzling skips a char with no field of view");
}

// ---------------------------------------------------------------------------
// Displacing
// ---------------------------------------------------------------------------

void testDisplacingProc() {
	WorldScope world;
	installLevel();
	const spd::Ref<mobs::Rat> attacker = addRat(24);
	const spd::Ref<mobs::Rat> defender = addRat(25);
	defender->state = defender->HUNTING;

	const spd::Ref<ProbedCurse<curses::Displacing>> curse =
		spd::makeRef<ProbedCurse<curses::Displacing>>(1000.0f);
	const spd::Ref<melee::Dagger> weapon = makeWeapon();

	const int32_t oldPos = defender->pos;
	checkEq(curse->proc(*weapon, *attacker, *defender, 5), 5,
	        "Displacing returns the damage untouched");
	check(defender->pos != oldPos, "Displacing teleports the defender");
	check(defender->state == defender->WANDERING,
	      "a teleported HUNTING mob resumes WANDERING");
}

// ---------------------------------------------------------------------------
// Explosive
// ---------------------------------------------------------------------------

int durabilityOf(const items::weapon::Weapon::Enchantment& ench) {
	spd::Bundle bundle;
	ench.storeInBundle(bundle);
	return bundle.getInt("durability");
}

void testExplosiveTrackerAndBomb() {
	WorldScope world;
	installLevel();
	const spd::Ref<mobs::Rat> attacker = addRat(24, 1000);
	const spd::Ref<mobs::Rat> defender = addRat(25, 1000);
	const spd::Ref<melee::Dagger> weapon = makeWeapon();

	const spd::Ref<ProbedCurse<curses::Explosive>> curse =
		spd::makeRef<ProbedCurse<curses::Explosive>>(1.0f);

	// One real proc spends 0..10 of the 100-point tracker.
	curse->proc(*weapon, *attacker, *defender, 1);
	const int afterOne = durabilityOf(*curse);
	check(afterOne <= 100 && afterOne >= 90,
	      "Explosive spends at most 10 durability per proc");

	// The bundle is the tracker's public window; desc() reports each
	// threshold band. Java's bands are > 50 (cool), > 10 (warm), else hot,
	// so 50 is the warm band's upper edge.
	{
		spd::Bundle warm;
		warm.putInt("durability", 50);
		curse->restoreFromBundle(warm);
		check(curse->desc().contains("warm"),
		      "desc() reports the warm threshold");
		checkEq(durabilityOf(*curse), 50, "the tracker round-trips");
	}
	{
		spd::Bundle hot;
		hot.putInt("durability", 5);
		curse->restoreFromBundle(hot);
		check(curse->desc().contains("hot"),
		      "desc() reports the hot threshold");
	}

	// merge()/clear(): Java's exact arithmetic.
	{
		spd::Bundle other;
		other.putInt("durability", 30);
		const spd::Ref<curses::Explosive> second =
			spd::makeRef<curses::Explosive>();
		second->restoreFromBundle(other);
		curse->merge(*second);  // 5 - (100 - 30) == -65
		checkEq(durabilityOf(*curse), -65, "merge() subtracts the other's wear");
		curse->clear();
		checkEq(durabilityOf(*curse), 100, "clear() re-arms the tracker");
	}

	// A zero tracker explodes immediately, damaging both chars, then
	// re-arms by +100.
	{
		spd::Bundle primed;
		primed.putInt("durability", 0);
		curse->restoreFromBundle(primed);
		// Java does `durability += 100` after subtracting the wear, so pin
		// the wear to 0 to make the re-armed value exactly 100.
		curse->multiplier = 0.0f;

		const int32_t attackerHp = attacker->HP;
		const int32_t defenderHp = defender->HP;
		curse->proc(*weapon, *attacker, *defender, 1);

		check(attacker->HP < attackerHp,
		      "the Explosive bomb damages the attacker");
		check(defender->HP < defenderHp,
		      "the Explosive bomb catches the defender too");
		checkEq(durabilityOf(*curse), 100,
		        "the tracker re-arms after the explosion");
	}

	// A thrown missile weapon inherits its parent stack's tracker, writes it
	// back, and resets its own copy to 100.
	{
		const spd::Ref<missiles::ThrowingKnife> parent =
			spd::makeRef<missiles::ThrowingKnife>();
		const spd::Ref<ProbedCurse<curses::Explosive>> parentCurse =
			spd::makeRef<ProbedCurse<curses::Explosive>>(0.0f);
		spd::Bundle parentSaved;
		parentSaved.putInt("durability", 42);
		parentCurse->restoreFromBundle(parentSaved);
		parent->enchantment = parentCurse;

		const spd::Ref<missiles::ThrowingKnife> thrown =
			spd::makeRef<missiles::ThrowingKnife>();
		thrown->parent = parent;
		const spd::Ref<ProbedCurse<curses::Explosive>> thrownCurse =
			spd::makeRef<ProbedCurse<curses::Explosive>>(0.0f);
		thrown->enchantment = thrownCurse;

		thrownCurse->proc(*thrown, *attacker, *defender, 1);

		checkEq(durabilityOf(*parentCurse), 42,
		        "the parent stack keeps the inherited tracker");
		checkEq(durabilityOf(*thrownCurse), 100,
		        "the thrown copy resets its own tracker");
	}

	// The bomb class is a ConjuredBomb and its own Java class.
	{
		const spd::Ref<curses::Explosive> ench = spd::makeRef<curses::Explosive>();
		check(ench->isInstanceOf(kExplosiveName),
		      "Explosive isInstanceOf itself");
		check(ench->isInstanceOf(kEnchantmentName),
		      "Explosive isInstanceOf Weapon$Enchantment");
	}
}

// ---------------------------------------------------------------------------
// Friendly
// ---------------------------------------------------------------------------

void testFriendlyProc() {
	WorldScope world;
	installLevel();
	const spd::Ref<mobs::Rat> attacker = addRat(24);
	const spd::Ref<mobs::Rat> defender = addRat(25);

	const spd::Ref<ProbedCurse<curses::Friendly>> curse =
		spd::makeRef<ProbedCurse<curses::Friendly>>(1000.0f);
	const spd::Ref<melee::Dagger> weapon = makeWeapon();

	checkEq(curse->proc(*weapon, *attacker, *defender, 9), 9,
	        "Friendly keeps the damage on the first hit");

	const spd::Ref<buffs::Buff> attackerCharm = attacker->buff(kCharmName);
	const spd::Ref<buffs::Buff> defenderCharm = defender->buff(kCharmName);
	check(attackerCharm != nullptr, "Friendly charms the attacker");
	check(defenderCharm != nullptr, "Friendly charms the defender");
	if (attackerCharm != nullptr) {
		checkEq(attackerCharm->buffObject(), defender->id(),
		        "the attacker's charm points at the defender");
	}
	if (defenderCharm != nullptr) {
		checkEq(defenderCharm->buffObject(), attacker->id(),
		        "the defender's charm points at the attacker");
		const spd::Ref<buffs::Charm> charm =
			std::static_pointer_cast<buffs::Charm>(defenderCharm);
		check(charm->ignoreNextHit,
		      "the defender's charm ignores its next hit");
	}

	// A charmed attacker deals no damage to the object of its charm.
	checkEq(curse->proc(*weapon, *attacker, *defender, 9), 0,
	        "a charmed attacker deals no damage");
}

// ---------------------------------------------------------------------------
// Polarized
// ---------------------------------------------------------------------------

void testPolarizedProc() {
	WorldScope world;
	installLevel();
	const spd::Ref<mobs::Rat> attacker = addRat(24);
	const spd::Ref<mobs::Rat> defender = addRat(25);
	const spd::Ref<melee::Dagger> weapon = makeWeapon();

	const spd::Ref<ProbedCurse<curses::Polarized>> amplify =
		spd::makeRef<ProbedCurse<curses::Polarized>>(1000.0f);
	checkEq(amplify->proc(*weapon, *attacker, *defender, 10), 15,
	        "Polarized amplifies damage by half");

	const spd::Ref<ProbedCurse<curses::Polarized>> nullify =
		spd::makeRef<ProbedCurse<curses::Polarized>>(0.0f);
	checkEq(nullify->proc(*weapon, *attacker, *defender, 10), 0,
	        "Polarized can nullify damage");
}

// ---------------------------------------------------------------------------
// Pressurized
// ---------------------------------------------------------------------------

void testPressurizedProc() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	// Wall in the defender's eight neighbours: the geyser's knock-back has
	// nowhere to go (Ballistica dist 0), so the water flood is the clean
	// observable effect.
	for (const int32_t offset : wutils::PathFinder::NEIGHBOURS8) {
		level->map[static_cast<size_t>(25 + offset)] = levels::Terrain::WALL;
	}
	level->buildFlagMaps();

	// The attacker stands two cells away, outside the geyser's neighbour scan.
	const spd::Ref<mobs::Rat> attacker = addRat(23);
	const spd::Ref<mobs::Rat> defender = addRat(25);
	// Rooted: WandOfBlastWave::throwChar returns before it can move anyone, so
	// the flood is the only observable effect (and the test cannot wander into
	// the knock-back's own branches).
	defender->rooted = true;
	const spd::Ref<melee::Dagger> weapon = makeWeapon();

	const spd::Ref<ProbedCurse<curses::Pressurized>> curse =
		spd::makeRef<ProbedCurse<curses::Pressurized>>(1000.0f);

	checkEq(curse->proc(*weapon, *attacker, *defender, 4), 4,
	        "Pressurized returns the damage untouched");
	checkEq(level->map[25], levels::Terrain::WATER,
	        "Pressurized erupts a geyser that floods the defender's cell");
}

// ---------------------------------------------------------------------------
// Sacrificial
// ---------------------------------------------------------------------------

void testSacrificialProc() {
	WorldScope world;
	installLevel();
	const spd::Ref<mobs::Rat> attacker = addRat(24, 10000);
	const spd::Ref<mobs::Rat> defender = addRat(25);

	const spd::Ref<ProbedCurse<curses::Sacrificial>> curse =
		spd::makeRef<ProbedCurse<curses::Sacrificial>>(1000.0f);
	const spd::Ref<melee::Dagger> weapon = makeWeapon();

	checkEq(curse->proc(*weapon, *attacker, *defender, 2), 2,
	        "Sacrificial returns the damage untouched");
	check(attacker->buff(kBleedingName) != nullptr,
	      "Sacrificial bleeds the attacker");
}

// ---------------------------------------------------------------------------
// Wayward
// ---------------------------------------------------------------------------

void testWaywardProc() {
	WorldScope world;
	installLevel();
	const spd::Ref<mobs::Rat> attacker = addRat(24);
	const spd::Ref<mobs::Rat> defender = addRat(25);

	const spd::Ref<ProbedCurse<curses::Wayward>> curse =
		spd::makeRef<ProbedCurse<curses::Wayward>>(1000.0f);
	const spd::Ref<melee::Dagger> weapon = makeWeapon();

	checkEq(curse->proc(*weapon, *attacker, *defender, 3), 3,
	        "Wayward returns the damage untouched");
	check(attacker->buff(kWaywardBuffName) != nullptr,
	      "Wayward saddles the attacker with WaywardBuff");

	// Weapon.accuracyFactor divides accuracy by 5 while the buff is active
	// and the weapon carries this curse.
	weapon->enchantment = curse;
	check(approxEq(weapon->accuracyFactor(attacker.get(), defender.get()),
	               0.2f),
	      "WaywardBuff cuts accuracy to a fifth");

	curse->proc(*weapon, *attacker, *defender, 3);
	check(attacker->buff(kWaywardBuffName) == nullptr,
	      "the next proc detaches WaywardBuff");
	check(approxEq(weapon->accuracyFactor(attacker.get(), defender.get()),
	               1.0f),
	      "accuracy is restored after the detach");
}

// ---------------------------------------------------------------------------
// Wondrous
// ---------------------------------------------------------------------------

void testWondrousProc() {
	WorldScope world;
	installLevel();
	const spd::Ref<mobs::Rat> attacker = addRat(24);
	const spd::Ref<mobs::Rat> defender = addRat(25);

	// No proc: the triggered CursedWand effect is unported and refuses
	// loudly, so only the no-proc path is asserted here.
	const spd::Ref<ProbedCurse<curses::Wondrous>> curse =
		spd::makeRef<ProbedCurse<curses::Wondrous>>(0.0f);
	const spd::Ref<melee::Dagger> weapon = makeWeapon();

	checkEq(curse->proc(*weapon, *attacker, *defender, 6), 6,
	        "Wondrous leaves the damage alone when it does not proc");
}

// ---------------------------------------------------------------------------
// The Weapon save path: the enchantment round-trips through the registry.
// ---------------------------------------------------------------------------

void testWeaponBundleRoundTrip() {
	WorldScope world;

	const spd::Ref<melee::Dagger> weapon = makeWeapon();
	const spd::Ref<curses::Explosive> ench =
		spd::makeRef<curses::Explosive>();
	spd::Bundle tracker;
	tracker.putInt("durability", 42);
	ench->restoreFromBundle(tracker);
	weapon->enchantment = ench;
	check(weapon->hasCurseEnchant(), "a curse enchantment is a curse");
	check(!weapon->hasGoodEnchant(), "a curse enchantment is not good");

	spd::Bundle saved;
	weapon->storeInBundle(saved);
	check(saved.contains("enchantment"),
	      "the weapon writes its enchantment member");
	checkStr(saved.getBundle("enchantment").getString("__className"),
	         kExplosiveName, "the saved enchantment is Explosive");

	const spd::Ref<melee::Dagger> restored = makeWeapon();
	restored->restoreFromBundle(saved);
	check(restored->enchantment != nullptr,
	      "the enchantment restores through the class registry");
	if (restored->enchantment != nullptr) {
		checkStr(restored->enchantment->javaClassName(), kExplosiveName,
		         "the restored enchantment is the saved class");
		checkEq(durabilityOf(*restored->enchantment), 42,
		        "the Explosive tracker round-trips through the weapon save");
	}
}

}  // namespace

int main() {
	testRegistrationAndIdentity();
	testAnnoyingProc();
	testDazzlingProc();
	testDisplacingProc();
	testExplosiveTrackerAndBomb();
	testFriendlyProc();
	testPolarizedProc();
	testPressurizedProc();
	testSacrificialProc();
	testWaywardProc();
	testWondrousProc();
	testWeaponBundleRoundTrip();

	if (g_failures == 0) {
		std::printf("test_weapon_curses: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_weapon_curses: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
