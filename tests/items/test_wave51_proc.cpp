// Wave 51 lane A: the weapon/armor proc-chance paths.
//
// WHAT THIS PINS
//  1. RunicBlade$RunicSlashTracker::boost is visible through RunicBlade.h:
//     Weapon$Enchantment::genericProcChanceMultiplier adds it to the
//     multiplier and then detaches the tracker (Java Weapon.java:555-558).
//  2. EnchantmentProc::enchantProcChanceMultiplier delegates to the real
//     genericProcChanceMultiplier instead of refusing.
//  3. Armor$Glyph::genericProcChanceMultiplier: the Aura of Protection source
//     (hero alignment + aura buff + distance <= 2) and its talent scaling.
//  4. Armor::evasionFactor's Hero branch: the 1.5^encumbrance division, the
//     Momentum lookup and the augment tail (plus the non-Hero path).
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Momentum.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/AuraOfProtection.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/RunicBlade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace heroes = actors::hero;
namespace spells = heroes::spells;
namespace items = spdn::items;
namespace armor_ns = items::armor;
namespace weapon_ns = items::weapon;
namespace melee = weapon_ns::melee;
namespace enchantments = weapon_ns::enchantments;
namespace levels = spdn::levels;
namespace utils = spd::game::com::watabou::utils;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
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

const char* const kRunicSlashTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"RunicBlade$RunicSlashTracker";

// The smallest concrete Char; the fields the proc paths read are public.
class TestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.wave51.TestChar";
	}
	bool act() override { return false; }
};

class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.wave51.TestLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int i = 0; i < w * h; ++i) {
			map[static_cast<size_t>(i)] = levels::Terrain::EMPTY;
		}
		buildFlagMaps();
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	utils::Random::resetGenerators();
}

spd::Ref<TestLevel> openLevel() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->open(8, 8);
	spdn::Dungeon::level = level;
	return level;
}

// ---------------------------------------------------------------------------
// 1. RunicSlashTracker::boost.
// ---------------------------------------------------------------------------

void testRunicBoost() {
	resetWorld();
	const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	const spd::Ref<melee::RunicBlade::RunicSlashTracker> tracker =
		spd::makeRef<melee::RunicBlade::RunicSlashTracker>();
	checkNear(tracker->boost, 2.0f, "RunicSlashTracker's default boost is 2");

	tracker->attachTo(*ch);
	tracker->boost = 5.5f;
	checkNear(weapon_ns::Weapon::Enchantment::genericProcChanceMultiplier(*ch),
	          6.5f, "the runic boost is added to the proc multiplier");
	check(ch->buff(kRunicSlashTracker) == nullptr,
	      "the runic tracker is consumed");
}

// ---------------------------------------------------------------------------
// 2. EnchantmentProc delegation.
// ---------------------------------------------------------------------------

void testEnchantmentProcDelegation() {
	resetWorld();
	const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	checkNear(enchantments::enchantProcChanceMultiplier(*ch), 1.0f,
	          "no sources: the multiplier is 1");

	const spd::Ref<TestChar> boosted = spd::makeRef<TestChar>();
	const spd::Ref<melee::RunicBlade::RunicSlashTracker> tracker =
		spd::makeRef<melee::RunicBlade::RunicSlashTracker>();
	tracker->attachTo(*boosted);
	tracker->boost = 3.0f;
	checkNear(enchantments::enchantProcChanceMultiplier(*boosted), 4.0f,
	          "enchantProcChanceMultiplier delegates to the real multiplier");
	check(boosted->buff(kRunicSlashTracker) == nullptr,
	      "the delegated call consumes the tracker too");
}

// ---------------------------------------------------------------------------
// 3. Armor::Glyph::genericProcChanceMultiplier.
// ---------------------------------------------------------------------------

void testGlyphProcChanceMultiplier() {
	resetWorld();
	openLevel();
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	spdn::Dungeon::hero = hero;
	const spd::Ref<TestChar> defender = spd::makeRef<TestChar>();
	defender->alignment = actors::Char::Alignment::ALLY;
	defender->pos = 9;
	hero->pos = 10;

	checkNear(armor_ns::Armor::Glyph::genericProcChanceMultiplier(*defender),
	          1.0f, "no aura: the glyph multiplier is 1");

	const spd::Ref<spells::AuraOfProtection::AuraBuff> aura =
		spd::makeRef<spells::AuraOfProtection::AuraBuff>();
	aura->attachTo(*hero);
	checkNear(armor_ns::Armor::Glyph::genericProcChanceMultiplier(*defender),
	          1.25f, "the aura adds 0.25 with no talent points");

	hero->talents.add(spd::LinkedHashMap<heroes::Talent, int32_t>());
	hero->talents.get(0).put(heroes::Talent::AURA_OF_PROTECTION, 2);
	checkNear(armor_ns::Armor::Glyph::genericProcChanceMultiplier(*defender),
	          1.75f, "each Aura of Protection talent point adds 0.25");

	defender->pos = 40;
	checkNear(armor_ns::Armor::Glyph::genericProcChanceMultiplier(*defender),
	          1.0f, "beyond 2 tiles the aura does not apply");
}

// ---------------------------------------------------------------------------
// 4. Armor::evasionFactor's Hero branch.
// ---------------------------------------------------------------------------

void testHeroEvasionFactor() {
	resetWorld();
	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();

	const int req = armor->STRReq();
	hero->STR_ = req;
	checkNear(armor->evasionFactor(*hero, 10.0f), 10.0f,
	          "no encumbrance at STR == STRReq");

	hero->STR_ = req - 2;
	const float expected = static_cast<float>(
		10.0 / spd::Math::pow(1.5, 2.0));
	checkNear(armor->evasionFactor(*hero, 10.0f), expected,
	          "evasion is divided by 1.5^encumbrance");

	const spd::Ref<buffs::Momentum> momentum = spd::makeRef<buffs::Momentum>();
	momentum->attachTo(*hero);
	checkNear(armor->evasionFactor(*hero, 10.0f), expected,
	          "a fresh Momentum adds evasionBonus(0)");

	armor->augment = armor_ns::Armor::Augment::EVASION;
	checkNear(armor->evasionFactor(*hero, 10.0f), expected + 4.0f,
	          "the EVASION augment adds round((2+0)*2)");

	const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	checkNear(armor->evasionFactor(*ch, 10.0f), 14.0f,
	          "a non-Hero keeps evasion and gets the augment");
}

}  // namespace

int main() {
	testRunicBoost();
	testEnchantmentProcDelegation();
	testGlyphProcChanceMultiplier();
	testHeroEvasionFactor();

	if (g_failures == 0) {
		std::printf("test_wave51_proc: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave51_proc: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
