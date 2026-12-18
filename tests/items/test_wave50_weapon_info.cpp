// Tests for Wave 50 lane A: the weapon/armor damage, info, reach and
// enchantment proc-chance tails.
//
// WHAT THIS PINS
//  1. KindOfWeapon::damageRoll: a Hero owner goes through
//     Hero.heroDamageIntRange -- the clover Random.Float() draw first, then
//     NormalIntRange(min,max); any other owner draws NormalIntRange directly.
//  2. MeleeWeapon::damageRoll: the augment factor, plus the extra
//     heroDamageIntRange(0, STR-STRReq) draw only when the hero's STR exceeds
//     the requirement.
//  3. Hero::STR with a Ring of Might equipped (STR_FACTOR * soloBonus) feeding
//     the damage bonus.
//  4. Weapon::reachFactor: unarmed Hero reach is 1 (Brawler's stance keeps the
//     enchantment check), armed reach is RCH, Projecting adds
//     round(genericProcChanceMultiplier).
//  5. MeleeWeapon::info / Armor::info fragments: the too-heavy and excess-STR
//     suffixes with a Hero installed, and the known-level stat blocks.
//  6. Armor::speedFactor: the 1.2^encumbrance division for an over-STR hero.
//  7. Enchantment::genericProcChanceMultiplier: Ring of Arcana's ENCH_FACTOR,
//     Berserk's Enraged Catalyst, Smite's +3, ElementalStrike's consumed
//     boost and the Talent trackers at 4 points.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Berserk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/ElementalStrike.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Smite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfArcana.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfMight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Projecting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace heroes = actors::hero;
namespace items = spdn::items;
namespace armor_ns = items::armor;
namespace melee = items::weapon::melee;
namespace rings = items::rings;
namespace enchantments = items::weapon::enchantments;
namespace utils = spd::game::com::watabou::utils;
namespace weapon_ns = items::weapon;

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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got > want ? got - want : want - got;
	if (diff > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// The smallest concrete Char; the combat inputs the rolls read are fields.
class TestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.wave50.TestChar";
	}
	bool act() override { return false; }

	int32_t attackSkill(Char* target) override {
		(void)target;
		return 10;
	}
	int32_t defenseSkill(Char* enemy) override {
		(void)enemy;
		return 5;
	}
	int32_t damageRoll() override { return 5; }
	int32_t drRoll() override { return 0; }
};

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::quickslot.reset();
	utils::Random::resetGenerators();
}

void seedRandom(int64_t seed) {
	utils::Random::resetGenerators();
	utils::Random::pushGenerator(seed);
}

// Dungeon.heroChar() needs an explicit provider once a Hero object exists.
actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

void installHero(const spd::Ref<heroes::Hero>& hero) {
	spdn::Dungeon::hero = hero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
}

// ---------------------------------------------------------------------------
// 1-2. Damage rolls.
// ---------------------------------------------------------------------------

void testKindOfWeaponDamageRoll() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	const spd::Ref<melee::WornShortsword> w =
		spd::makeRef<melee::WornShortsword>();
	checkEq(w->min(), 1, "worn shortsword min at +0");
	checkEq(w->max(), 10, "worn shortsword max at +0");

	const int64_t seed = 4242;
	// Hero: the clover float is drawn first, then NormalIntRange.
	seedRandom(seed);
	utils::Random::Float();
	const int heroExpected =
		utils::Random::NormalIntRange(w->min(), w->max());
	seedRandom(seed);
	checkEq(w->KindOfWeapon::damageRoll(hero.get()), heroExpected,
	        "Hero damageRoll is heroDamageIntRange (clover draw first)");

	// Any other owner draws NormalIntRange directly.
	const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	seedRandom(seed);
	const int charExpected =
		utils::Random::NormalIntRange(w->min(), w->max());
	seedRandom(seed);
	checkEq(w->KindOfWeapon::damageRoll(ch.get()), charExpected,
	        "non-Hero damageRoll is NormalIntRange");
}

void testMeleeWeaponDamageRoll() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->STR_ = 12;
	const spd::Ref<melee::WornShortsword> w =
		spd::makeRef<melee::WornShortsword>();
	checkEq(w->STRReq(), 10, "worn shortsword STRReq at +0");

	const int64_t seed = 777;
	// Hero path: the weapon roll (float + range), then the STR bonus roll
	// (float + range(0, exStr)) with exStr = 12 - 10 = 2.
	seedRandom(seed);
	utils::Random::Float();
	int expected = utils::Random::NormalIntRange(w->min(), w->max());
	utils::Random::Float();
	expected += utils::Random::NormalIntRange(0, 2);
	seedRandom(seed);
	checkEq(w->damageRoll(hero.get()), expected,
	        "MeleeWeapon hero damageRoll adds heroDamageIntRange(0, exStr)");

	// STR == STRReq: no second draw at all.
	hero->STR_ = 10;
	seedRandom(seed);
	utils::Random::Float();
	const int noBonus =
		utils::Random::NormalIntRange(w->min(), w->max());
	seedRandom(seed);
	checkEq(w->damageRoll(hero.get()), noBonus,
	        "no STR bonus draw at STR == STRReq");
}

// ---------------------------------------------------------------------------
// 3. Ring of Might's STR feeds the hero damage roll.
// ---------------------------------------------------------------------------

void testStrengthRing() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->STR_ = 10;
	checkEq(hero->STR(), 10, "base STR");

	const spd::Ref<rings::RingOfMight> ring =
		spd::makeRef<rings::RingOfMight>();
	ring->level(4);  // soloBonus = 5, STR_FACTOR = 1
	hero->belongings.ring_ = ring;
	ring->activate(hero.get());
	checkEq(hero->STR(), 15, "a +4 Ring of Might adds 5 STR");

	const spd::Ref<melee::WornShortsword> w =
		spd::makeRef<melee::WornShortsword>();
	const int64_t seed = 99;
	seedRandom(seed);
	utils::Random::Float();
	int expected = utils::Random::NormalIntRange(w->min(), w->max());
	utils::Random::Float();
	expected += utils::Random::NormalIntRange(0, 5);  // exStr = 15 - 10
	seedRandom(seed);
	checkEq(w->damageRoll(hero.get()), expected,
	        "the ring's STR feeds the damage bonus");
}

// ---------------------------------------------------------------------------
// 4. Reach.
// ---------------------------------------------------------------------------

void testReachFactor() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	const spd::Ref<melee::WornShortsword> w =
		spd::makeRef<melee::WornShortsword>();
	w->RCH = 2;

	// No attacking weapon: the hero fights unarmed and innate reach is 1.
	checkEq(w->reachFactor(hero.get()), 1, "unarmed hero reach is 1");

	hero->belongings.weapon_ = w;
	checkEq(w->reachFactor(hero.get()), 2, "armed hero reach is RCH");
	checkEq(w->reachFactor(ch.get()), 2, "non-hero reach is RCH");

	// Projecting adds round(genericProcChanceMultiplier) = 1 with no sources.
	w->enchant(spd::makeRef<enchantments::Projecting>());
	checkEq(w->reachFactor(hero.get()), 3, "Projecting hero reach is RCH+1");
	checkEq(w->reachFactor(ch.get()), 3, "Projecting non-hero reach is RCH+1");
}

// ---------------------------------------------------------------------------
// 5. Info strings.
// ---------------------------------------------------------------------------

void testWeaponInfo() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->STR_ = 8;
	installHero(hero);
	const spd::Ref<melee::WornShortsword> w =
		spd::makeRef<melee::WornShortsword>();

	const spd::String unknown = w->info();
	check(unknown.contains(
	          "Typically this _tier-1_ melee weapon deals _1-10 damage_"),
	      "unknown-level info carries the tier stats");
	check(unknown.contains("Probably this weapon is too heavy for you."),
	      "the too-heavy suffix at STR 8");

	hero->STR_ = 10;
	w->levelKnown = true;
	const spd::String known = w->info();
	check(known.contains(
	          "This _tier-1_ melee weapon deals _1-10 damage_ and requires "
	          "_10 strength_"),
	      "known-level info carries the tier stats");
	check(!known.contains("Because of your excess strength"),
	      "no excess-STR suffix at STR == STRReq");

	hero->STR_ = 12;
	const spd::String excess = w->info();
	check(excess.contains(
	          "Because of your excess strength, you will deal _0-2 bonus "
	          "damage_"),
	      "the excess-STR suffix at STR 12");
}

void testArmorInfo() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->STR_ = 8;
	installHero(hero);
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();

	const spd::String unknown = armor->info();
	check(unknown.contains(
	          "Typically this _tier-1_ armor blocks _0-2 damage_ and requires "
	          "_10 strength_"),
	      "unknown-level armor info");
	check(unknown.contains("Probably this armor is too heavy for you."),
	      "armor's too-heavy suffix at STR 8");

	armor->level(2);
	armor->levelKnown = true;
	const spd::String known = armor->info();
	check(known.contains(
	          "This _tier-1_ armor blocks _2-4 damage_ and requires _9 "
	          "strength_"),
	      "known-level armor info");
	check(known.contains(
	          "Because of your inadequate strength wearing this armor will "
	          "decrease your ability to move, evade, and defend."),
	      "armor's too-heavy suffix at STR 8 vs STRReq 9");
}

// ---------------------------------------------------------------------------
// 6. Armor speed factor.
// ---------------------------------------------------------------------------

void testArmorSpeedFactor() {
	resetWorld();
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	checkNear(armor->speedFactor(*ch, 10.0f), 10.0f,
	          "non-hero speed is unchanged");

	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->STR_ = 10;
	checkNear(armor->speedFactor(*hero, 10.0f), 10.0f,
	          "no encumbrance at STR == STRReq");

	hero->STR_ = 8;  // aEnc = 2
	checkNear(armor->speedFactor(*hero, 10.0f),
	          static_cast<float>(10.0 / spd::Math::pow(1.2, 2.0)),
	          "speed is divided by 1.2^encumbrance");
}

// ---------------------------------------------------------------------------
// 7. The enchantment proc-chance multiplier.
// ---------------------------------------------------------------------------

void testProcChanceMultiplier() {
	using Ench = weapon_ns::Weapon::Enchantment;

	{
		resetWorld();
		const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
		checkNear(Ench::genericProcChanceMultiplier(*ch), 1.0f,
		          "no sources: the multiplier is 1");
	}

	{
		resetWorld();
		const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
		hero->HT = 100;
		hero->talents.add(spd::LinkedHashMap<heroes::Talent, int32_t>());
		hero->talents.get(0).put(heroes::Talent::ENRAGED_CATALYST, 4);
		const spd::Ref<buffs::Berserk> rage = spd::makeRef<buffs::Berserk>();
		rage->attachTo(*hero);
		rage->damage(400);  // power caps at 1
		// 1 + min(1, power) * 0.15 * 4 points = 1.6
		checkNear(Ench::genericProcChanceMultiplier(*hero), 1.6f,
		          "Berserk's Enraged Catalyst raises the multiplier");
	}

	{
		resetWorld();
		const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
		const spd::Ref<heroes::spells::Smite::SmiteTracker> tracker =
			spd::makeRef<heroes::spells::Smite::SmiteTracker>();
		tracker->attachTo(*hero);
		checkNear(Ench::genericProcChanceMultiplier(*hero), 4.0f,
		          "Smite's tracker adds 3");
	}

	{
		resetWorld();
		const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
		const spd::Ref<heroes::abilities::duelist::DirectedPowerTracker>
			tracker = spd::makeRef<
				heroes::abilities::duelist::DirectedPowerTracker>();
		tracker->attachTo(*hero);
		tracker->enchBoost = 0.5f;
		checkNear(Ench::genericProcChanceMultiplier(*hero), 1.5f,
		          "ElementalStrike's directed power adds its boost");
		check(hero->buff(
		          "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
		          "abilities.duelist.ElementalStrike$DirectedPowerTracker") ==
		          nullptr,
		      "the directed power tracker is consumed");
	}

	{
		resetWorld();
		const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
		hero->talents.add(spd::LinkedHashMap<heroes::Talent, int32_t>());
		hero->talents.get(0).put(heroes::Talent::SPIRIT_BLADES, 4);
		hero->talents.get(0).put(heroes::Talent::STRIKING_WAVE, 4);
		const spd::Ref<heroes::talent::SpiritBladesTracker> spirit =
			spd::makeRef<heroes::talent::SpiritBladesTracker>();
		spirit->attachTo(*hero);
		const spd::Ref<heroes::talent::StrikingWaveTracker> wave =
			spd::makeRef<heroes::talent::StrikingWaveTracker>();
		wave->attachTo(*hero);
		checkNear(Ench::genericProcChanceMultiplier(*hero), 1.3f,
		          "Spirit Blades +0.1 and Striking Wave +0.2 at 4 points");
	}

	{
		resetWorld();
		const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
		const spd::Ref<rings::RingOfArcana> ring =
			spd::makeRef<rings::RingOfArcana>();
		hero->belongings.ring_ = ring;
		ring->activate(hero.get());
		// A +0 ring's buffed bonus is 1: ENCH_FACTOR^1.
		checkNear(Ench::genericProcChanceMultiplier(*hero),
		          rings::RingOfArcana::ENCH_FACTOR,
		          "Ring of Arcana multiplies by ENCH_FACTOR per bonus");
	}
}

}  // namespace

int main() {
	testKindOfWeaponDamageRoll();
	testMeleeWeaponDamageRoll();
	testStrengthRing();
	testReachFactor();
	testWeaponInfo();
	testArmorInfo();
	testArmorSpeedFactor();
	testProcChanceMultiplier();

	if (g_failures == 0) {
		std::printf("test_wave50_weapon_info: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave50_weapon_info: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
