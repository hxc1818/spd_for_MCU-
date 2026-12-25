// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue
// and ...ArmoredStatue.
//
// WHAT THIS PINS (Statue.java v4.0.3, 224 lines; ArmoredStatue.java 133)
//  1. Defaults: PASSIVE state, INORGANIC, Grim resistance, EXP 0, HP/HT
//     15 + depth*5, defenseSkill 4 + depth, the StatueSprite dotted name and
//     null weapon; ArmoredStatue doubles HP (30 + depth*10), keeps the rest
//     and starts with null armor. spawningWeight() is 0 and reset() is true.
//  2. landmark(): the dotted Notes$Landmark.STATUE name while levelGenStatue,
//     null once it is false.
//  3. Weapon combat: damageRoll() delegates to the equipped weapon (owning
//     char), attackSkill() is the truncated (9+depth)*accuracyFactor,
//     attackDelay() is Mob::attackDelay()*delayFactor, drRoll() is Char's
//     draw then NormalIntRange(0, depth+defenseFactor), canAttack() is
//     super || weapon.canReach (short-circuit), and attackProc() runs the
//     weapon's proc after Char's.
//  4. Passive wakeup: beckon() is ignored while PASSIVE; a negative buff
//     wakes it; a positive one does not; damage() wakes it.
//  5. Armored combat: armor DR draws in drRoll(), evasionFactor in
//     defenseSkill(), armor proc in defenseProc(), and glyphLevel() takes the
//     max of Char's answer and armor.buffedLvl() for a matching glyph.
//  6. Bundle round-trips: the weapon (and armor) restore through the class
//     registry; a null slot writes nothing and restores null;
//     levelGenStatue is NOT saved and restores true.
//  7. Registry round-trip through spd::newInstance.
//  8. die(): a CorruptingTracker (name-tested) skips both drops, so the mob
//     dies without dropping; the weapon/armor stay owned. Without the tracker
//     die() drops them through Level::drop into a Heap (and the ItemSprite
//     drop is a headless no-op).
//
// REFUSALS (subprocess cases at the bottom, each MUST abort):
//   weapon-proc    -- attackProc() with a real weapon reaches Weapon::proc.
//   armor-proc     -- ArmoredStatue::defenseProc reaches Armor::proc.
// createWeapon() is not run here; the proc paths below are the pinned
// refusals.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/ArmoredStatue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Statue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
namespace mobs = actors::mobs;
namespace items = game::items;
namespace armor = items::armor;
namespace melee = items::weapon::melee;
namespace messages = game::messages;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestLevel;

const char* const kStatueName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue";
const char* const kArmoredStatueName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredStatue";
const char* const kStatueSprite =
	"com.shatteredpixel.shatteredpixeldungeon.sprites.StatueSprite";
const char* const kWornShortswordName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.WornShortsword";
const char* const kClothArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.ClothArmor";
const char* const kCorruptingTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Corrupting$CorruptingTracker";
const char* const kTestGlyphName = "com.testmobs.TestGlyph";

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

void checkBits(float got, float want, const char* what) {
	++g_checks;
	if (bits(got) != bits(want)) {
		std::fprintf(stderr, "FAIL: %s (got %#010x, want %#010x)\n", what,
		             static_cast<unsigned>(bits(got)),
		             static_cast<unsigned>(bits(want)));
		++g_failures;
	}
}

// A weapon whose every combat contribution is fixed and observable, so the
// Statue's delegation can be pinned without the unported enchantment family.
class TestWeapon : public melee::WornShortsword {
public:
	int32_t fixedDamage = 7;
	int32_t procBonus = 5;
	float accuracy = 1.0f;
	float delay = 1.0f;
	int reach = 1;
	int defense = 0;

	int procCalls = 0;
	actors::Char* lastOwner = nullptr;
	actors::Char* lastAttacker = nullptr;
	actors::Char* lastDefender = nullptr;

	int32_t damageRoll(actors::Char* owner) override {
		lastOwner = owner;
		return fixedDamage;
	}
	float accuracyFactor(actors::Char* owner, actors::Char* target) override {
		(void)owner;
		(void)target;
		return accuracy;
	}
	float delayFactor(actors::Char* owner) override {
		(void)owner;
		return delay;
	}
	int reachFactor(actors::Char* owner) override {
		(void)owner;
		return reach;
	}
	int defenseFactor(actors::Char* owner) override {
		(void)owner;
		return defense;
	}
	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override {
		++procCalls;
		lastAttacker = attacker;
		lastDefender = defender;
		return damage + procBonus;
	}
};

// An armor whose proc is observable; everything else is ClothArmor's.
class TestArmor : public armor::ClothArmor {
public:
	int32_t procBonus = 3;
	int procCalls = 0;
	actors::Char* lastAttacker = nullptr;
	actors::Char* lastDefender = nullptr;

	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override {
		++procCalls;
		lastAttacker = attacker;
		lastDefender = defender;
		return damage + procBonus;
	}
};

// A glyph identity only: hasGlyph() compares javaClassName exactly, and no
// concrete glyph is ported.
class TestGlyph : public armor::Armor::Glyph {
public:
	int proc(armor::Armor& arm, actors::Char& attacker,
	         actors::Char& defender, int damage) override {
		(void)arm;
		(void)attacker;
		(void)defender;
		return damage;
	}
	const char* javaClassName() const override { return kTestGlyphName; }
	bool isInstanceOf(const char* name) const override {
		return std::strcmp(name, kTestGlyphName) == 0 ||
		       Glyph::isInstanceOf(name);
	}
};

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, depth 0 and the default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::journal::Notes::reset();
	game::Dungeon::depth = 0;
	watabou::Random::resetGenerators();
}

// A fully open 9x9 floor (interior cells 1..7), installed as Dungeon.level.
spd::Ref<TestLevel> openLevel() {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

// ---------------------------------------------------------------------------
// 1-2. Defaults and landmark
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();

	const auto statue = spd::makeRef<mobs::Statue>();
	checkEq(statue->HP, 15, "Statue HP at depth 0");
	checkEq(statue->HT, 15, "Statue HT at depth 0");
	checkEq(statue->defenseSkill_, 4, "Statue defenseSkill at depth 0");
	checkEq(statue->EXP, 0, "Statue EXP");
	check(statue->state == statue->PASSIVE, "Statue starts PASSIVE");
	check(statue->properties().contains(actors::Char::Property::INORGANIC),
	      "Statue is INORGANIC");
	check(statue->spriteClass != nullptr &&
	          std::strcmp(statue->spriteClass, kStatueSprite) == 0,
	      "Statue spriteClass is StatueSprite");
	check(statue->weapon_ == nullptr, "Statue starts without a weapon");
	check(statue->levelGenStatue, "levelGenStatue defaults true");
	check(statue->alignment == actors::Char::Alignment::ENEMY,
	      "Statue alignment ENEMY (Mob)");
	checkBits(statue->spawningWeight(), 0.0f, "Statue spawningWeight 0");
	check(statue->reset(), "Statue reset is true");
	check(std::strcmp(statue->javaClassName(), kStatueName) == 0,
	      "Statue javaClassName");
	check(statue->landmark() != nullptr &&
	          std::strcmp(statue->landmark(),
	                      "com.shatteredpixel.shatteredpixeldungeon.journal."
	                      "Notes$Landmark.STATUE") == 0,
	      "Statue landmark is Notes$Landmark.STATUE");
	statue->levelGenStatue = false;
	check(statue->landmark() == nullptr,
	      "non-levelgen Statue has no landmark");

	// resistances is protected; resist() is the public reader. A buff whose
	// identity is Grim halves the effect exactly once.
	const auto grim = spd::makeRef<testmobs::bufftest::NamedBuff>(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Grim");
	checkBits(statue->resist(*grim), 0.5f, "Statue resists Grim");

	game::Dungeon::depth = 7;
	const auto deep = spd::makeRef<mobs::Statue>();
	checkEq(deep->HP, 50, "Statue HP at depth 7 is 15+35");
	checkEq(deep->HT, 50, "Statue HT at depth 7 is 15+35");
	checkEq(deep->defenseSkill_, 11, "Statue defenseSkill at depth 7 is 4+7");

	const auto armored = spd::makeRef<mobs::ArmoredStatue>();
	checkEq(armored->HP, 100, "ArmoredStatue HP at depth 7 is 30+70");
	checkEq(armored->HT, 100, "ArmoredStatue HT at depth 7 is 30+70");
	checkEq(armored->defenseSkill_, 11,
	        "ArmoredStatue keeps Statue's defenseSkill");
	check(armored->armor_ == nullptr, "ArmoredStatue starts without armor");
	check(armored->state == armored->PASSIVE,
	      "ArmoredStatue starts PASSIVE");
	check(std::strcmp(armored->javaClassName(), kArmoredStatueName) == 0,
	      "ArmoredStatue javaClassName");
}

// ---------------------------------------------------------------------------
// 3. Weapon combat
// ---------------------------------------------------------------------------

void testWeaponCombat() {
	openLevel();
	game::Dungeon::depth = 3;

	const auto statue = spd::makeRef<mobs::Statue>();
	const auto weapon = spd::makeRef<TestWeapon>();
	weapon->fixedDamage = 11;
	weapon->accuracy = 0.5f;
	weapon->delay = 0.5f;
	weapon->defense = 4;
	weapon->reach = 3;
	statue->weapon_ = weapon;

	checkEq(statue->damageRoll(), 11, "damageRoll delegates to the weapon");
	check(weapon->lastOwner == statue.get(),
	      "the weapon sees the statue as owner");
	check(statue->weapon() == weapon.get(), "weapon() exposes the field");

	// (int)((9+depth) * accuracyFactor) = (int)(12 * 0.5f) = 6.
	checkEq(statue->attackSkill(nullptr), 6,
	        "attackSkill truncates (9+depth)*accuracyFactor");

	checkBits(statue->attackDelay(),
	          statue->Mob::attackDelay() * 0.5f,
	          "attackDelay is Mob's delay times the weapon factor");

	// drRoll: Char's draw first, then NormalIntRange(0, depth+defense).
	const int64_t seed = 0x51a7c3;
	watabou::Random::pushGenerator(seed);
	actors::Char& asChar = *statue;
	const int32_t base = asChar.actors::Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 3 + 4);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = statue->drRoll();
	watabou::Random::popGenerator();
	checkEq(got, base + extra,
	        "drRoll is Char's draw then NormalIntRange(0, depth+def)");

	// attackProc: Char's proc then the weapon's, in that order.
	TestEnemy enemy;
	enemy.pos = 31;
	enemy.HP = 10;
	enemy.HT = 10;
	checkEq(statue->attackProc(&enemy, 10), 15,
	        "attackProc adds the weapon's proc bonus");
	checkEq(weapon->procCalls, 1, "weapon proc ran exactly once");
	check(weapon->lastAttacker == statue.get(),
	      "weapon proc sees the statue as attacker");
	check(weapon->lastDefender == &enemy,
	      "weapon proc sees the target as defender");

	// The real WornShortsword damage roll is reproduced draw for draw.
	const auto real = spd::makeRef<melee::WornShortsword>();
	statue->weapon_ = real;
	watabou::Random::pushGenerator(seed);
	const int32_t expected = real->damageRoll(statue.get());
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(seed);
	const int32_t delegated = statue->damageRoll();
	watabou::Random::popGenerator();
	checkEq(delegated, expected,
	        "damageRoll reproduces WornShortsword's own draw");
}

void testCanAttack() {
	openLevel();

	const auto statue = spd::makeRef<mobs::Statue>();
	statue->pos = 20;  // (2, 2), interior
	const auto weapon = spd::makeRef<TestWeapon>();
	weapon->reach = 3;
	statue->weapon_ = weapon;

	TestEnemy adjacent;
	adjacent.pos = 21;  // (3, 2)
	check(statue->canAttack(&adjacent),
	      "adjacent target is attackable via Mob::canAttack");

	TestEnemy inReach;
	inReach.pos = 23;  // (5, 2), distance 3
	check(statue->canAttack(&inReach),
	      "target at distance 3 is attackable via weapon.canReach");

	TestEnemy beyondReach;
	beyondReach.pos = 24;  // (6, 2), distance 4
	check(!statue->canAttack(&beyondReach),
	      "target at distance 4 is beyond reach 3");
}

// ---------------------------------------------------------------------------
// 4. Passive wakeup
// ---------------------------------------------------------------------------

void testPassiveWakeup() {
	openLevel();

	const auto statue = spd::makeRef<mobs::Statue>();
	statue->pos = 30;
	statue->HP = statue->HT = 15;
	statue->target = -1;
	statue->beckon(31);
	checkEq(statue->target, -1, "PASSIVE ignores beckon");
	check(statue->state == statue->PASSIVE, "PASSIVE stays PASSIVE");

	statue->state = statue->HUNTING;
	statue->beckon(31);
	checkEq(statue->target, 31, "awake beckon records the target");
	check(statue->state == statue->HUNTING, "HUNTING stays HUNTING");

	// A negative buff wakes it through the add() override.
	const auto negative = spd::makeRef<testmobs::bufftest::NamedBuff>(
		"com.testmobs.NegativeBuff");
	negative->type = buffs::Buff::buffType::NEGATIVE;
	const auto sleeper = spd::makeRef<mobs::Statue>();
	check(sleeper->state == sleeper->PASSIVE, "second statue is PASSIVE");
	negative->attachTo(*sleeper);
	check(sleeper->state == sleeper->HUNTING,
	      "a negative buff wakes the statue");
	negative->detach();

	// A positive buff does not.
	const auto positive = spd::makeRef<testmobs::bufftest::NamedBuff>(
		"com.testmobs.PositiveBuff");
	positive->type = buffs::Buff::buffType::POSITIVE;
	const auto sleeper2 = spd::makeRef<mobs::Statue>();
	positive->attachTo(*sleeper2);
	check(sleeper2->state == sleeper2->PASSIVE,
	      "a positive buff does not wake the statue");

	// Damage wakes it.
	const auto hit = spd::makeRef<mobs::Statue>();
	hit->HP = hit->HT = 15;
	hit->damage(1, actors::Char::DamageSource("com.testmobs.TestDamage"));
	check(hit->state == hit->HUNTING, "damage wakes the statue");
	checkEq(hit->HP, 14, "the damage still lands");
}

// ---------------------------------------------------------------------------
// 5. Armored combat
// ---------------------------------------------------------------------------

void testArmoredCombat() {
	openLevel();
	game::Dungeon::depth = 4;

	const auto statue = spd::makeRef<mobs::ArmoredStatue>();
	statue->pos = 40;  // (4, 4), interior
	statue->state = statue->HUNTING;

	const auto weapon = spd::makeRef<TestWeapon>();
	weapon->defense = 2;
	statue->weapon_ = weapon;

	const auto testArmor = spd::makeRef<TestArmor>();
	testArmor->procBonus = 3;
	statue->armor_ = testArmor;
	check(statue->armor() == testArmor.get(), "armor() exposes the field");

	// drRoll: Statue's (Char draw + (0, depth+weaponDef)) then armor's
	// NormalIntRange(DRMin, DRMax), in that order.
	const int64_t seed = 0xa2b0c4;
	watabou::Random::pushGenerator(seed);
	actors::Char& asChar = *statue;
	const int32_t base = asChar.actors::Char::drRoll();
	const int32_t weaponDraw = watabou::Random::NormalIntRange(0, 4 + 2);
	const int32_t armorDraw = watabou::Random::NormalIntRange(
		testArmor->DRMin(), testArmor->DRMax());
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = statue->drRoll();
	watabou::Random::popGenerator();
	checkEq(got, base + weaponDraw + armorDraw,
	        "ArmoredStatue drRoll adds the armor DR draw last");

	// defenseSkill = round(armor.evasionFactor(this, Mob::defenseSkill)).
	const float evasion = static_cast<float>(statue->Mob::defenseSkill(nullptr));
	checkEq(statue->defenseSkill(nullptr),
	        spd::Math::round(testArmor->evasionFactor(*statue, evasion)),
	        "defenseSkill wraps Mob's answer in the armor evasion factor");

	// defenseProc: armor.proc first, then Mob's bookkeeping.
	TestEnemy enemy;
	enemy.pos = 41;
	enemy.HP = 10;
	enemy.HT = 10;
	const int32_t damage = statue->defenseProc(&enemy, 8);
	checkEq(testArmor->procCalls, 1, "armor proc ran exactly once");
	checkEq(damage, 11, "defenseProc returns the armor-proc'd damage");
	check(testArmor->lastAttacker == &enemy,
	      "armor proc sees the attacker");
	check(testArmor->lastDefender == statue.get(),
	      "armor proc sees the statue as defender");

	// glyphLevel: a matching glyph takes max(Char's -1, armor.buffedLvl()).
	checkEq(statue->glyphLevel(kTestGlyphName), -1,
	        "no glyph: Char's glyphLevel answer");
	statue->armor_->glyph = spd::makeRef<TestGlyph>();
	statue->armor_->level(2);
	checkEq(statue->glyphLevel(kTestGlyphName), 2,
	        "matching glyph: max(super, armor.buffedLvl)");
	checkEq(statue->glyphLevel("com.testmobs.OtherGlyph"), -1,
	        "non-matching glyph falls back to super");
}

// ---------------------------------------------------------------------------
// 6-7. Bundle round-trips and the registry
// ---------------------------------------------------------------------------

void testBundleRoundTrip() {
	resetWorld();

	// Weapon round-trip.
	const auto statue = spd::makeRef<mobs::Statue>();
	statue->weapon_ = spd::makeRef<melee::WornShortsword>();
	statue->levelGenStatue = false;
	statue->HP = 25;
	statue->HT = 25;

	spd::Bundle parent;
	parent.putBundlable("mob", statue.get());
	const std::unique_ptr<spd::Bundlable> restored(parent.get("mob"));
	check(restored != nullptr, "Statue bundle name resolves");
	if (restored != nullptr) {
		const auto* const asStatue =
			static_cast<mobs::Statue*>(restored.get());
		check(asStatue->weapon_ != nullptr, "the weapon is restored");
		if (asStatue->weapon_ != nullptr) {
			check(std::strcmp(asStatue->weapon_->javaClassName(),
			                  kWornShortswordName) == 0,
			      "the weapon restores as WornShortsword");
			checkEq(asStatue->weapon_->STRReq(), 10, "restored weapon STRReq");
		}
		checkEq(asStatue->HP, 25, "Statue HP round-trips");
		check(asStatue->state == asStatue->PASSIVE,
		      "PASSIVE state round-trips");
		check(asStatue->levelGenStatue,
		      "levelGenStatue is not saved and restores true");
	}

	// A null weapon writes nothing and restores null.
	const auto bare = spd::makeRef<mobs::Statue>();
	spd::Bundle bareParent;
	bareParent.putBundlable("mob", bare.get());
	const std::unique_ptr<spd::Bundlable> bareRestored(
		bareParent.get("mob"));
	check(bareRestored != nullptr, "bare Statue resolves");
	if (bareRestored != nullptr) {
		check(static_cast<mobs::Statue*>(bareRestored.get())->weapon_ ==
		          nullptr,
		      "a null weapon restores null");
	}

	// ArmoredStatue: weapon and armor both round-trip.
	const auto armored = spd::makeRef<mobs::ArmoredStatue>();
	armored->weapon_ = spd::makeRef<melee::WornShortsword>();
	armored->armor_ = spd::makeRef<armor::ClothArmor>();
	spd::Bundle armoredParent;
	armoredParent.putBundlable("mob", armored.get());
	const std::unique_ptr<spd::Bundlable> armoredRestored(
		armoredParent.get("mob"));
	check(armoredRestored != nullptr, "ArmoredStatue bundle resolves");
	if (armoredRestored != nullptr) {
		const auto* const asArmored =
			static_cast<mobs::ArmoredStatue*>(armoredRestored.get());
		check(asArmored->weapon_ != nullptr,
		      "ArmoredStatue weapon is restored");
		check(asArmored->armor_ != nullptr,
		      "ArmoredStatue armor is restored");
		if (asArmored->armor_ != nullptr) {
			check(std::strcmp(asArmored->armor_->javaClassName(),
			                  kClothArmorName) == 0,
			      "the armor restores as ClothArmor");
			checkEq(asArmored->armor_->tier, 1, "restored armor tier");
		}
	}

	// A null armor restores null.
	const auto unarmored = spd::makeRef<mobs::ArmoredStatue>();
	unarmored->weapon_ = spd::makeRef<melee::WornShortsword>();
	spd::Bundle unarmoredParent;
	unarmoredParent.putBundlable("mob", unarmored.get());
	const std::unique_ptr<spd::Bundlable> unarmoredRestored(
		unarmoredParent.get("mob"));
	check(unarmoredRestored != nullptr, "unarmored bundle resolves");
	if (unarmoredRestored != nullptr) {
		check(static_cast<mobs::ArmoredStatue*>(unarmoredRestored.get())
		          ->armor_ == nullptr,
		      "a null armor restores null");
	}
}

void testRegistry() {
	resetWorld();

	const std::unique_ptr<spd::Bundlable> rawStatue(
		spd::newInstance(kStatueName));
	check(rawStatue != nullptr, "Statue is registered");
	if (rawStatue != nullptr) {
		check(std::strcmp(rawStatue->javaClassName(), kStatueName) == 0,
		      "registry built the Statue");
		checkEq(static_cast<mobs::Statue*>(rawStatue.get())->HP, 15,
		        "newInstance Statue HP");
	}

	const std::unique_ptr<spd::Bundlable> rawArmored(
		spd::newInstance(kArmoredStatueName));
	check(rawArmored != nullptr, "ArmoredStatue is registered");
	if (rawArmored != nullptr) {
		check(std::strcmp(rawArmored->javaClassName(),
		                  kArmoredStatueName) == 0,
		      "registry built the ArmoredStatue");
		checkEq(static_cast<mobs::ArmoredStatue*>(rawArmored.get())->HP, 30,
		        "newInstance ArmoredStatue HP");
	}
}

// ---------------------------------------------------------------------------
// 8. die(): the CorruptingTracker skip
// ---------------------------------------------------------------------------

void testDeathDropSkippedWhenCorrupted() {
	const auto level = openLevel();

	const auto statue = spd::makeRef<mobs::Statue>();
	statue->pos = 30;
	statue->HP = statue->HT = 15;
	statue->alignment = actors::Char::Alignment::ALLY;
	statue->weapon_ = spd::makeRef<melee::WornShortsword>();
	level->mobs.add(statue);
	actors::Actor::add(statue);

	const auto tracker = spd::makeRef<testmobs::bufftest::NamedBuff>(
		kCorruptingTracker);
	tracker->attachTo(*statue);

	statue->die();
	checkEq(statue->HP, 0, "corrupted Statue dies");
	check(!level->mobs.contains(statue),
	      "corrupted Statue leaves level.mobs");
	check(statue->weapon_ != nullptr,
	      "corrupted Statue keeps its weapon (no drop)");
	check(!statue->weapon_->levelKnown,
	      "corrupted Statue's weapon is not identified");

	const auto armored = spd::makeRef<mobs::ArmoredStatue>();
	armored->pos = 31;
	armored->HP = armored->HT = 30;
	armored->alignment = actors::Char::Alignment::ALLY;
	armored->weapon_ = spd::makeRef<melee::WornShortsword>();
	armored->armor_ = spd::makeRef<armor::ClothArmor>();
	level->mobs.add(armored);
	actors::Actor::add(armored);

	const auto tracker2 = spd::makeRef<testmobs::bufftest::NamedBuff>(
		kCorruptingTracker);
	tracker2->attachTo(*armored);

	armored->die();
	checkEq(armored->HP, 0, "corrupted ArmoredStatue dies");
	check(!level->mobs.contains(armored),
	      "corrupted ArmoredStatue leaves level.mobs");
	check(armored->weapon_ != nullptr,
	      "corrupted ArmoredStatue keeps its weapon");
	check(armored->armor_ != nullptr,
	      "corrupted ArmoredStatue keeps its armor");
}

// ---------------------------------------------------------------------------
// 8b. die(): the weapon/armor drops (Level::drop + Heap)
// ---------------------------------------------------------------------------

void testDeathDropsGear() {
	const auto level = openLevel();

	const auto statue = spd::makeRef<mobs::Statue>();
	statue->pos = 30;
	statue->HP = statue->HT = 15;
	statue->alignment = actors::Char::Alignment::ALLY;
	const auto weapon = spd::makeRef<melee::WornShortsword>();
	statue->weapon_ = weapon;
	level->mobs.add(statue);
	actors::Actor::add(statue);

	statue->die();
	checkEq(statue->HP, 0, "Statue dies");
	const spd::Ref<items::Heap> weaponHeap = level->heaps.get(30);
	check(weaponHeap != nullptr, "die() drops the weapon onto the level");
	if (weaponHeap != nullptr) {
		check(weaponHeap->items.contains(weapon),
		      "the heap holds the weapon");
	}

	const auto armored = spd::makeRef<mobs::ArmoredStatue>();
	armored->pos = 31;
	armored->HP = armored->HT = 30;
	armored->alignment = actors::Char::Alignment::ALLY;
	armored->weapon_ = spd::makeRef<melee::WornShortsword>();
	const auto armor = spd::makeRef<armor::ClothArmor>();
	armored->armor_ = armor;
	level->mobs.add(armored);
	actors::Actor::add(armored);

	armored->die();
	checkEq(armored->HP, 0, "ArmoredStatue dies");
	const spd::Ref<items::Heap> armorHeap = level->heaps.get(31);
	check(armorHeap != nullptr,
	      "ArmoredStatue die() drops the armor onto the level");
	if (armorHeap != nullptr) {
		check(armorHeap->items.contains(armor), "the heap holds the armor");
		check(armorHeap->items.contains(armored->weapon_),
		      "ArmoredStatue also drops its weapon");
	}
}

// ---------------------------------------------------------------------------
// 9. description(): the message-class chains
// ---------------------------------------------------------------------------

void testDescriptions() {
	resetWorld();

	const auto statue = spd::makeRef<mobs::Statue>();
	const spd::String bare = statue->description();
	check(std::string(bare.c_str()).find("!!!NO TEXT FOUND!!!") ==
	          std::string::npos,
	      "Statue description resolves its message key");

	const auto weapon = spd::makeRef<melee::WornShortsword>();
	statue->weapon_ = weapon;
	const std::string withWeapon = statue->description().c_str();
	check(withWeapon.find(weapon->name().c_str()) != std::string::npos,
	      "Statue description names the weapon");

	const auto armored = spd::makeRef<mobs::ArmoredStatue>();
	const auto armorItem = spd::makeRef<armor::ClothArmor>();
	armored->weapon_ = spd::makeRef<melee::WornShortsword>();
	armored->armor_ = armorItem;
	const std::string armoredDesc = armored->description().c_str();
	check(armoredDesc.find(armored->weapon_->name().c_str()) !=
	          std::string::npos,
	      "ArmoredStatue description names the weapon");
	check(armoredDesc.find(armorItem->name().c_str()) != std::string::npos,
	      "ArmoredStatue description names the armor");
	check(armored->messageClass() != nullptr &&
	          std::strcmp(armored->messageClass()->name,
	                      kArmoredStatueName) == 0,
	      "ArmoredStatue message chain starts at ArmoredStatue");
	check(armored->messageClass()->superclass ==
	          armored->Statue::messageClass(),
	      "ArmoredStatue message chain links to Statue's");
}

// ---------------------------------------------------------------------------
// Fatal cases: each of these MUST abort (unported dependencies).
// ---------------------------------------------------------------------------

void caseWeaponProc() {
	openLevel();
	const auto statue = spd::makeRef<mobs::Statue>();
	statue->pos = 30;
	statue->HP = statue->HT = 15;
	statue->weapon_ = spd::makeRef<melee::WornShortsword>();
	TestEnemy enemy;
	enemy.pos = 31;
	enemy.HP = 10;
	enemy.HT = 10;
	statue->attackProc(&enemy, 5);
}

void caseArmorProc() {
	openLevel();
	const auto statue = spd::makeRef<mobs::ArmoredStatue>();
	statue->pos = 30;
	statue->HP = statue->HT = 30;
	statue->armor_ = spd::makeRef<armor::ClothArmor>();
	TestEnemy enemy;
	enemy.pos = 31;
	enemy.HP = 10;
	enemy.HT = 10;
	statue->defenseProc(&enemy, 5);
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"weapon-proc", caseWeaponProc},
	{"armor-proc", caseArmorProc},
};

// -- re-exec plumbing (the test_mob_fatal pattern) ---------------------------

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
	return std::string(buf, static_cast<size_t>(n));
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
		const bool died =
			rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-12s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testDefaults();
	testWeaponCombat();
	testCanAttack();
	testPassiveWakeup();
	testArmoredCombat();
	testBundleRoundTrip();
	testRegistry();
	testDeathDropSkippedWhenCorrupted();
	testDeathDropsGear();
	testDescriptions();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	if (g_failures != 0) return 1;

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	return runParent(exe);
}
