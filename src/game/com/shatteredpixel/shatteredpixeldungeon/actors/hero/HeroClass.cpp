// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// HeroClass (SPN v4.0.3), HEADLESS CORE. See HeroClass.h.

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/AscendedForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/PowerOfMany.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/Trinity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/Challenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/ElementalStrike.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/Feint.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/huntress/NaturesPower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/huntress/SpectralBlades.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/huntress/SpiritHawk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/mage/ElementalBlast.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/mage/WarpBeacon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/mage/WildMagic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/rogue/DeathMark.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/rogue/ShadowClone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/rogue/SmokeBomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/warrior/Endure.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/warrior/HeroicLeap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/warrior/Shockwave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/BrokenSeal.h"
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

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {

// Java: the enum constants' name(), declaration order (:87-92).
const char* const HERO_CLASS_NAMES[HERO_CLASS_COUNT] = {
	"WARRIOR", "MAGE", "ROGUE", "HUNTRESS", "DUELIST", "CLERIC",
};

const char* heroClassName(HeroClass c) {
	const int32_t i = static_cast<int32_t>(c);
	if (i < 0 || i >= HERO_CLASS_COUNT) {
		spd::throwJavaException("IllegalArgumentException",
		                        "HeroClass ordinal %d is out of range", i);
	}
	return HERO_CLASS_NAMES[i];
}

HeroClass heroClassValueOf(const char* name) {
	if (name != nullptr) {
		for (int32_t i = 0; i < HERO_CLASS_COUNT; ++i) {
			if (std::strcmp(name, HERO_CLASS_NAMES[i]) == 0) {
				return static_cast<HeroClass>(i);
			}
		}
	}
	return HeroClass::WARRIOR;
}

std::array<HeroSubClass, 2> subClasses(HeroClass c) {
	// Java (:87-92): the enum constructor arguments, verbatim.
	switch (c) {
	case HeroClass::WARRIOR:
		return {HeroSubClass::BERSERKER, HeroSubClass::GLADIATOR};
	case HeroClass::MAGE:
		return {HeroSubClass::BATTLEMAGE, HeroSubClass::WARLOCK};
	case HeroClass::ROGUE:
		return {HeroSubClass::ASSASSIN, HeroSubClass::FREERUNNER};
	case HeroClass::HUNTRESS:
		return {HeroSubClass::SNIPER, HeroSubClass::WARDEN};
	case HeroClass::DUELIST:
		return {HeroSubClass::CHAMPION, HeroSubClass::MONK};
	case HeroClass::CLERIC:
		return {HeroSubClass::PRIEST, HeroSubClass::PALADIN};
	}
	spd::throwJavaException("IllegalArgumentException",
	                        "HeroClass ordinal %d is out of range",
	                        static_cast<int32_t>(c));
}

// Java (:279-294): the three armor abilities each class can choose from, in
// Java's declaration order.
std::array<spd::Ref<abilities::ArmorAbility>, 3> armorAbilities(HeroClass c) {
	switch (c) {
	case HeroClass::WARRIOR:
		return {spd::makeRef<abilities::warrior::HeroicLeap>(),
		        spd::makeRef<abilities::warrior::Shockwave>(),
		        spd::makeRef<abilities::warrior::Endure>()};
	case HeroClass::MAGE:
		return {spd::makeRef<abilities::mage::ElementalBlast>(),
		        spd::makeRef<abilities::mage::WildMagic>(),
		        spd::makeRef<abilities::mage::WarpBeacon>()};
	case HeroClass::ROGUE:
		return {spd::makeRef<abilities::rogue::SmokeBomb>(),
		        spd::makeRef<abilities::rogue::DeathMark>(),
		        spd::makeRef<abilities::rogue::ShadowClone>()};
	case HeroClass::HUNTRESS:
		return {spd::makeRef<abilities::huntress::SpectralBlades>(),
		        spd::makeRef<abilities::huntress::NaturesPower>(),
		        spd::makeRef<abilities::huntress::SpiritHawk>()};
	case HeroClass::DUELIST:
		return {spd::makeRef<abilities::duelist::Challenge>(),
		        spd::makeRef<abilities::duelist::ElementalStrike>(),
		        spd::makeRef<abilities::duelist::Feint>()};
	case HeroClass::CLERIC:
		return {spd::makeRef<abilities::cleric::AscendedForm>(),
		        spd::makeRef<abilities::cleric::Trinity>(),
		        spd::makeRef<abilities::cleric::PowerOfMany>()};
	}
	spd::throwJavaException("IllegalArgumentException",
	                        "HeroClass ordinal %d is out of range",
	                        static_cast<int32_t>(c));
}

// Java: HeroClass's superclass is java.lang.Enum, which has no messages; the
// chain ends here (null superclass == Object).
const messages::MessageClass* heroClassMessageClass() {
	static const messages::MessageClass kHeroClass = {
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.HeroClass",
		nullptr};
	return &kHeroClass;
}

spd::String heroClassTitle(HeroClass c) {
	// Java: Messages.get(HeroClass.class, name()) (:264).
	return messages::Messages::get(heroClassMessageClass(), heroClassName(c));
}

spd::String heroClassDesc(HeroClass c) {
	// Java: Messages.get(HeroClass.class, name()+"_desc") (:268).
	return messages::Messages::get(
		heroClassMessageClass(),
		spd::String(heroClassName(c)) + "_desc");
}

spd::String heroClassShortDesc(HeroClass c) {
	// Java: Messages.get(HeroClass.class, name()+"_desc_short") (:272).
	return messages::Messages::get(
		heroClassMessageClass(),
		spd::String(heroClassName(c)) + "_desc_short");
}

// ---------------------------------------------------------------------------
// Starting loadout (HeroClass.java:100-261).
// ---------------------------------------------------------------------------

// Every identify() below is identify(false). Java's no-arg identify() does the
// Hero/Catalog/Statistics discovery bookkeeping when a hero is alive, and those
// classes are unported (Item.cpp); the item state (levelKnown/cursedKnown) and
// the Potion/Scroll class-level tables are identical either way.

namespace {

// Java's `item.collect()` resolves Dungeon.hero.belongings.backpack
// (Item.java:282-284). initHero already holds the hero being initialized, and
// in every game flow that hero IS Dungeon.hero, so the port collects into the
// passed hero's backpack and keeps working in a unit test that has not
// installed Dungeon.hero.
void collectInto(Hero& hero, const spd::Ref<items::Item>& item) {
	item->collect(&hero.belongings.backpack);
}

}  // namespace

// Java: public void initHero(Hero hero) (:100-154). The receiver is the
// hero's own class, exactly like Java's `this`.
void initHero(Hero& hero) {
	initHero(hero.heroClass, hero);
}

void initHero(HeroClass c, Hero& hero) {
	hero.heroClass = c;
	talent::initClassTalents(hero);

	const spd::Ref<items::Waterskin> waterskin = initCommon(hero);

	switch (c) {
	case HeroClass::WARRIOR:
		initWarrior(hero);
		break;
	case HeroClass::MAGE:
		initMage(hero);
		break;
	case HeroClass::ROGUE:
		initRogue(hero);
		break;
	case HeroClass::HUNTRESS:
		initHuntress(hero);
		break;
	case HeroClass::DUELIST:
		initDuelist(hero);
		break;
	case HeroClass::CLERIC:
		initCleric(hero);
		break;
	}

	if (SPDSettings::quickslotWaterskin()) {
		for (int32_t s = 0; s < QuickSlot::SIZE; ++s) {
			if (Dungeon::quickslot.getItem(s) == nullptr) {
				Dungeon::quickslot.setSlot(s, waterskin);
				break;
			}
		}
	}
}

// Java (:102-117): the block every class shares. The Java method keeps the
// Waterskin local for initHero's quickslot step; the port returns it.
spd::Ref<items::Waterskin> initCommon(Hero& hero) {
	// Java: Item i = new ClothArmor().identify();
	// identify(false): the fully ported part; the by-hero branch's
	// Catalog/Statistics bookkeeping is unported (Item.cpp).
	const spd::Ref<items::armor::ClothArmor> armor =
		spd::makeRef<items::armor::ClothArmor>();
	armor->identify(false);
	// Java: if (!Challenges.isItemBlocked(i)) hero.belongings.armor = ...
	// ClothArmor is not a Dewdrop, so the caller-supplied test is false.
	if (!Challenges::isItemBlocked(false)) {
		hero.belongings.armor_ = armor;
	}

	const spd::Ref<items::food::Food> food =
		spd::makeRef<items::food::Food>();
	if (!Challenges::isItemBlocked(false)) {
		collectInto(hero, food);
	}

	collectInto(hero, spd::makeRef<items::bags::VelvetPouch>());
	Dungeon::LimitedDrops::VELVET_POUCH.drop();

	const spd::Ref<items::Waterskin> waterskin =
		spd::makeRef<items::Waterskin>();
	collectInto(hero, waterskin);

	spd::makeRef<items::scrolls::ScrollOfIdentify>()->identify(false);

	return waterskin;
}

// Java (:174-188).
void initWarrior(Hero& hero) {
	hero.belongings.weapon_ = spd::makeRef<items::weapon::melee::WornShortsword>();
	hero.belongings.weapon_->identify(false);

	const spd::Ref<items::weapon::missiles::ThrowingStone> stones =
		spd::makeRef<items::weapon::missiles::ThrowingStone>();
	stones->identify(false);
	collectInto(hero, stones);

	Dungeon::quickslot.setSlot(0, stones);

	if (hero.belongings.armor_ != nullptr) {
		hero.belongings.armor_->affixSeal(spd::makeRef<items::BrokenSeal>());
		// Java: Catalog.setSeen(BrokenSeal.class) -- the seal is not added to
		// the inventory, only to the catalog.
		journal::Catalog::setSeen(
			spd::findClass("com.shatteredpixel.shatteredpixeldungeon.items."
			               "BrokenSeal"));
	}

	spd::makeRef<items::potions::PotionOfHealing>()->identify(false);
	spd::makeRef<items::scrolls::ScrollOfRage>()->identify(false);
}

// Java (:190-202).
void initMage(Hero& hero) {
	const spd::Ref<items::weapon::melee::MagesStaff> staff =
		spd::makeRef<items::weapon::melee::MagesStaff>(
			spd::makeRef<items::wands::WandOfMagicMissile>());

	hero.belongings.weapon_ = staff;
	hero.belongings.weapon_->identify(false);
	hero.belongings.weapon_->activate(&hero);

	Dungeon::quickslot.setSlot(0, staff);

	spd::makeRef<items::scrolls::ScrollOfUpgrade>()->identify(false);
	spd::makeRef<items::potions::PotionOfLiquidFlame>()->identify(false);
}

// Java (:204-219).
void initRogue(Hero& hero) {
	hero.belongings.weapon_ = spd::makeRef<items::weapon::melee::Dagger>();
	hero.belongings.weapon_->identify(false);

	const spd::Ref<items::artifacts::CloakOfShadows> cloak =
		spd::makeRef<items::artifacts::CloakOfShadows>();
	hero.belongings.artifact_ = cloak;
	hero.belongings.artifact_->identify(false);
	hero.belongings.artifact_->activate(&hero);

	const spd::Ref<items::weapon::missiles::ThrowingKnife> knives =
		spd::makeRef<items::weapon::missiles::ThrowingKnife>();
	knives->identify(false);
	collectInto(hero, knives);

	Dungeon::quickslot.setSlot(0, cloak);
	Dungeon::quickslot.setSlot(1, knives);

	spd::makeRef<items::scrolls::ScrollOfMagicMapping>()->identify(false);
	spd::makeRef<items::potions::PotionOfInvisibility>()->identify(false);
}

// Java (:221-231).
void initHuntress(Hero& hero) {
	hero.belongings.weapon_ = spd::makeRef<items::weapon::melee::Gloves>();
	hero.belongings.weapon_->identify(false);

	const spd::Ref<items::weapon::SpiritBow> bow =
		spd::makeRef<items::weapon::SpiritBow>();
	bow->identify(false);
	collectInto(hero, bow);

	Dungeon::quickslot.setSlot(0, bow);

	spd::makeRef<items::potions::PotionOfMindVision>()->identify(false);
	spd::makeRef<items::scrolls::ScrollOfLullaby>()->identify(false);
}

// Java (:233-246).
void initDuelist(Hero& hero) {
	hero.belongings.weapon_ = spd::makeRef<items::weapon::melee::Rapier>();
	hero.belongings.weapon_->identify(false);
	hero.belongings.weapon_->activate(&hero);

	const spd::Ref<items::weapon::missiles::ThrowingSpike> spikes =
		spd::makeRef<items::weapon::missiles::ThrowingSpike>();
	// Java: spikes.quantity(2).identify().collect(); the class default is 3,
	// but the Duelist starts with 2.
	spikes->quantity(2);
	spikes->identify(false);
	collectInto(hero, spikes);

	Dungeon::quickslot.setSlot(0, hero.belongings.weapon_);
	Dungeon::quickslot.setSlot(1, spikes);

	spd::makeRef<items::potions::PotionOfStrength>()->identify(false);
	spd::makeRef<items::scrolls::ScrollOfMirrorImage>()->identify(false);
}

// Java (:248-261).
void initCleric(Hero& hero) {
	hero.belongings.weapon_ =
		spd::makeRef<items::weapon::melee::Cudgel>();
	hero.belongings.weapon_->identify(false);
	hero.belongings.weapon_->activate(&hero);

	const spd::Ref<items::artifacts::HolyTome> tome =
		spd::makeRef<items::artifacts::HolyTome>();
	hero.belongings.artifact_ = tome;
	hero.belongings.artifact_->identify(false);
	hero.belongings.artifact_->activate(&hero);

	Dungeon::quickslot.setSlot(0, tome);

	spd::makeRef<items::potions::PotionOfPurity>()->identify(false);
	spd::makeRef<items::scrolls::ScrollOfRemoveCurse>()->identify(false);
}

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
