// SPD-MCU -- port of ...items.stones.StoneOfAugmentation. See
// StoneOfAugmentation.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfAugmentation.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfUpgrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfEnchantment.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfAugmentation";

const char* const kBackpackName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$Backpack";

}  // namespace

// Java (:43-46). image = ItemSpriteSheet.STONE_AUGMENTATION is an unported
// asset id.
StoneOfAugmentation::StoneOfAugmentation() {
	image_ = sprites::ItemSpriteSheet::STONE_AUGMENTATION;
	preferredBag = spd::findClass(kBackpackName);
}

// Java (:48-51): return ScrollOfEnchantment.enchantable(item);
bool StoneOfAugmentation::usableOnItem(Item& item) const {
	return scrolls::exotic::ScrollOfEnchantment::enchantable(item);
}

// Java (:53-58): GameScene.show(new WndAugment(item));
void StoneOfAugmentation::onItemSelected(Item& item) {
	(void)item;
	unportedMethod("StoneOfAugmentation::onItemSelected",
	               "WndAugment (the augment-choosing window)");
}

// Java (:60-70).
void StoneOfAugmentation::apply(weapon::Weapon& weapon,
                                weapon::Weapon::Augment augment) {
	// Java: weapon.augment = augment;
	weapon.augment = augment;

	// Java: useAnimation(); -- InventoryStone's loud stub (HeroSprite and
	// Sample); it aborts, so the tail below is faithful but unreachable.
	useAnimation();

	// Java: ScrollOfUpgrade.upgrade(curUser);
	scrolls::ScrollOfUpgrade::upgrade(curUser);

	if (!anonymous) {
		// Java: curItem.detach(curUser.belongings.backpack);
		//       Catalog.countUse(getClass());
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StoneOfAugmentation::apply: curUser is null (Java NPE'd at "
				"curUser.belongings, StoneOfAugmentation.java:66)");
		}
		if (curItem == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StoneOfAugmentation::apply: curItem is null (Java NPE'd at "
				"curItem.detach, StoneOfAugmentation.java:66)");
		}
		curItem->detach(&curUser->belongings.backpack);
		journal::Catalog::countUse(spd::findClass(javaClassName()));
		actors::hero::talent::onRunestoneUsed(
			*curUser, curUser->pos, spd::findClass(javaClassName()));
	}
}

// Java (:72-82).
void StoneOfAugmentation::apply(armor::Armor& armor,
                                armor::Armor::Augment augment) {
	// Java: armor.augment = augment;
	armor.augment = augment;

	// Java: useAnimation(); -- the same loud stub as above.
	useAnimation();

	// Java: ScrollOfUpgrade.upgrade(curUser);
	scrolls::ScrollOfUpgrade::upgrade(curUser);

	if (!anonymous) {
		// Java: curItem.detach(curUser.belongings.backpack);
		//       Catalog.countUse(getClass());
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StoneOfAugmentation::apply: curUser is null (Java NPE'd at "
				"curUser.belongings, StoneOfAugmentation.java:78)");
		}
		if (curItem == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StoneOfAugmentation::apply: curItem is null (Java NPE'd at "
				"curItem.detach, StoneOfAugmentation.java:78)");
		}
		curItem->detach(&curUser->belongings.backpack);
		journal::Catalog::countUse(spd::findClass(javaClassName()));
		actors::hero::talent::onRunestoneUsed(
			*curUser, curUser->pos, spd::findClass(javaClassName()));
	}
}

// Java (:84-87).
int StoneOfAugmentation::value() {
	return 30 * quantity();
}

// Java (:89-92).
int StoneOfAugmentation::energyVal() {
	return 5 * quantity();
}

// -fno-rtti / Messages seams.

const char* StoneOfAugmentation::javaClassName() const {
	return kName;
}

const messages::MessageClass* StoneOfAugmentation::staticMessageClass() {
	static const messages::MessageClass kStoneOfAugmentationClass{
		kName, InventoryStone::staticMessageClass()};
	return &kStoneOfAugmentationClass;
}

const messages::MessageClass* StoneOfAugmentation::messageClass() const {
	return staticMessageClass();
}

bool StoneOfAugmentation::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       InventoryStone::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStoneOfAugmentation = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfAugmentation",
	StoneOfAugmentation);

}  // namespace

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
