// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfMastery (SPN v4.0.3), implementation. PotionOfMastery.h owns the
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfMastery.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfMastery";
const char* const kWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kSpiritBow =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow";
const char* const kArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";

}  // namespace

// Java (:52).
bool PotionOfMastery::identifiedByUse = false;

// Java (:44-50): icon is an unported asset id; the data is real.
PotionOfMastery::PotionOfMastery() {
	unique = true;
	talentFactor = 2.0f;
}

// Java (:57-68).
void PotionOfMastery::drink(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfMastery::drink: hero is null (Java NPE'd at "
			"hero.belongings, PotionOfMastery.java:62)");
	}

	if (!isKnown()) {
		// Java (:62-64).
		identify(true);
		curItem = detach(&hero->belongings.backpack);
		identifiedByUse = true;
	} else {
		// Java (:66).
		identifiedByUse = false;
	}

	// Java (:67): GameScene.selectItem( itemSelector ); -- WndBag and the
	// item selector UI are unported. useOn() is the selector's callback body.
	unportedMethod("PotionOfMastery::drink",
	               "GameScene.selectItem, WndBag.ItemSelector and ItemSprite");
}

// Java (:82-86).
bool PotionOfMastery::itemSelectable(const items::Item& item) const {
	return (item.isInstanceOf(kWeapon) && !item.isInstanceOf(kSpiritBow) &&
	        !static_cast<const weapon::Weapon&>(item).masteryPotionBonus) ||
	       (item.isInstanceOf(kArmor) &&
	        !static_cast<const armor::Armor&>(item).masteryPotionBonus);
}

// Java (:90-133), the `else if (item != null)` branch. The null branch opens
// the unported confirmation window.
void PotionOfMastery::useOn(actors::hero::Hero& hero, items::Item& item) {
	if (item.isInstanceOf(kWeapon)) {
		// Java (:118-120).
		static_cast<weapon::Weapon&>(item).masteryPotionBonus = true;
		// GLog.p( Messages.get(PotionOfMastery.class, "weapon_easier") ) --
		// GLog is unported (message only).
	} else if (item.isInstanceOf(kArmor)) {
		// Java (:121-124).
		static_cast<armor::Armor&>(item).masteryPotionBonus = true;
		// GLog.p( Messages.get(PotionOfMastery.class, "armor_easier") ) --
		// GLog is unported (message only).
	}

	// Java (:126).
	updateQuickslot();

	// Java (:128-129): Sample.INSTANCE.play( Assets.Sounds.DRINK ) and
	// curUser.sprite.operate( curUser.pos ) -- audio/VFX only.

	if (!identifiedByUse) {
		// Java (:131-133): curItem.detach( curUser.belongings.backpack );
		if (curItem == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PotionOfMastery::useOn: curItem is null (Java NPE'd at "
				"curItem.detach, PotionOfMastery.java:132)");
		}
		(void)curItem->detach(&hero.belongings.backpack);
	}
	identifiedByUse = false;

	if (!anonymous) {
		// Java (:137): Catalog.countUse( PotionOfMastery.class ) -- Catalog is
		// unported (journal/statistics only).
		// Java (:138-140): if (Random.Float() < talentChance)
		// Talent.onPotionUsed(curUser, curUser.pos, talentFactor);
		if (spd::game::com::watabou::utils::Random::Float() < talentChance) {
			actors::hero::talent::onPotionUsed(hero, hero.pos, talentFactor);
		}
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfMastery::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfMastery::staticMessageClass() {
	static const messages::MessageClass kPotionOfMasteryClass{
		kName, ExoticPotion::staticMessageClass()};
	return &kPotionOfMasteryClass;
}

const messages::MessageClass* PotionOfMastery::messageClass() const {
	return staticMessageClass();
}

bool PotionOfMastery::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticPotion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfMastery = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfMastery",
	PotionOfMastery);

}  // namespace

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
