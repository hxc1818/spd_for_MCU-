// SPD-MCU -- port of ...items.stones.StoneOfDetectMagic. See
// StoneOfDetectMagic.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfDetectMagic.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfDetectMagic";

const char* const kBackpackName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$Backpack";

// The Java `instanceof` tests. Each class's isInstanceOf chain covers its
// subclasses, so these are exact without RTTI.
const char* const kEquipableItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";

}  // namespace

// Java (:39-42). image = ItemSpriteSheet.STONE_DETECT is an unported asset id.
StoneOfDetectMagic::StoneOfDetectMagic() {
	image_ = sprites::ItemSpriteSheet::STONE_DETECT;
	preferredBag = spd::findClass(kBackpackName);
}

// Java (:44-48):
//   return (item instanceof EquipableItem || item instanceof Wand)
//          && (!item.isIdentified() || !item.cursedKnown);
bool StoneOfDetectMagic::usableOnItem(Item& item) const {
	return (item.isInstanceOf(kEquipableItemName) ||
	        item.isInstanceOf(kWandName)) &&
	       (!item.isIdentified() || !item.cursedKnown);
}

// Java (:51-93).
void StoneOfDetectMagic::onItemSelected(Item& item) {
	// Java: item.cursedKnown = true;
	item.cursedKnown = true;

	// Java: useAnimation(); -- InventoryStone's loud stub (HeroSprite and
	// Sample). It aborts here, so the tail is faithful but unreachable.
	useAnimation();

	bool negativeMagic = false;
	bool positiveMagic = false;

	// Java: negativeMagic = item.cursed;
	negativeMagic = item.cursed;
	if (!negativeMagic) {
		if (item.isInstanceOf(kWeaponName) &&
		    static_cast<weapon::Weapon&>(item).hasCurseEnchant()) {
			negativeMagic = true;
		} else if (item.isInstanceOf(kArmorName) &&
		           static_cast<armor::Armor&>(item).hasCurseGlyph()) {
			negativeMagic = true;
		}
	}

	// Java: positiveMagic = item.trueLevel() > 0;
	positiveMagic = item.trueLevel() > 0;
	if (!positiveMagic) {
		if (item.isInstanceOf(kWeaponName) &&
		    static_cast<weapon::Weapon&>(item).hasGoodEnchant()) {
			positiveMagic = true;
		} else if (item.isInstanceOf(kArmorName) &&
		           static_cast<armor::Armor&>(item).hasGoodGlyph()) {
			positiveMagic = true;
		}
	}

	if (!positiveMagic && !negativeMagic) {
		utils::GLog::i(messages::Messages::get(messageClass(), "detected_none"));
	} else if (positiveMagic && negativeMagic) {
		utils::GLog::h(messages::Messages::get(messageClass(), "detected_both"));
	} else if (positiveMagic) {
		utils::GLog::p(messages::Messages::get(messageClass(), "detected_good"));
	} else if (negativeMagic) {
		utils::GLog::w(messages::Messages::get(messageClass(), "detected_bad"));
	}

	// Java: if (!anonymous) { curItem.detach(curUser.belongings.backpack);
	//           Catalog.countUse(getClass());
	//           Talent.onRunestoneUsed(curUser, curUser.pos, getClass()); }
	if (!anonymous) {
		// The backpack detach is the documented Bag limitation.
		// Catalog is unported.
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StoneOfDetectMagic::onItemSelected: curUser is null (Java "
				"NPE'd at curUser.pos, StoneOfDetectMagic.java:90)");
		}
		actors::hero::talent::onRunestoneUsed(
			*curUser, curUser->pos, spd::findClass(javaClassName()));
	}
}

// -fno-rtti / Messages seams.

const char* StoneOfDetectMagic::javaClassName() const {
	return kName;
}

const messages::MessageClass* StoneOfDetectMagic::staticMessageClass() {
	static const messages::MessageClass kStoneOfDetectMagicClass{
		kName, InventoryStone::staticMessageClass()};
	return &kStoneOfDetectMagicClass;
}

const messages::MessageClass* StoneOfDetectMagic::messageClass() const {
	return staticMessageClass();
}

bool StoneOfDetectMagic::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       InventoryStone::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStoneOfDetectMagic = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfDetectMagic",
	StoneOfDetectMagic);

}  // namespace

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
