// SPD-MCU -- port of ...items.stones.StoneOfEnchantment. See
// StoneOfEnchantment.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfEnchantment.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Enchanting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfEnchantment.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfEnchantment";

const char* const kBackpackName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$Backpack";

const char* const kWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";

}  // namespace

// Java (:39-44). image = ItemSpriteSheet.STONE_ENCHANT is an unported asset
// id.
StoneOfEnchantment::StoneOfEnchantment() {
	image_ = sprites::ItemSpriteSheet::STONE_ENCHANT;
	preferredBag = spd::findClass(kBackpackName);
	unique = true;
}

// Java (:46-49): return ScrollOfEnchantment.enchantable(item);
bool StoneOfEnchantment::usableOnItem(Item& item) const {
	return scrolls::exotic::ScrollOfEnchantment::enchantable(item);
}

// Java (:52-80).
void StoneOfEnchantment::onItemSelected(Item& item) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"StoneOfEnchantment::onItemSelected: curUser is null (Java NPE'd "
			"at curUser.belongings, StoneOfEnchantment.java:54)");
	}
	if (!anonymous) {
		// Java (:54-56): curItem.detach(curUser.belongings.backpack);
		//   Catalog.countUse(getClass());
		//   Talent.onRunestoneUsed(curUser, curUser.pos, getClass());
		if (curItem == nullptr) {
			// Java NPEs at curItem.detach; onItemSelected is reached through
			// the selector, which always sets curItem.
			spd::throwJavaException(
				"NullPointerException",
				"StoneOfEnchantment::onItemSelected: curItem is null (Java "
				"NPE'd at curItem.detach, StoneOfEnchantment.java:54)");
		}
		curItem->detach(&curUser->belongings.backpack);
		journal::Catalog::countUse(spd::findClass(javaClassName()));
		actors::hero::talent::onRunestoneUsed(
			*curUser, curUser->pos, spd::findClass(javaClassName()));
	}

	if (item.isInstanceOf(kWeaponName)) {
		// Java: ((Weapon)item).enchant();
		static_cast<weapon::Weapon&>(item).enchant();
	} else if (item.isInstanceOf(kArmorName)) {
		// Java: ((Armor)item).inscribe();
		static_cast<armor::Armor&>(item).inscribe();
	} else {
		// Java's unchecked `(Armor) item` cast throws ClassCastException.
		spd::throwJavaException(
			"ClassCastException",
			"StoneOfEnchantment::onItemSelected: %s is neither a Weapon nor "
			"an Armor (StoneOfEnchantment.java:59-67)",
			item.javaClassName());
	}

	// Java: curUser.sprite.emitter().start(Speck.factory(Speck.LIGHT), ...);
	// -- sprite VFX (headless null sprite).
	effects::Enchanting::show(*curUser, item);

	// Java (:72-76): GLog.p(Messages.get(this, "weapon"/"armor")).
	utils::GLog::p(messages::Messages::get(
		messageClass(),
		item.isInstanceOf(kWeaponName) ? "weapon" : "armor"));

	// Java: useAnimation(); (:78) -- InventoryStone's loud stub.
	useAnimation();
}

// Java (:82-85).
int StoneOfEnchantment::value() {
	return 30 * quantity();
}

// Java (:87-90).
int StoneOfEnchantment::energyVal() {
	return 5 * quantity();
}

// -fno-rtti / Messages seams.

const char* StoneOfEnchantment::javaClassName() const {
	return kName;
}

const messages::MessageClass* StoneOfEnchantment::staticMessageClass() {
	static const messages::MessageClass kStoneOfEnchantmentClass{
		kName, InventoryStone::staticMessageClass()};
	return &kStoneOfEnchantmentClass;
}

const messages::MessageClass* StoneOfEnchantment::messageClass() const {
	return staticMessageClass();
}

bool StoneOfEnchantment::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       InventoryStone::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStoneOfEnchantment = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfEnchantment",
	StoneOfEnchantment);

}  // namespace

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
