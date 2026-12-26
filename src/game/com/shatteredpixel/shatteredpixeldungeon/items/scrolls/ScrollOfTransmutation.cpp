// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfTransmutation (SPN v4.0.3), implementation. ScrollOfTransmutation.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTransmutation.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/DriedRose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/Runestone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/Trinket.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/TippedDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTransmutation";

// Item family names. -fno-rtti: Java's `instanceof` is
// isInstanceOf(JVM binary name).
const char* const kMeleeWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";
const char* const kMissileWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
const char* const kUpgradedSetTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon$UpgradedSetTracker";
const char* const kMagesStaffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MagesStaff";
const char* const kScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kExoticScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ExoticScroll";
const char* const kPotionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kExoticPotionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.ExoticPotion";
const char* const kRingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kArtifactName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed";
const char* const kRunestoneName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone";
const char* const kEquipableItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kKindOfWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.KindOfWeapon";

// Families named only by dotted string in usableOnItem()/changeItem(); none
// has a C++ class in this build, so isInstanceOf can only answer false for
// them (an unported class can never be an object's runtime class). The guards
// stay so a future port cannot silently change the branch.
const char* const kDartName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts.Dart";
const char* const kTippedDartName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"TippedDart";
const char* const kPickaxeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.Pickaxe";
const char* const kMiningLevelName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel";
const char* const kBrewName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.Brew";
const char* const kElixirName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.Elixir";
const char* const kTrinketName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket";
const char* const kDriedRoseName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.DriedRose";
const char* const kDewdropName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop";

// Java: Challenges.isItemBlocked(item) -- the port's predicate takes the
// Dewdrop test as a bool (Challenges.h).
bool itemBlocked(const Item& item) {
	return Challenges::isItemBlocked(item.isInstanceOf(kDewdropName));
}

// Java: Reflection.newInstance(cls). A null class is Java's
// newInstance(null) NPE; a name with no registry entry is refused instead of
// returning a silent null (the ExoticScroll convention).
spd::Ref<Item> instantiate(const char* javaName, const char* method) {
	if (javaName == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfTransmutation::%s: the class map has no entry (Java: "
			"Reflection.newInstance(null))",
			method);
	}
	spd::Bundlable* const raw = spd::newInstance(javaName);
	if (raw == nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"ScrollOfTransmutation::%s: %s has no entry in the class "
			"registry",
			method, javaName);
	}
	return spd::Ref<Item>(static_cast<Item*>(raw));
}

// Java array index `Generator.wepTiers[tier - 1]`: report the exception
// instead of reading out of bounds.
Generator::Category tierCategory(const std::array<Generator::Category, 5>& tiers,
                                 int32_t tier, const char* method) {
	if (tier < 1 || tier > 5) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"ScrollOfTransmutation::%s: tier %d is outside the 5-entry tier "
			"table",
			method, tier);
	}
	return tiers[static_cast<size_t>(tier - 1)];
}

// Java's `(EquipableItem) item` / `(KindOfWeapon) result` casts. -fno-rtti:
// a wrong runtime type is Java's ClassCastException, raised loudly.
EquipableItem& asEquipable(Item& item, const char* method) {
	if (!item.isInstanceOf(kEquipableItemName)) {
		spd::throwJavaException(
			"ClassCastException",
			"ScrollOfTransmutation::%s: %s cannot be cast to EquipableItem",
			method, item.javaClassName());
	}
	return static_cast<EquipableItem&>(item);
}

KindOfWeapon& asKindOfWeapon(Item& item, const char* method) {
	if (!item.isInstanceOf(kKindOfWeaponName)) {
		spd::throwJavaException(
			"ClassCastException",
			"ScrollOfTransmutation::%s: %s cannot be cast to KindOfWeapon",
			method, item.javaClassName());
	}
	return static_cast<KindOfWeapon&>(item);
}

// Java (:203-220).
spd::Ref<Item> changeStaff(
	const spd::Ref<weapon::melee::MagesStaff>& staff) {
	const messages::MessageClass* const wandClass = staff->wandClass();

	if (wandClass == nullptr) {
		return nullptr;
	}
	spd::Ref<wands::Wand> replacement;
	do {
		replacement = std::static_pointer_cast<wands::Wand>(
			Generator::randomUsingDefaults(Generator::Category::WAND));
	} while (itemBlocked(*replacement) ||
	         std::strcmp(replacement->javaClassName(), wandClass->name) == 0);
	replacement->cursed = false;
	replacement->level(0);
	replacement->identify();
	staff->imbueWand(replacement, nullptr);
	return staff;
}

// Java (:222-229).
spd::Ref<Item> changeTippedDart(
	const spd::Ref<weapon::missiles::darts::TippedDart>& dart) {
	spd::Ref<weapon::missiles::darts::TippedDart> replacement;
	do {
		replacement =
			weapon::missiles::darts::TippedDart::randomTipped(1);
	} while (std::strcmp(replacement->javaClassName(),
	                     dart->javaClassName()) == 0);
	return replacement;
}

// Java (:231-271).
spd::Ref<Item> changeWeapon(const spd::Ref<weapon::Weapon>& w) {
	Generator::Category category;
	if (w->isInstanceOf(kMeleeWeaponName)) {
		category = tierCategory(Generator::wepTiers(),
		                        static_cast<weapon::melee::MeleeWeapon&>(*w).tier,
		                        "changeWeapon");
	} else {
		category = tierCategory(
			Generator::misTiers(),
			static_cast<weapon::missiles::MissileWeapon&>(*w).tier,
			"changeWeapon");
	}

	spd::Ref<weapon::Weapon> replacement;
	do {
		replacement = std::static_pointer_cast<weapon::Weapon>(
			Generator::randomUsingDefaults(category));
	} while (itemBlocked(*replacement) ||
	         std::strcmp(replacement->javaClassName(), w->javaClassName()) ==
	             0);

	replacement->level(0);
	replacement->quantity(w->quantity());
	const int wLevel = w->trueLevel();
	if (wLevel > 0) {
		// Wand/Ring/Weapon override upgrade() (no-arg) and hide Item's
		// upgrade(int)/degrade(int); Java resolves them on Item.
		replacement->Item::upgrade(wLevel);
	} else if (wLevel < 0) {
		replacement->Item::degrade(-wLevel);
	}

	replacement->enchantment = w->enchantment;
	replacement->curseInfusionBonus = w->curseInfusionBonus;
	replacement->masteryPotionBonus = w->masteryPotionBonus;
	replacement->levelKnown = w->levelKnown;
	replacement->cursedKnown = w->cursedKnown;
	replacement->cursed = w->cursed;
	replacement->augment = w->augment;
	replacement->enchantHardened = w->enchantHardened;

	// Technically a new set, ensure the old one is destroyed (except darts).
	if (w->isInstanceOf(kMissileWeaponName) && w->isUpgradable()) {
		// Java assumes Dungeon.hero is non-null (it NPEs otherwise).
		if (Dungeon::hero != nullptr) {
			actors::buffs::Buff::affect<
				weapon::missiles::MissileWeapon::UpgradedSetTracker>(
				Dungeon::hero, kUpgradedSetTrackerName)
				->levelThresholds.put(
					static_cast<weapon::missiles::MissileWeapon&>(*w).setID,
					std::numeric_limits<int32_t>::max());
		}
		// also extra missile weapon properties
		static_cast<weapon::missiles::MissileWeapon&>(*replacement)
			.damage(100.0f -
			        static_cast<weapon::missiles::MissileWeapon&>(*w)
			            .durabilityLeft());
	}

	return replacement;
}

// Java (:273-293).
spd::Ref<Item> changeRing(const spd::Ref<rings::Ring>& r) {
	spd::Ref<rings::Ring> replacement;
	do {
		replacement = std::static_pointer_cast<rings::Ring>(
			Generator::randomUsingDefaults(Generator::Category::RING));
	} while (itemBlocked(*replacement) ||
	         std::strcmp(replacement->javaClassName(), r->javaClassName()) ==
	             0);

	replacement->level(0);

	const int rLevel = r->level();
	if (rLevel > 0) {
		replacement->Item::upgrade(rLevel);
	} else if (rLevel < 0) {
		replacement->Item::degrade(-rLevel);
	}

	replacement->levelKnown = r->levelKnown;
	replacement->cursedKnown = r->cursedKnown;
	replacement->cursed = r->cursed;

	return replacement;
}

// Java (:295-320).
spd::Ref<Item> changeArtifact(const spd::Ref<artifacts::Artifact>& a) {
	spd::Ref<artifacts::Artifact> replacement;
	do {
		replacement = std::static_pointer_cast<artifacts::Artifact>(
			Generator::randomArtifact());
	} while (replacement != nullptr &&
	         (itemBlocked(*replacement) ||
	          std::strcmp(replacement->javaClassName(), a->javaClassName()) ==
	              0));

	if (replacement != nullptr) {
		if (a->isInstanceOf(kDriedRoseName)) {
			// Java (:303-310): the rose's ghost gear drops at the hero's
			// position before the artifact is replaced.
			artifacts::DriedRose* const rose =
				static_cast<artifacts::DriedRose*>(a.get());
			if (Dungeon::hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"ScrollOfTransmutation::changeArtifact: Dungeon.hero is "
					"null (Java NPEs at Dungeon.hero.pos, ScrollOfTransmutation"
					".java:305)");
			}
			if (Dungeon::level == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"ScrollOfTransmutation::changeArtifact: Dungeon.level is "
					"null (Java NPEs at Dungeon.level.drop, ScrollOf"
					"Transmutation.java:305)");
			}
			if (rose->ghostWeapon() != nullptr) {
				Dungeon::level->drop(rose->ghostWeapon(), Dungeon::hero->pos);
			}
			if (rose->ghostArmor() != nullptr) {
				Dungeon::level->drop(rose->ghostArmor(), Dungeon::hero->pos);
			}
		}
		replacement->cursedKnown = a->cursedKnown;
		replacement->cursed = a->cursed;
		replacement->levelKnown = a->levelKnown;
		// Java (:315): n.transferUpgrade(a.visiblyUpgraded()).
		replacement->transferUpgrade(a->visiblyUpgraded());
		return replacement;
	}
	return nullptr;
}

// Java (:322-334).
spd::Ref<Item> changeTrinket(const spd::Ref<Item>& t) {
	spd::Ref<items::trinkets::Trinket> replacement;
	do {
		replacement = std::static_pointer_cast<items::trinkets::Trinket>(
			Generator::random(Generator::Category::TRINKET));
	} while (itemBlocked(*replacement) ||
	         std::strcmp(replacement->javaClassName(), t->javaClassName()) ==
	             0);

	replacement->level(t->trueLevel());
	replacement->levelKnown = t->levelKnown;
	replacement->cursedKnown = t->cursedKnown;
	replacement->cursed = t->cursed;

	return replacement;
}

// Java (:336-357).
spd::Ref<Item> changeWand(const spd::Ref<wands::Wand>& w) {
	spd::Ref<wands::Wand> replacement;
	do {
		replacement = std::static_pointer_cast<wands::Wand>(
			Generator::randomUsingDefaults(Generator::Category::WAND));
	} while (itemBlocked(*replacement) ||
	         std::strcmp(replacement->javaClassName(), w->javaClassName()) ==
	             0);

	replacement->level(0);
	const int wLevel = w->trueLevel();
	replacement->Item::upgrade(wLevel);

	replacement->levelKnown = w->levelKnown;
	replacement->curChargeKnown = w->curChargeKnown;
	replacement->cursedKnown = w->cursedKnown;
	replacement->cursed = w->cursed;
	replacement->curseInfusionBonus = w->curseInfusionBonus;
	replacement->resinBonus = w->resinBonus;

	replacement->curCharges = w->curCharges;
	replacement->updateLevel();

	return replacement;
}

// Java (:359-367).
spd::Ref<Item> changeSeed(const spd::Ref<plants::Plant::Seed>& s) {
	spd::Ref<plants::Plant::Seed> replacement;
	do {
		replacement = std::static_pointer_cast<plants::Plant::Seed>(
			Generator::randomUsingDefaults(Generator::Category::SEED));
	} while (std::strcmp(replacement->javaClassName(), s->javaClassName()) ==
	         0);
	return replacement;
}

// Java (:369-377).
spd::Ref<Item> changeStone(const spd::Ref<stones::Runestone>& r) {
	spd::Ref<stones::Runestone> replacement;
	do {
		replacement = std::static_pointer_cast<stones::Runestone>(
			Generator::randomUsingDefaults(Generator::Category::STONE));
	} while (std::strcmp(replacement->javaClassName(), r->javaClassName()) ==
	         0);
	return replacement;
}

// Java (:379-385).
spd::Ref<Item> changeScroll(const spd::Ref<Scroll>& s) {
	const char* target;
	if (s->isInstanceOf(kExoticScrollName)) {
		target = exotic::ExoticScroll::regularFor(s->javaClassName());
	} else {
		target = exotic::ExoticScroll::exoticFor(s->javaClassName());
	}
	return instantiate(target, "changeScroll");
}

// Java (:387-393).
spd::Ref<Item> changePotion(const spd::Ref<potions::Potion>& p) {
	const char* target = nullptr;
	if (p->isInstanceOf(kExoticPotionName)) {
		const std::string* const regular =
			potions::exotic::ExoticPotion::exoToReg().find(p->javaClassName());
		if (regular != nullptr) {
			target = regular->c_str();
		}
	} else {
		const std::string* const exotic =
			potions::exotic::ExoticPotion::regToExo().find(p->javaClassName());
		if (exotic != nullptr) {
			target = exotic->c_str();
		}
	}
	return instantiate(target, "changePotion");
}

}  // namespace

// Java (:62-68).
ScrollOfTransmutation::ScrollOfTransmutation() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_TRANSMUTE;
	// icon = ItemSpriteSheet.Icons.SCROLL_TRANSMUTE -- unported asset id.
	bones = true;
	talentFactor = 2.0f;
}

// Java (:71-97).
bool ScrollOfTransmutation::usableOnItem(Item& item) {
	// All melee weapons, except a pickaxe when in a mining level.
	if (item.isInstanceOf(kMeleeWeaponName)) {
		return !(item.isInstanceOf(kPickaxeName) &&
		         Dungeon::level != nullptr &&
		         std::strcmp(Dungeon::level->javaClassName(),
		                     kMiningLevelName) == 0);

		// All missile weapons except untipped darts.
	} else if (item.isInstanceOf(kMissileWeaponName)) {
		return !item.isInstanceOf(kDartName);

		// All regular or exotic potions. No brews or elixirs.
	} else if (item.isInstanceOf(kPotionName)) {
		return !(item.isInstanceOf(kElixirName) ||
		         item.isInstanceOf(kBrewName));

		// All regular or exotic scrolls, except itself (unless un-ided, in
		// which case it was already consumed).
	} else if (item.isInstanceOf(kScrollName)) {
		return &item != static_cast<const Item*>(this) || item.quantity() > 1 ||
		       identifiedByUse;

		// All non-unique artifacts (no holy tome or cloak of shadows).
	} else if (item.isInstanceOf(kArtifactName)) {
		return !item.unique;

		// All rings, wands, trinkets, seeds, and runestones.
	} else {
		return item.isInstanceOf(kRingName) ||
		       item.isInstanceOf(kWandName) ||
		       item.isInstanceOf(kTrinketName) ||
		       item.isInstanceOf(kSeedName) ||
		       item.isInstanceOf(kRunestoneName);
	}
}

// Java (:100-155).
void ScrollOfTransmutation::onItemSelected(Item& item) {
	// The Ref the caller already owns: Item::execute's curItem is this scroll,
	// and the selector handed us an inventory reference. `item` arrives as a
	// reference, so the result's identity is compared against its address.
	if (item.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"ScrollOfTransmutation::onItemSelected: unmanaged Item (%s); "
			"changeItem needs the shared reference Java's GC always had",
			item.javaClassName());
	}
	const spd::Ref<Item> itemRef = item.shared_from_this();
	spd::Ref<Item> result = changeItem(itemRef);

	if (result == nullptr) {
		// This shouldn't ever trigger (Java comment).
		utils::GLog::n(messages::Messages::get(messageClass(), "nothing"));
		if (curItem == nullptr || curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ScrollOfTransmutation::onItemSelected: curItem/curUser is "
				"null (Java NPE'd at curItem.collect, "
				"ScrollOfTransmutation.java:107)");
		}
		curItem->collect(&curUser->belongings.backpack);
		return;
	}

	if (result.get() != &item) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ScrollOfTransmutation::onItemSelected: Dungeon.hero is null "
				"(Java NPE'd at Dungeon.hero, ScrollOfTransmutation.java:111)");
		}
		actors::hero::Hero& hero = *Dungeon::hero;
		const int slot = Dungeon::quickslot.getSlot(itemRef);

		if (item.isEquipped(&hero)) {
			// Java (:111-126): unequip the old item, equip the new one (or
			// drop it into the backpack when an artifact became a ring), then
			// cancel the equip time.
			item.cursed = false;  // to allow it to be unequipped
			if (item.isInstanceOf(kArtifactName) &&
			    result->isInstanceOf(kRingName)) {
				// If we turned an equipped artifact into a ring, the ring
				// goes into the inventory.
				asEquipable(item, "onItemSelected(artifact to ring)")
					.doUnequip(&hero, false);
				if (!result->collect()) {
					if (Dungeon::level == nullptr || curUser == nullptr) {
						spd::throwJavaException(
							"NullPointerException",
							"ScrollOfTransmutation::onItemSelected: "
							"Dungeon.level/curUser is null (Java NPE'd at "
							"Dungeon.level.drop, ScrollOfTransmutation.java"
							":117)");
					}
					// .sprite.drop() is the heap sprite, VFX only.
					(void)Dungeon::level->drop(result, curUser->pos);
				}
			} else if (item.isInstanceOf(kKindOfWeaponName) &&
			           hero.belongings.secondWep().get() == &item) {
				asEquipable(item, "onItemSelected(second weapon)")
					.doUnequip(&hero, false);
				asKindOfWeapon(*result, "onItemSelected(second weapon)")
					.equipSecondary(&hero);
			} else {
				asEquipable(item, "onItemSelected(equipped)")
					.doUnequip(&hero, false);
				asEquipable(*result, "onItemSelected(equipped)")
					.doEquip(&hero);
			}
			// Cancel the equip/unequip time.
			hero.spend(-hero.cooldown());
		} else {
			// Java (:127-138).
			if (item.isInstanceOf(kMissileWeaponName) &&
			    !item.isInstanceOf(kTippedDartName)) {
				item.detachAll(&hero.belongings.backpack);
			} else {
				item.detach(&hero.belongings.backpack);
			}
			if (!result->collect()) {
				if (Dungeon::level == nullptr || curUser == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"ScrollOfTransmutation::onItemSelected: "
						"Dungeon.level/curUser is null (Java NPE'd at "
						"Dungeon.level.drop, "
						"ScrollOfTransmutation.java:134)");
				}
				// .sprite.drop() is the heap sprite, VFX only.
				(void)Dungeon::level->drop(result, curUser->pos);
			} else if (result->stackable) {
				const spd::Ref<Item> similar =
					hero.belongings.getSimilar(result.get());
				if (similar != nullptr) {
					result = similar;
				}
			}
		}

		// Java (:139-144).
		if (slot != -1 && !result->defaultAction().empty() &&
		    !Dungeon::quickslot.isNonePlaceholder(slot) &&
		    hero.belongings.contains(result.get())) {
			Dungeon::quickslot.setSlot(slot, result);
		}
	}

	if (result->isIdentified()) {
		// Catalog.setSeen(result.getClass()) -- Catalog is unported.
		const spd::Class* const cls = spd::findClass(result->javaClassName());
		if (cls != nullptr) {
			Statistics::itemTypesDiscovered.add(cls);
		}
	}
	// Transmuting.show() and the Speck CHANGE particles -- VFX only.
	utils::GLog::p(messages::Messages::get(messageClass(), "morph"));
}

// Java (:157-201).
spd::Ref<Item> ScrollOfTransmutation::changeItem(const spd::Ref<Item>& item) {
	// Java's `null instanceof X` is false for every branch, so the else's
	// `return null` is the whole body for a null item.
	if (item == nullptr) {
		return nullptr;
	}

	if (item->isInstanceOf(kMagesStaffName)) {
		return changeStaff(std::static_pointer_cast<weapon::melee::MagesStaff>(
			item));
	} else if (item->isInstanceOf(kTippedDartName)) {
		return changeTippedDart(
			std::static_pointer_cast<weapon::missiles::darts::TippedDart>(
				item));
	} else if (item->isInstanceOf(kMeleeWeaponName) ||
	           item->isInstanceOf(kMissileWeaponName)) {
		return changeWeapon(
			std::static_pointer_cast<weapon::Weapon>(item));
	} else if (item->isInstanceOf(kScrollName)) {
		return changeScroll(std::static_pointer_cast<Scroll>(item));
	} else if (item->isInstanceOf(kPotionName)) {
		return changePotion(std::static_pointer_cast<potions::Potion>(item));
	} else if (item->isInstanceOf(kRingName)) {
		return changeRing(std::static_pointer_cast<rings::Ring>(item));
	} else if (item->isInstanceOf(kWandName)) {
		return changeWand(std::static_pointer_cast<wands::Wand>(item));
	} else if (item->isInstanceOf(kSeedName)) {
		return changeSeed(
			std::static_pointer_cast<plants::Plant::Seed>(item));
	} else if (item->isInstanceOf(kRunestoneName)) {
		return changeStone(std::static_pointer_cast<stones::Runestone>(item));
	} else if (item->isInstanceOf(kArtifactName)) {
		const spd::Ref<Item> artifact =
			changeArtifact(std::static_pointer_cast<artifacts::Artifact>(item));
		if (artifact == nullptr) {
			// If no artifacts are left, generate a random ring with shared
			// ID/curse state. Artifact and ring levels are not exactly
			// equivalent, give the ring up to +2.
			spd::Ref<Item> const ring =
				Generator::randomUsingDefaults(Generator::Category::RING);
			ring->levelKnown = item->levelKnown;
			ring->cursed = item->cursed;
			ring->cursedKnown = item->cursedKnown;
			// Artifact::visiblyUpgraded() SHADOWS Item's non-virtual one, so
			// the cast reproduces Java's dynamic dispatch.
			const int artifactLevel =
				static_cast<artifacts::Artifact&>(*item).visiblyUpgraded();
			if (artifactLevel == 10) {
				ring->level(2);
			} else if (artifactLevel >= 5) {
				ring->level(1);
			} else {
				ring->level(0);
			}
			return ring;
		}
		return artifact;
	} else if (item->isInstanceOf(kTrinketName)) {
		return changeTrinket(item);
	} else {
		return nullptr;
	}
}

// Java (:395-398).
int ScrollOfTransmutation::value() {
	return isKnown() ? 50 * quantity() : Scroll::value();
}

// Java (:400-403).
int ScrollOfTransmutation::energyVal() {
	return isKnown() ? 10 * quantity() : Scroll::energyVal();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfTransmutation::javaClassName() const {
	return kName;
}

// Java chain: ScrollOfTransmutation -> InventoryScroll -> Scroll -> Item ->
// java.lang.Object.
const messages::MessageClass* ScrollOfTransmutation::staticMessageClass() {
	static const messages::MessageClass kScrollOfTransmutationClass{
		kName, InventoryScroll::staticMessageClass()};
	return &kScrollOfTransmutationClass;
}

const messages::MessageClass* ScrollOfTransmutation::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfTransmutation::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       InventoryScroll::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredScrollOfTransmutation = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTransmutation",
	ScrollOfTransmutation);

}  // namespace

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
