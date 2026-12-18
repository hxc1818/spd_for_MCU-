// Behaviour + registry tests for the Wave 28B weapon enchantments batch A:
// Blazing, Chilling, Elastic, Eldritch, Grim, Lucky, Projecting, Shocking,
// Vampiric, Venomous and Vorpal (items/weapon/enchantments/).
//
// WHAT THIS PINS:
//   1. Identity: every concrete enchantment and every concrete nested buff
//      (Grim$GrimTracker, Lucky$LuckProc, Vorpal$VorpalTracker) answers with its
//      JVM binary name, chains isInstanceOf to Weapon$Enchantment/Buff, and is
//      resolvable through the class registry (the generated table is
//      regenerated at integration, so the hand SPD_REGISTER_CLASS entries win
//      there exactly like the other ported classes).
//   2. The shared proc-chance helper: no multiplier source is attached, so it
//      is exactly 1f.
//   3. proc() for all 11: the effects they apply (Burning, Chill, knockback,
//      Terror/Vertigo, GrimTracker, LuckProc, reach predicate, lightning
//      chain, heal, Poison, VorpalTracker) and their damage return value.
//   4. Save round-trips for the enchantments and their nested buffs.
//
// DETERMINISTIC PROCS: every proc starts with a Random.Float() draw, so the
// test searches a seed whose first draw falls on the wanted side of the
// chance, then re-seeds before calling proc -- the same generator state, so
// the proc takes the same branch.
//
// NOT TESTED HERE (the consuming code is a loud stub outside this batch):
//   * Char.damage()'s Grim/Vorpal tracker consumption and Mob.die()'s LuckProc
//     loot roll live in Char.cpp/Mob.cpp and still refuse by class name;
//   * Weapon::reachFactor()'s Projecting bonus is pinned in testProjecting()
//     now that Enchantment::genericProcChanceMultiplier is ported;
//   * RingOfWealth's loot tables (Lucky::genLoot refuses by design).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vertigo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blazing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Chilling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Elastic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Eldritch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Grim.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Lucky.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Projecting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Shocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vampiric.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Venomous.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vorpal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingKnife.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace items = spdn::items;
namespace weapon = items::weapon;
namespace enchantments = weapon::enchantments;
namespace melee = weapon::melee;
namespace missiles = weapon::missiles;
namespace levels = spdn::levels;
namespace utils = spd::game::com::watabou::utils;

const char* const kEnchantmentBase =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon$"
	"Enchantment";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kChill =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kGrim =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Grim";
const char* const kGrimTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Grim$"
	"GrimTracker";
const char* const kLucky =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Lucky";
const char* const kLuckProc =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Lucky$"
	"LuckProc";
const char* const kProjecting =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Projecting";
const char* const kVorpal =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Vorpal";
const char* const kVorpalTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Vorpal$"
	"VorpalTracker";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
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

void checkInt(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got > want ? got - want : want - got;
	if (diff > 1e-3f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Fixtures.
// ---------------------------------------------------------------------------

class EnchTestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.encha.EnchTestLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int i = 0; i < w * h; i++) {
			map[static_cast<size_t>(i)] = levels::Terrain::EMPTY;
		}
		buildFlagMaps();
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

class EnchTestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.encha.EnchTestChar";
	}
	bool act() override { return false; }

	int32_t attackSkill(Char* target) override {
		(void)target;
		return 10;
	}
	int32_t defenseSkill(Char* enemy) override {
		(void)enemy;
		return 0;
	}
	int32_t damageRoll() override { return 5; }
	int32_t drRoll() override { return 0; }
};

// A named buff, optionally declaring immunities, so a test can give a char a
// Java-class immunity without the (possibly unported) class existing.
class EnchTestBuff : public buffs::Buff {
public:
	explicit EnchTestBuff(const char* n) : name(n) {}

	const char* name;
	const char* javaClassName() const override { return name; }
	bool isInstanceOf(const char* n) const override {
		return std::strcmp(n, name) == 0 || Buff::isInstanceOf(n);
	}
	void addImmunity(const char* c) { immunities_.add(spd::String(c)); }
};

// ---------------------------------------------------------------------------
// World setup.
// ---------------------------------------------------------------------------

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::depth = 1;
	spdn::Dungeon::branch = 0;
	utils::Random::resetGenerators();
}

spd::Ref<EnchTestLevel> openLevel(int w, int h) {
	resetWorld();
	const spd::Ref<EnchTestLevel> level = spd::makeRef<EnchTestLevel>();
	level->open(w, h);
	spdn::Dungeon::level = level;
	return level;
}

void seedRandom(int64_t seed) {
	utils::Random::resetGenerators();
	utils::Random::pushGenerator(seed);
}

// Finds a seed whose FIRST Random.Float() draw is on the wanted side of
// `chance`. Re-seed with the returned value right before calling proc.
//
// The success search uses half the chance and the failure search twice the
// chance: the test recomputes the chance expression while the port computes it
// from the same Java literals, and the slack keeps the branch pinned even if
// the two float values differ in the last bit.
int64_t seedWhere(float chance, bool below) {
	const float threshold = below ? chance * 0.5f : chance * 2.0f;
	for (int64_t seed = 1; seed <= 5000; ++seed) {
		seedRandom(seed);
		const bool isBelow = utils::Random::Float() < threshold;
		if (isBelow == below) {
			return seed;
		}
	}
	return -1;
}

// Places `ch` on the level and in the scheduler (Actor.findChar needs both).
void place(const spd::Ref<EnchTestChar>& ch, int pos) {
	ch->pos = pos;
	actors::Actor::add(ch);
}

spd::Ref<weapon::Weapon> meleeWeapon(int level) {
	const spd::Ref<melee::WornShortsword> w =
		spd::makeRef<melee::WornShortsword>();
	if (level != 0) {
		w->level(level);
	}
	return w;
}

// ---------------------------------------------------------------------------
// Identity + registry.
// ---------------------------------------------------------------------------

template <class T>
void checkEnchantIdentity(const char* name) {
	const spd::Ref<T> e = spd::makeRef<T>();
	checkStr(e->javaClassName(), name, "enchantment javaClassName");
	check(e->isInstanceOf(name), "enchantment isInstanceOf itself");
	check(e->isInstanceOf(kEnchantmentBase),
	      "enchantment isInstanceOf Weapon$Enchantment");
	check(!e->curse(), "enchantment is not a curse");
	check(e->messageClass() != nullptr &&
	          std::strcmp(e->messageClass()->name, name) == 0,
	      "enchantment messageClass is its own class");
	check(spd::findClass(name) != nullptr,
	      "enchantment resolves through the registry");

	spd::Bundlable* const raw = spd::newInstance(name);
	check(raw != nullptr, "registry constructs the enchantment");
	if (raw != nullptr) {
		checkStr(raw->javaClassName(), name, "constructed enchantment name");
		delete raw;
	}
}

template <class T>
void checkTrackerIdentity(const char* name) {
	const spd::Ref<T> b = spd::makeRef<T>();
	checkStr(b->javaClassName(), name, "tracker javaClassName");
	check(b->isInstanceOf(name), "tracker isInstanceOf itself");
	check(b->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff"),
	      "tracker isInstanceOf Buff");
	check(spd::findClass(name) != nullptr,
	      "tracker resolves through the registry");

	spd::Bundlable* const raw = spd::newInstance(name);
	check(raw != nullptr, "registry constructs the tracker");
	if (raw != nullptr) {
		checkStr(raw->javaClassName(), name, "constructed tracker name");
		delete raw;
	}
}

void testIdentity() {
	checkEnchantIdentity<enchantments::Blazing>(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Blazing");
	checkEnchantIdentity<enchantments::Chilling>(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Chilling");
	checkEnchantIdentity<enchantments::Elastic>(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Elastic");
	checkEnchantIdentity<enchantments::Eldritch>(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Eldritch");
	checkEnchantIdentity<enchantments::Grim>(kGrim);
	checkEnchantIdentity<enchantments::Lucky>(kLucky);
	checkEnchantIdentity<enchantments::Projecting>(kProjecting);
	checkEnchantIdentity<enchantments::Shocking>(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Shocking");
	checkEnchantIdentity<enchantments::Vampiric>(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Vampiric");
	checkEnchantIdentity<enchantments::Venomous>(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Venomous");
	checkEnchantIdentity<enchantments::Vorpal>(kVorpal);

	checkTrackerIdentity<enchantments::Grim::GrimTracker>(kGrimTracker);
	checkTrackerIdentity<enchantments::Lucky::LuckProc>(kLuckProc);
	checkTrackerIdentity<enchantments::Vorpal::VorpalTracker>(kVorpalTracker);
}

// ---------------------------------------------------------------------------
// Shared proc-chance multiplier.
// ---------------------------------------------------------------------------

void testProcChanceMultiplier() {
	resetWorld();
	const spd::Ref<EnchTestChar> ch = spd::makeRef<EnchTestChar>();
	checkNear(enchantments::enchantProcChanceMultiplier(*ch), 1.0f,
	          "headless proc chance multiplier is 1");
}

// ---------------------------------------------------------------------------
// Blazing.
// ---------------------------------------------------------------------------

void testBlazing() {
	openLevel(8, 8);
	const spd::Ref<EnchTestChar> attacker = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> defender = spd::makeRef<EnchTestChar>();
	attacker->alignment = actors::Char::Alignment::ENEMY;
	defender->alignment = actors::Char::Alignment::ALLY;
	defender->HP = defender->HT = 100;
	place(attacker, 0);
	place(defender, 1);

	const spd::Ref<weapon::Weapon> w = meleeWeapon(0);
	const spd::Ref<enchantments::Blazing> blazing =
		spd::makeRef<enchantments::Blazing>();

	// First proc: no Burning yet -> reignite at 8 turns, no direct damage.
	int64_t seed = seedWhere(1 / 3.0f, true);
	check(seed > 0, "blazing: found a proc seed");
	seedRandom(seed);
	checkInt(blazing->proc(*w, *attacker, *defender, 9), 9,
	         "blazing returns the damage");
	const spd::Ref<buffs::Buff> burning = defender->buff(kBurning);
	check(burning != nullptr, "blazing applies Burning");
	checkInt(defender->HP, 100, "blazing's first proc burns no HP directly");
	if (burning != nullptr) {
		check(static_cast<buffs::Burning*>(burning.get())
		          ->totalIncomingDMG() > 0,
		      "blazing's Burning has duration");
	}

	// Second proc with Burning already present: no reignite, so powerMulti
	// stays 1 and the direct burn damage lands.
	seed = seedWhere(1 / 3.0f, true);
	seedRandom(seed);
	blazing->proc(*w, *attacker, *defender, 9);
	check(defender->HP < 100, "blazing burns HP when Burning was present");

	// A failed roll changes nothing.
	const int hpAfter = defender->HP;
	seed = seedWhere(1 / 3.0f, false);
	seedRandom(seed);
	blazing->proc(*w, *attacker, *defender, 9);
	checkInt(defender->HP, hpAfter, "blazing's failed roll burns no HP");
}

// ---------------------------------------------------------------------------
// Chilling.
// ---------------------------------------------------------------------------

void testChilling() {
	openLevel(8, 8);
	const spd::Ref<EnchTestChar> attacker = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> defender = spd::makeRef<EnchTestChar>();
	defender->HP = defender->HT = 100;
	place(attacker, 0);
	place(defender, 1);

	const spd::Ref<weapon::Weapon> w = meleeWeapon(0);
	const spd::Ref<enchantments::Chilling> chilling =
		spd::makeRef<enchantments::Chilling>();

	int64_t seed = seedWhere(1 / 4.0f, true);
	check(seed > 0, "chilling: found a proc seed");
	seedRandom(seed);
	checkInt(chilling->proc(*w, *attacker, *defender, 4), 4,
	         "chilling returns the damage");
	const spd::Ref<buffs::Buff> chill = defender->buff(kChill);
	check(chill != nullptr, "chilling applies Chill");
	if (chill == nullptr) return;
	checkNear(chill->cooldown(), 3.0f, "chilling adds 3 turns");

	// Second proc: capped at 6 turns total.
	seed = seedWhere(1 / 4.0f, true);
	seedRandom(seed);
	chilling->proc(*w, *attacker, *defender, 4);
	checkNear(chill->cooldown(), 6.0f, "chilling caps at 6 turns");

	// Third proc: the cap is already reached, so nothing is added.
	seed = seedWhere(1 / 4.0f, true);
	seedRandom(seed);
	chilling->proc(*w, *attacker, *defender, 4);
	checkNear(chill->cooldown(), 6.0f, "chilling stays capped at 6 turns");
}

// ---------------------------------------------------------------------------
// Elastic.
// ---------------------------------------------------------------------------

void testElastic() {
	const spd::Ref<EnchTestLevel> level = openLevel(12, 8);
	const spd::Ref<EnchTestChar> attacker = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> defender = spd::makeRef<EnchTestChar>();
	defender->HP = defender->HT = 100;
	// Row 1, not row 0: Java's Level.insideMap (:1570-1576) excludes the
	// border rows, so Ballistica cannot path along the top row.
	place(attacker, 13);
	place(defender, 16);

	const spd::Ref<weapon::Weapon> w = meleeWeapon(0);
	const spd::Ref<enchantments::Elastic> elastic =
		spd::makeRef<enchantments::Elastic>();

	int64_t seed = seedWhere(1 / 5.0f, true);
	check(seed > 0, "elastic: found a proc seed");
	seedRandom(seed);
	checkInt(elastic->proc(*w, *attacker, *defender, 6), 6,
	         "elastic returns the damage");
	checkInt(defender->pos, 18, "elastic knocks the defender back 2 cells");
	checkInt(defender->HP, 100, "elastic's open-floor knockback deals no damage");

	// Missile weapons (and SpiritBow) pass closeDoors = false; the predicate
	// is observable through isInstanceOf even on plain floor.
	const spd::Ref<missiles::ThrowingKnife> knife =
		spd::makeRef<missiles::ThrowingKnife>();
	check(knife->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	          "MissileWeapon"),
	      "throwing knife is a MissileWeapon (closeDoors false)");
	check(!w->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	          "MissileWeapon"),
	      "shortsword is not a MissileWeapon (closeDoors true)");

	// A wall two cells past the defender turns the push into collision damage.
	const spd::Ref<EnchTestChar> defender2 = spd::makeRef<EnchTestChar>();
	defender2->HP = defender2->HT = 100;
	place(defender2, 20);
	attacker->pos = 19;
	level->map[22] = levels::Terrain::WALL;
	level->buildFlagMaps();

	seed = seedWhere(1 / 5.0f, true);
	seedRandom(seed);
	const int hpBefore = defender2->HP;
	elastic->proc(*w, *attacker, *defender2, 6);
	checkInt(defender2->pos, 21, "elastic stops at the wall");
	check(defender2->HP < hpBefore, "elastic's wall collision deals damage");
	check(defender2->buff(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	          "Paralysis") != nullptr,
	      "elastic's wall collision prolongs Paralysis");
}

// ---------------------------------------------------------------------------
// Eldritch.
// ---------------------------------------------------------------------------

void testEldritch() {
	const spd::Ref<EnchTestLevel> level = openLevel(12, 8);
	const spd::Ref<EnchTestChar> attacker = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> defender = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> witness = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> sameSide = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> blind = spd::makeRef<EnchTestChar>();

	attacker->alignment = actors::Char::Alignment::ENEMY;
	defender->alignment = actors::Char::Alignment::ALLY;
	witness->alignment = actors::Char::Alignment::ALLY;
	sameSide->alignment = actors::Char::Alignment::ENEMY;
	blind->alignment = actors::Char::Alignment::ALLY;

	place(attacker, 10);
	place(defender, 12);
	place(witness, 13);
	place(sameSide, 14);
	place(blind, 15);

	// Java's `fieldOfView != null`: every watcher but `blind` can see.
	for (const spd::Ref<EnchTestChar>& ch :
	     {attacker, defender, witness, sameSide}) {
		ch->fieldOfView.assign(static_cast<size_t>(level->length()), 1);
	}

	const spd::Ref<weapon::Weapon> w = meleeWeapon(0);
	const spd::Ref<enchantments::Eldritch> eldritch =
		spd::makeRef<enchantments::Eldritch>();

	const int64_t seed = seedWhere(1 / 4.0f, true);
	check(seed > 0, "eldritch: found a proc seed");
	seedRandom(seed);
	checkInt(eldritch->proc(*w, *attacker, *defender, 3), 3,
	         "eldritch returns the damage");

	const spd::Ref<buffs::Buff> terror = witness->buff(kTerror);
	check(terror != nullptr, "eldritch terrifies an aligned-against witness");
	if (terror != nullptr) {
		checkInt(static_cast<buffs::Terror*>(terror.get())->object,
		         attacker->id(), "eldritch's Terror points at the attacker");
		checkNear(terror->cooldown(), 5.0f, "eldritch's Terror lasts 5 turns");
	}
	check(sameSide->buff(kTerror) == nullptr,
	      "eldritch skips the attacker's alignment");
	check(blind->buff(kTerror) == nullptr,
	      "eldritch skips a char with no field of view");
}

// ---------------------------------------------------------------------------
// Grim.
// ---------------------------------------------------------------------------

void testGrim() {
	openLevel(8, 8);
	const spd::Ref<EnchTestChar> attacker = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> defender = spd::makeRef<EnchTestChar>();
	attacker->alignment = actors::Char::Alignment::ENEMY;
	defender->alignment = actors::Char::Alignment::ALLY;
	defender->HP = defender->HT = 100;
	place(attacker, 0);
	place(defender, 1);

	const spd::Ref<weapon::Weapon> w = meleeWeapon(0);
	const spd::Ref<enchantments::Grim> grim =
		spd::makeRef<enchantments::Grim>();

	checkInt(grim->proc(*w, *attacker, *defender, 8), 8,
	         "grim returns the damage");
	const spd::Ref<buffs::Buff> tracker = attacker->buff(kGrimTracker);
	check(tracker != nullptr, "grim attaches GrimTracker");
	if (tracker != nullptr) {
		checkNear(
			static_cast<enchantments::Grim::GrimTracker*>(tracker.get())
				->maxChance,
			0.5f, "grim's max chance at +0 is 0.5");
	}

	// Level scales the execution chance by 5% per level.
	const spd::Ref<weapon::Weapon> w4 = meleeWeapon(4);
	const spd::Ref<EnchTestChar> attacker4 = spd::makeRef<EnchTestChar>();
	grim->proc(*w4, *attacker4, *defender, 8);
	const spd::Ref<buffs::Buff> tracker4 = attacker4->buff(kGrimTracker);
	check(tracker4 != nullptr, "grim attaches GrimTracker at +4");
	if (tracker4 != nullptr) {
		checkNear(
			static_cast<enchantments::Grim::GrimTracker*>(tracker4.get())
				->maxChance,
			0.7f, "grim's max chance at +4 is 0.7");
	}

	// Immune defender: the proc returns before touching the attacker.
	const spd::Ref<EnchTestChar> immune = spd::makeRef<EnchTestChar>();
	immune->HP = immune->HT = 100;
	const spd::Ref<EnchTestBuff> grimImmune =
		spd::makeRef<EnchTestBuff>("com.spdtest.encha.ImmuneToGrim");
	grimImmune->addImmunity(kGrim);
	grimImmune->attachTo(*immune);
	const spd::Ref<EnchTestChar> attacker2 = spd::makeRef<EnchTestChar>();
	grim->proc(*w, *attacker2, *immune, 8);
	check(attacker2->buff(kGrimTracker) == nullptr,
	      "grim's immunity check skips the tracker");

	// The tracker is a one-shot: act() detaches it.
	if (tracker != nullptr) {
		check(tracker->act(), "GrimTracker::act returns true");
		check(attacker->buff(kGrimTracker) == nullptr,
		      "GrimTracker::act detaches");
	}
}

// ---------------------------------------------------------------------------
// Lucky.
// ---------------------------------------------------------------------------

void testLucky() {
	openLevel(8, 8);
	const spd::Ref<EnchTestChar> attacker = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> defender = spd::makeRef<EnchTestChar>();
	place(attacker, 0);
	place(defender, 1);

	const spd::Ref<weapon::Weapon> w = meleeWeapon(0);
	const spd::Ref<enchantments::Lucky> lucky =
		spd::makeRef<enchantments::Lucky>();

	int64_t seed = seedWhere(1 / 10.0f, true);
	check(seed > 0, "lucky: found a proc seed");
	seedRandom(seed);
	checkInt(lucky->proc(*w, *attacker, *defender, 5), 5,
	         "lucky returns the damage");
	const spd::Ref<buffs::Buff> luck = defender->buff(kLuckProc);
	check(luck != nullptr, "lucky attaches LuckProc");
	if (luck != nullptr) {
		checkInt(static_cast<enchantments::Lucky::LuckProc*>(luck.get())
		             ->ringLevel,
		         -5, "lucky's default ring level is -5");
	}

	// A failed roll detaches a previously succeeded LuckProc.
	seed = seedWhere(1 / 10.0f, false);
	check(seed > 0, "lucky: found a failure seed");
	seedRandom(seed);
	lucky->proc(*w, *attacker, *defender, 5);
	check(defender->buff(kLuckProc) == nullptr,
	      "lucky's failed roll detaches LuckProc");

	// LuckProc is a one-shot.
	const spd::Ref<enchantments::Lucky::LuckProc> proc =
		spd::makeRef<enchantments::Lucky::LuckProc>();
	proc->attachTo(*defender);
	check(proc->act(), "LuckProc::act returns true");
	check(defender->buff(kLuckProc) == nullptr, "LuckProc::act detaches");
}

// ---------------------------------------------------------------------------
// Projecting.
// ---------------------------------------------------------------------------

void testProjecting() {
	openLevel(8, 8);
	const spd::Ref<EnchTestChar> owner = spd::makeRef<EnchTestChar>();
	place(owner, 0);

	const spd::Ref<weapon::Weapon> w = meleeWeapon(0);
	w->RCH = 2;
	checkInt(w->reachFactor(owner.get()), 2, "base reach is RCH");

	const spd::Ref<enchantments::Projecting> projecting =
		spd::makeRef<enchantments::Projecting>();
	w->enchant(projecting);
	check(w->hasEnchant(kProjecting, owner.get()),
	      "Projecting matches Weapon::reachFactor's predicate");
	// RCH + round(genericProcChanceMultiplier) with no multiplier sources.
	checkInt(w->reachFactor(owner.get()), 3,
	         "Projecting adds round(multiplier) to reach");
	checkInt(projecting->proc(*w, *owner, *owner, 11), 11,
	         "projecting's proc leaves the damage unchanged");
}

// ---------------------------------------------------------------------------
// Shocking.
// ---------------------------------------------------------------------------

void testShocking() {
	openLevel(12, 8);
	const spd::Ref<EnchTestChar> attacker = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> defender = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> neighbour = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> sameSide = spd::makeRef<EnchTestChar>();
	attacker->alignment = actors::Char::Alignment::ENEMY;
	defender->alignment = actors::Char::Alignment::ALLY;
	neighbour->alignment = actors::Char::Alignment::ALLY;
	sameSide->alignment = actors::Char::Alignment::ENEMY;
	for (const spd::Ref<EnchTestChar>& ch :
	     {attacker, defender, neighbour, sameSide}) {
		ch->HP = ch->HT = 100;
	}
	// Row 1, not row 0: the border row is not passable, so PathFinder's
	// distance flood from a border cell reaches no neighbour.
	place(attacker, 13);
	place(defender, 17);
	place(neighbour, 18);
	place(sameSide, 19);

	const spd::Ref<weapon::Weapon> w = meleeWeapon(0);
	const spd::Ref<enchantments::Shocking> shocking =
		spd::makeRef<enchantments::Shocking>();

	const int64_t seed = seedWhere(1 / 3.0f, true);
	check(seed > 0, "shocking: found a proc seed");
	seedRandom(seed);
	checkInt(shocking->proc(*w, *attacker, *defender, 10), 10,
	         "shocking returns the damage");

	checkInt(neighbour->HP, 95, "shocking arcs half the damage to a neighbour");
	checkInt(sameSide->HP, 100, "shocking spares the attacker's alignment");
	checkInt(defender->HP, 100, "shocking never hurts the defender");
	checkInt(attacker->HP, 100, "shocking never hurts the attacker");
}

// ---------------------------------------------------------------------------
// Vampiric.
// ---------------------------------------------------------------------------

void testVampiric() {
	openLevel(8, 8);
	const spd::Ref<EnchTestChar> attacker = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> defender = spd::makeRef<EnchTestChar>();
	attacker->alignment = actors::Char::Alignment::ENEMY;
	defender->alignment = actors::Char::Alignment::ALLY;
	attacker->HP = 50;
	attacker->HT = 100;
	place(attacker, 0);
	place(defender, 1);

	const spd::Ref<weapon::Weapon> w = meleeWeapon(0);
	const spd::Ref<enchantments::Vampiric> vampiric =
		spd::makeRef<enchantments::Vampiric>();

	// missing 50% -> heal chance 17.5%.
	int64_t seed = seedWhere(0.175f, true);
	check(seed > 0, "vampiric: found a proc seed");
	seedRandom(seed);
	checkInt(vampiric->proc(*w, *attacker, *defender, 10), 10,
	         "vampiric returns the damage");
	checkInt(attacker->HP, 55, "vampiric heals half the damage");

	// The heal is capped at the missing HP.
	attacker->HP = 99;
	seed = seedWhere(0.0525f, true);
	check(seed > 0, "vampiric: found a capped-heal seed");
	seedRandom(seed);
	vampiric->proc(*w, *attacker, *defender, 10);
	checkInt(attacker->HP, 100, "vampiric's heal is capped at missing HP");

	// A neutral, non-Mimic defender never heals.
	attacker->HP = 50;
	defender->alignment = actors::Char::Alignment::NEUTRAL;
	seed = seedWhere(0.175f, true);
	seedRandom(seed);
	vampiric->proc(*w, *attacker, *defender, 10);
	checkInt(attacker->HP, 50, "vampiric skips a neutral non-Mimic defender");
}

// ---------------------------------------------------------------------------
// Venomous.
// ---------------------------------------------------------------------------

void testVenomous() {
	openLevel(8, 8);
	const spd::Ref<EnchTestChar> attacker = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> defender = spd::makeRef<EnchTestChar>();
	defender->HP = defender->HT = 100;
	place(attacker, 0);
	place(defender, 1);

	const spd::Ref<weapon::Weapon> w = meleeWeapon(0);
	const spd::Ref<enchantments::Venomous> venomous =
		spd::makeRef<enchantments::Venomous>();

	int64_t seed = seedWhere(1 / 4.0f, true);
	check(seed > 0, "venomous: found a proc seed");
	seedRandom(seed);
	checkInt(venomous->proc(*w, *attacker, *defender, 7), 7,
	         "venomous returns the damage");
	const spd::Ref<buffs::Buff> poison = defender->buff(kPoison);
	check(poison != nullptr, "venomous applies Poison");
	if (poison == nullptr) return;
	const int first = static_cast<buffs::Poison*>(poison.get())
	                      ->totalIncomingDMG();
	check(first > 0, "venomous's Poison has duration");

	// A second proc extends the same Poison instance.
	seed = seedWhere(1 / 4.0f, true);
	seedRandom(seed);
	venomous->proc(*w, *attacker, *defender, 7);
	check(defender->buff(kPoison) == poison, "venomous reuses the Poison");
	check(static_cast<buffs::Poison*>(poison.get())->totalIncomingDMG() >
	          first,
	      "venomous extends the Poison");
}

// ---------------------------------------------------------------------------
// Vorpal.
// ---------------------------------------------------------------------------

void testVorpal() {
	openLevel(8, 8);
	const spd::Ref<EnchTestChar> attacker = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> defender = spd::makeRef<EnchTestChar>();
	defender->HP = defender->HT = 100;
	place(attacker, 0);
	place(defender, 1);

	const spd::Ref<weapon::Weapon> w = meleeWeapon(0);
	const spd::Ref<enchantments::Vorpal> vorpal =
		spd::makeRef<enchantments::Vorpal>();

	int64_t seed = seedWhere(1 / 4.0f, true);
	check(seed > 0, "vorpal: found a proc seed");
	seedRandom(seed);
	checkInt(vorpal->proc(*w, *attacker, *defender, 8), 8,
	         "vorpal returns the damage");
	const spd::Ref<buffs::Buff> tracker = attacker->buff(kVorpalTracker);
	check(tracker != nullptr, "vorpal attaches VorpalTracker");
	if (tracker != nullptr) {
		checkNear(
			static_cast<enchantments::Vorpal::VorpalTracker*>(tracker.get())
				->powerMulti,
			1.0f, "vorpal's power multiplier at +0 is 1");
		check(tracker->act(), "VorpalTracker::act returns true");
		check(attacker->buff(kVorpalTracker) == nullptr,
		      "VorpalTracker::act detaches");
	}

	// An immune defender (Bleeding immunity) skips the tracker.
	const spd::Ref<EnchTestChar> immune = spd::makeRef<EnchTestChar>();
	immune->HP = immune->HT = 100;
	const spd::Ref<EnchTestBuff> bleedImmune =
		spd::makeRef<EnchTestBuff>("com.spdtest.encha.ImmuneToBleeding");
	bleedImmune->addImmunity(kBleeding);
	bleedImmune->attachTo(*immune);
	const spd::Ref<EnchTestChar> attacker2 = spd::makeRef<EnchTestChar>();
	seed = seedWhere(1 / 4.0f, true);
	seedRandom(seed);
	vorpal->proc(*w, *attacker2, *immune, 8);
	check(attacker2->buff(kVorpalTracker) == nullptr,
	      "vorpal's Bleeding immunity skips the tracker");
}

// ---------------------------------------------------------------------------
// Save round-trips.
// ---------------------------------------------------------------------------

template <class T>
void checkEnchantRoundTrip(const char* name) {
	const spd::Ref<T> e = spd::makeRef<T>();
	spd::Bundle parent;
	parent.putBundlable("e", e.get());

	spd::Bundlable* const raw = parent.get("e");
	check(raw != nullptr, "enchantment round-trips");
	if (raw == nullptr) return;
	const spd::Ref<weapon::Weapon::Enchantment> restored(
		static_cast<weapon::Weapon::Enchantment*>(raw));
	checkStr(restored->javaClassName(), name, "restored enchantment name");
	check(restored->isInstanceOf(kEnchantmentBase),
	      "restored enchantment is a Weapon$Enchantment");
}

template <class T>
void checkTrackerRoundTrip(const char* name) {
	const spd::Ref<T> b = spd::makeRef<T>();
	spd::Bundle parent;
	parent.putBundlable("b", b.get());

	spd::Bundlable* const raw = parent.get("b");
	check(raw != nullptr, "tracker round-trips");
	if (raw == nullptr) return;
	const spd::Ref<buffs::Buff> restored(static_cast<buffs::Buff*>(raw));
	checkStr(restored->javaClassName(), name, "restored tracker name");
}

void testBundleRoundTrips() {
	resetWorld();
	checkEnchantRoundTrip<enchantments::Blazing>(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Blazing");
	checkEnchantRoundTrip<enchantments::Chilling>(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Chilling");
	checkEnchantRoundTrip<enchantments::Elastic>(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Elastic");
	checkEnchantRoundTrip<enchantments::Eldritch>(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Eldritch");
	checkEnchantRoundTrip<enchantments::Grim>(kGrim);
	checkEnchantRoundTrip<enchantments::Lucky>(kLucky);
	checkEnchantRoundTrip<enchantments::Projecting>(kProjecting);
	checkEnchantRoundTrip<enchantments::Shocking>(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Shocking");
	checkEnchantRoundTrip<enchantments::Vampiric>(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Vampiric");
	checkEnchantRoundTrip<enchantments::Venomous>(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Venomous");
	checkEnchantRoundTrip<enchantments::Vorpal>(kVorpal);

	checkTrackerRoundTrip<enchantments::Grim::GrimTracker>(kGrimTracker);
	checkTrackerRoundTrip<enchantments::Lucky::LuckProc>(kLuckProc);
	checkTrackerRoundTrip<enchantments::Vorpal::VorpalTracker>(kVorpalTracker);

	// A Weapon carrying an enchantment round-trips through its own save
	// format (the enchantment member is a Bundlable reference).
	const spd::Ref<melee::WornShortsword> w =
		spd::makeRef<melee::WornShortsword>();
	w->enchant(spd::makeRef<enchantments::Blazing>());
	spd::Bundle saved;
	w->storeInBundle(saved);
	saved.putString("__className", w->javaClassName());
	spd::Bundle parent;
	parent.putBundle("w", saved);
	spd::Bundlable* const raw = parent.get("w");
	check(raw != nullptr, "enchantment-carrying weapon round-trips");
	if (raw != nullptr) {
		const spd::Ref<melee::WornShortsword> restored(
			static_cast<melee::WornShortsword*>(raw));
		check(restored->enchantment != nullptr,
		      "restored weapon keeps its enchantment");
		if (restored->enchantment != nullptr) {
			check(restored->enchantment->isInstanceOf(
			          "com.shatteredpixel.shatteredpixeldungeon.items.weapon."
			          "enchantments.Blazing"),
			      "restored weapon's enchantment is Blazing");
		}
	}
}

}  // namespace

int main() {
	testIdentity();
	testProcChanceMultiplier();
	testBlazing();
	testChilling();
	testElastic();
	testEldritch();
	testGrim();
	testLucky();
	testProjecting();
	testShocking();
	testVampiric();
	testVenomous();
	testVorpal();
	testBundleRoundTrips();

	if (g_failures == 0) {
		std::printf("test_weapon_ench_a: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_weapon_ench_a: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
