// Unit tests for HeroClass::initHero/initCommon and the six class helpers
// (src/game/.../actors/hero/HeroClass.{h,cpp}).
//
// WHAT THIS PINS:
//  1. The shared block: ClothArmor equipped and identified, Food/VelvetPouch/
//     Waterskin collected into the Backpack, the VelvetPouch limited drop, the
//     ScrollOfIdentify class identification and four talent tiers.
//  2. Each class's equipped weapon/artifact and the exact Backpack order after
//     Item::collect's Generator.Category sort (stable, like Java).
//  3. The Warrior's BrokenSeal affixed to the ClothArmor.
//  4. The Mage's MagesStaff imbued with a WandOfMagicMissile.
//  5. The starting quickslot layout with quickslotWaterskin both true and
//     false (the Waterskin goes to the first empty slot only when enabled).
//  6. The starting potion/scroll classes become known (the class-level
//     identification tables).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/BrokenSeal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Waterskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/CloakOfShadows.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/VelvetPouch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfPurity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfInvisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLiquidFlame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfMindVision.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfStrength.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfLullaby.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMagicMapping.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMirrorImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRemoveCurse.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfUpgrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Rapier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/generated_melee_weapons.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingKnife.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingSpike.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingStone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace hero_ns = spdn::actors::hero;
namespace items_ns = spdn::items;
namespace messages = spdn::messages;

// JVM binary names (the port's -fno-rtti identity).
const char* const kClothArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.ClothArmor";
const char* const kFood =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Food";
const char* const kVelvetPouch =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.VelvetPouch";
const char* const kWaterskin =
	"com.shatteredpixel.shatteredpixeldungeon.items.Waterskin";
const char* const kWornShortsword =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.WornShortsword";
const char* const kMagesStaff =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MagesStaff";
const char* const kDagger =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger";
const char* const kGloves =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Gloves";
const char* const kRapier =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Rapier";
const char* const kCudgel =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Cudgel";
const char* const kSpiritBow =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow";
const char* const kThrowingStone =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.ThrowingStone";
const char* const kThrowingKnife =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.ThrowingKnife";
const char* const kThrowingSpike =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.ThrowingSpike";
const char* const kBrokenSeal =
	"com.shatteredpixel.shatteredpixeldungeon.items.BrokenSeal";
const char* const kCloakOfShadows =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.CloakOfShadows";
const char* const kHolyTome =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HolyTome";
const char* const kWandOfMagicMissile =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfMagicMissile";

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

// Dungeon::heroChar() reads Dungeon.hero as a Char. This Hero IS a Char, so
// the provider simply hands back the one the fixture installed.
spdn::actors::Char* heroProvider() {
	return spdn::Dungeon::hero.get();
}

// A blank world with one live hero installed in Dungeon.hero, exactly like
// tests/items/test_cloak_of_shadows.cpp. The Hero is Ref-owned because
// Item/Buff attach needs a shared target.
struct World {
	spd::Ref<hero_ns::Hero> hero;

	World() {
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::quickslot.reset();
		spdn::Dungeon::LimitedDrops::reset();
		spdn::actors::Actor::clear();
		hero = spd::makeRef<hero_ns::Hero>();
		spdn::Dungeon::hero = hero;
		spdn::Dungeon::setHeroCharProvider(&heroProvider);
	}
	~World() {
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::quickslot.reset();
		spdn::Dungeon::LimitedDrops::reset();
		spdn::actors::Actor::clear();
	}
};

spd::Ref<items_ns::Item> findInBackpack(hero_ns::Hero& hero,
                                       const char* name) {
	for (const spd::Ref<items_ns::Item>& item :
	     hero.belongings.backpack.items) {
		if (item->isInstanceOf(name)) return item;
	}
	return nullptr;
}

void checkBackpackOrder(hero_ns::Hero& hero,
                        std::initializer_list<const char*> names,
                        const char* what) {
	const int32_t want = static_cast<int32_t>(names.size());
	const int32_t failuresBefore = g_failures;
	checkEq(hero.belongings.backpack.items.size(), want, what);
	int32_t i = 0;
	for (const char* name : names) {
		if (i < hero.belongings.backpack.items.size()) {
			check(hero.belongings.backpack.items.get(i)->isInstanceOf(name),
			      what);
		}
		++i;
	}
	if (g_failures != failuresBefore) {
		std::fprintf(stderr, "  actual backpack:");
		for (const spd::Ref<items_ns::Item>& item :
		     hero.belongings.backpack.items) {
			std::fprintf(stderr, " %s", item->javaClassName());
		}
		std::fprintf(stderr, "\n");
	}
}

void checkEquippedWeapon(hero_ns::Hero& hero, const char* name,
                        const char* what) {
	check(hero.belongings.weapon_ != nullptr, what);
	if (hero.belongings.weapon_ != nullptr) {
		check(hero.belongings.weapon_->isInstanceOf(name), what);
	}
}

void checkEquippedArtifact(hero_ns::Hero& hero, const char* name,
                           const char* what) {
	check(hero.belongings.artifact_ != nullptr, what);
	if (hero.belongings.artifact_ != nullptr) {
		check(hero.belongings.artifact_->isInstanceOf(name), what);
	}
}

void checkSlot(int32_t slot, const spd::Ref<items_ns::Item>& want,
               const char* what) {
	check(spdn::Dungeon::quickslot.getItem(slot) == want, what);
}

bool hasSlottedWaterskin() {
	for (int32_t s = 0; s < spdn::QuickSlot::SIZE; ++s) {
		const spd::Ref<items_ns::Item> item =
			spdn::Dungeon::quickslot.getItem(s);
		if (item != nullptr && item->isInstanceOf(kWaterskin)) return true;
	}
	return false;
}

// A fresh instance reports the class-level identification table's state.
template <class T>
void checkKnown(const char* what) {
	const spd::Ref<T> item = spd::makeRef<T>();
	check(item->isKnown(), what);
}

void checkCommon(hero_ns::Hero& hero, hero_ns::HeroClass cls) {
	check(hero.heroClass == cls, "hero.heroClass set");
	checkEq(hero.talents.size(), hero_ns::talent::MAX_TALENT_TIERS,
	        "four talent tiers initialized");
	check(hero.belongings.armor_ != nullptr, "ClothArmor equipped");
	if (hero.belongings.armor_ != nullptr) {
		check(hero.belongings.armor_->isInstanceOf(kClothArmor),
		      "equipped armor is ClothArmor");
	}
	check(findInBackpack(hero, kFood) != nullptr, "Food in backpack");
	check(findInBackpack(hero, kVelvetPouch) != nullptr,
	      "VelvetPouch in backpack");
	check(findInBackpack(hero, kWaterskin) != nullptr,
	      "Waterskin in backpack");
	check(spdn::Dungeon::LimitedDrops::VELVET_POUCH.dropped(),
	      "VelvetPouch limited drop consumed");
	checkKnown<items_ns::scrolls::ScrollOfIdentify>(
		"ScrollOfIdentify class known");
}

// ---------------------------------------------------------------------------
// WARRIOR
// ---------------------------------------------------------------------------
void testWarrior() {
	{
		World w;
		spdn::SPDSettings::quickslotWaterskin(true);
		hero_ns::initHero(hero_ns::HeroClass::WARRIOR, *w.hero);
		hero_ns::Hero& h = *w.hero;

		checkCommon(h, hero_ns::HeroClass::WARRIOR);
		checkEquippedWeapon(h, kWornShortsword, "Warrior wields WornShortsword");
		checkBackpackOrder(
			h, {kThrowingStone, kFood, kWaterskin, kVelvetPouch},
			"Warrior backpack order");

		check(h.belongings.armor_->seal != nullptr,
		      "Warrior ClothArmor carries a seal");
		if (h.belongings.armor_->seal != nullptr) {
			check(h.belongings.armor_->seal->isInstanceOf(kBrokenSeal),
			      "Warrior seal is BrokenSeal");
		}

		const spd::Ref<items_ns::Item> stones =
			findInBackpack(h, kThrowingStone);
		const spd::Ref<items_ns::Item> waterskin =
			findInBackpack(h, kWaterskin);
		checkSlot(0, stones, "Warrior slot 0 = ThrowingStone");
		checkSlot(1, waterskin, "Warrior slot 1 = Waterskin");
		checkSlot(2, nullptr, "Warrior slot 2 empty");

		checkKnown<items_ns::potions::PotionOfHealing>(
			"PotionOfHealing class known");
		checkKnown<items_ns::scrolls::ScrollOfRage>(
			"ScrollOfRage class known");
	}
	{
		World w;
		spdn::SPDSettings::quickslotWaterskin(false);
		w.hero->heroClass = hero_ns::HeroClass::WARRIOR;
		hero_ns::initHero(*w.hero);
		hero_ns::Hero& h = *w.hero;

		checkCommon(h, hero_ns::HeroClass::WARRIOR);
		checkBackpackOrder(
			h, {kThrowingStone, kFood, kWaterskin, kVelvetPouch},
			"Warrior backpack order (no waterskin quickslot)");
		checkSlot(0, findInBackpack(h, kThrowingStone),
		          "Warrior slot 0 = ThrowingStone (no waterskin)");
		checkSlot(1, nullptr, "Warrior slot 1 empty (no waterskin)");
		check(!hasSlottedWaterskin(), "Warrior waterskin not slotted");
	}
	spdn::SPDSettings::quickslotWaterskin(true);
}

// ---------------------------------------------------------------------------
// MAGE
// ---------------------------------------------------------------------------
void testMage() {
	{
		World w;
		spdn::SPDSettings::quickslotWaterskin(true);
		hero_ns::initHero(hero_ns::HeroClass::MAGE, *w.hero);
		hero_ns::Hero& h = *w.hero;

		checkCommon(h, hero_ns::HeroClass::MAGE);
		checkEquippedWeapon(h, kMagesStaff, "Mage wields MagesStaff");
		checkBackpackOrder(h, {kFood, kWaterskin, kVelvetPouch},
		                   "Mage backpack order");

		const spd::Ref<items_ns::Item> staff = h.belongings.weapon_;
		const messages::MessageClass* const wandClass =
			static_cast<items_ns::weapon::melee::MagesStaff*>(staff.get())
				->wandClass();
		check(wandClass != nullptr, "MagesStaff has an imbued wand");
		if (wandClass != nullptr) {
			check(std::strcmp(wandClass->name, kWandOfMagicMissile) == 0,
			      "MagesStaff imbued with WandOfMagicMissile");
		}

		checkSlot(0, staff, "Mage slot 0 = MagesStaff");
		checkSlot(1, findInBackpack(h, kWaterskin), "Mage slot 1 = Waterskin");
		checkSlot(2, nullptr, "Mage slot 2 empty");

		checkKnown<items_ns::scrolls::ScrollOfUpgrade>(
			"ScrollOfUpgrade class known");
		checkKnown<items_ns::potions::PotionOfLiquidFlame>(
			"PotionOfLiquidFlame class known");
	}
	{
		World w;
		spdn::SPDSettings::quickslotWaterskin(false);
		w.hero->heroClass = hero_ns::HeroClass::MAGE;
		hero_ns::initHero(*w.hero);
		hero_ns::Hero& h = *w.hero;

		checkCommon(h, hero_ns::HeroClass::MAGE);
		checkSlot(0, h.belongings.weapon_,
		          "Mage slot 0 = MagesStaff (no waterskin)");
		checkSlot(1, nullptr, "Mage slot 1 empty (no waterskin)");
		check(!hasSlottedWaterskin(), "Mage waterskin not slotted");
	}
	spdn::SPDSettings::quickslotWaterskin(true);
}

// ---------------------------------------------------------------------------
// ROGUE
// ---------------------------------------------------------------------------
void testRogue() {
	{
		World w;
		spdn::SPDSettings::quickslotWaterskin(true);
		hero_ns::initHero(hero_ns::HeroClass::ROGUE, *w.hero);
		hero_ns::Hero& h = *w.hero;

		checkCommon(h, hero_ns::HeroClass::ROGUE);
		checkEquippedWeapon(h, kDagger, "Rogue wields Dagger");
		checkEquippedArtifact(h, kCloakOfShadows,
		                      "Rogue wears CloakOfShadows");
		checkBackpackOrder(h, {kThrowingKnife, kFood, kWaterskin, kVelvetPouch},
		                   "Rogue backpack order");

		checkSlot(0, h.belongings.artifact_, "Rogue slot 0 = CloakOfShadows");
		checkSlot(1, findInBackpack(h, kThrowingKnife),
		          "Rogue slot 1 = ThrowingKnife");
		checkSlot(2, findInBackpack(h, kWaterskin),
		          "Rogue slot 2 = Waterskin");

		checkKnown<items_ns::scrolls::ScrollOfMagicMapping>(
			"ScrollOfMagicMapping class known");
		checkKnown<items_ns::potions::PotionOfInvisibility>(
			"PotionOfInvisibility class known");
	}
	{
		World w;
		spdn::SPDSettings::quickslotWaterskin(false);
		w.hero->heroClass = hero_ns::HeroClass::ROGUE;
		hero_ns::initHero(*w.hero);
		hero_ns::Hero& h = *w.hero;

		checkCommon(h, hero_ns::HeroClass::ROGUE);
		checkSlot(0, h.belongings.artifact_,
		          "Rogue slot 0 = CloakOfShadows (no waterskin)");
		checkSlot(1, findInBackpack(h, kThrowingKnife),
		          "Rogue slot 1 = ThrowingKnife (no waterskin)");
		checkSlot(2, nullptr, "Rogue slot 2 empty (no waterskin)");
		check(!hasSlottedWaterskin(), "Rogue waterskin not slotted");
	}
	spdn::SPDSettings::quickslotWaterskin(true);
}

// ---------------------------------------------------------------------------
// HUNTRESS
// ---------------------------------------------------------------------------
void testHuntress() {
	{
		World w;
		spdn::SPDSettings::quickslotWaterskin(true);
		hero_ns::initHero(hero_ns::HeroClass::HUNTRESS, *w.hero);
		hero_ns::Hero& h = *w.hero;

		checkCommon(h, hero_ns::HeroClass::HUNTRESS);
		checkEquippedWeapon(h, kGloves, "Huntress wields Gloves");
		// SpiritBow is a Weapon, not a MeleeWeapon/MissileWeapon, and its
		// sprite id is an unported asset (image 0 here): it ties with the
		// bag/waterskin order and the stable sort keeps insertion order.
		checkBackpackOrder(h, {kFood, kWaterskin, kVelvetPouch, kSpiritBow},
		                   "Huntress backpack order");

		checkSlot(0, findInBackpack(h, kSpiritBow),
		          "Huntress slot 0 = SpiritBow");
		checkSlot(1, findInBackpack(h, kWaterskin),
		          "Huntress slot 1 = Waterskin");

		checkKnown<items_ns::potions::PotionOfMindVision>(
			"PotionOfMindVision class known");
		checkKnown<items_ns::scrolls::ScrollOfLullaby>(
			"ScrollOfLullaby class known");
	}
	{
		World w;
		spdn::SPDSettings::quickslotWaterskin(false);
		w.hero->heroClass = hero_ns::HeroClass::HUNTRESS;
		hero_ns::initHero(*w.hero);
		hero_ns::Hero& h = *w.hero;

		checkCommon(h, hero_ns::HeroClass::HUNTRESS);
		checkSlot(0, findInBackpack(h, kSpiritBow),
		          "Huntress slot 0 = SpiritBow (no waterskin)");
		checkSlot(1, nullptr, "Huntress slot 1 empty (no waterskin)");
		check(!hasSlottedWaterskin(), "Huntress waterskin not slotted");
	}
	spdn::SPDSettings::quickslotWaterskin(true);
}

// ---------------------------------------------------------------------------
// DUELIST
// ---------------------------------------------------------------------------
void testDuelist() {
	{
		World w;
		spdn::SPDSettings::quickslotWaterskin(true);
		hero_ns::initHero(hero_ns::HeroClass::DUELIST, *w.hero);
		hero_ns::Hero& h = *w.hero;

		checkCommon(h, hero_ns::HeroClass::DUELIST);
		checkEquippedWeapon(h, kRapier, "Duelist wields Rapier");
		checkBackpackOrder(h, {kThrowingSpike, kFood, kWaterskin, kVelvetPouch},
		                   "Duelist backpack order");

		const spd::Ref<items_ns::Item> spikes =
			findInBackpack(h, kThrowingSpike);
		check(spikes != nullptr, "Duelist has ThrowingSpike");
		if (spikes != nullptr) {
			checkEq(spikes->quantity(), 2, "Duelist ThrowingSpike quantity 2");
		}

		checkSlot(0, h.belongings.weapon_, "Duelist slot 0 = Rapier");
		checkSlot(1, spikes, "Duelist slot 1 = ThrowingSpike");
		checkSlot(2, findInBackpack(h, kWaterskin),
		          "Duelist slot 2 = Waterskin");

		checkKnown<items_ns::potions::PotionOfStrength>(
			"PotionOfStrength class known");
		checkKnown<items_ns::scrolls::ScrollOfMirrorImage>(
			"ScrollOfMirrorImage class known");
	}
	{
		World w;
		spdn::SPDSettings::quickslotWaterskin(false);
		w.hero->heroClass = hero_ns::HeroClass::DUELIST;
		hero_ns::initHero(*w.hero);
		hero_ns::Hero& h = *w.hero;

		checkCommon(h, hero_ns::HeroClass::DUELIST);
		checkSlot(0, h.belongings.weapon_,
		          "Duelist slot 0 = Rapier (no waterskin)");
		checkSlot(1, findInBackpack(h, kThrowingSpike),
		          "Duelist slot 1 = ThrowingSpike (no waterskin)");
		checkSlot(2, nullptr, "Duelist slot 2 empty (no waterskin)");
		check(!hasSlottedWaterskin(), "Duelist waterskin not slotted");
	}
	spdn::SPDSettings::quickslotWaterskin(true);
}

// ---------------------------------------------------------------------------
// CLERIC
// ---------------------------------------------------------------------------
void testCleric() {
	{
		World w;
		spdn::SPDSettings::quickslotWaterskin(true);
		hero_ns::initHero(hero_ns::HeroClass::CLERIC, *w.hero);
		hero_ns::Hero& h = *w.hero;

		checkCommon(h, hero_ns::HeroClass::CLERIC);
		checkEquippedWeapon(h, kCudgel, "Cleric wields Cudgel");
		checkEquippedArtifact(h, kHolyTome, "Cleric carries HolyTome");
		checkBackpackOrder(h, {kFood, kWaterskin, kVelvetPouch},
		                   "Cleric backpack order");

		checkSlot(0, h.belongings.artifact_, "Cleric slot 0 = HolyTome");
		checkSlot(1, findInBackpack(h, kWaterskin),
		          "Cleric slot 1 = Waterskin");

		checkKnown<items_ns::potions::PotionOfPurity>(
			"PotionOfPurity class known");
		checkKnown<items_ns::scrolls::ScrollOfRemoveCurse>(
			"ScrollOfRemoveCurse class known");
	}
	{
		World w;
		spdn::SPDSettings::quickslotWaterskin(false);
		w.hero->heroClass = hero_ns::HeroClass::CLERIC;
		hero_ns::initHero(*w.hero);
		hero_ns::Hero& h = *w.hero;

		checkCommon(h, hero_ns::HeroClass::CLERIC);
		checkSlot(0, h.belongings.artifact_,
		          "Cleric slot 0 = HolyTome (no waterskin)");
		checkSlot(1, nullptr, "Cleric slot 1 empty (no waterskin)");
		check(!hasSlottedWaterskin(), "Cleric waterskin not slotted");
	}
	spdn::SPDSettings::quickslotWaterskin(true);
}

// The enum-name table and the initHero switch cover every constant.
void testAllClassesCovered() {
	for (int32_t i = 0; i < hero_ns::HERO_CLASS_COUNT; ++i) {
		const hero_ns::HeroClass c = static_cast<hero_ns::HeroClass>(i);
		check(std::strcmp(hero_ns::heroClassName(c),
		                  hero_ns::HERO_CLASS_NAMES[i]) == 0,
		      "HeroClass name table");
	}
}

}  // namespace

int main() {
	testAllClassesCovered();
	testWarrior();
	testMage();
	testRogue();
	testHuntress();
	testDuelist();
	testCleric();

	if (g_failures == 0) {
		std::printf("test_hero_class_init: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_hero_class_init: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
