// SPD-MCU -- port of ...items.stones.StoneOfEnchantment. See
// StoneOfEnchantment.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfEnchantment.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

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
	preferredBag = spd::findClass(kBackpackName);
	unique = true;
}

// Java (:46-49): return ScrollOfEnchantment.enchantable(item);
bool StoneOfEnchantment::usableOnItem(Item& item) const {
	(void)item;
	unportedMethod("StoneOfEnchantment::usableOnItem",
	               "ScrollOfEnchantment::enchantable");
}

// Java (:52-80).
void StoneOfEnchantment::onItemSelected(Item& item) {
	if (!anonymous) {
		// Java: curItem.detach(curUser.belongings.backpack); -- the Bag detach
		// is the documented limitation (Item::detachAll is a loud stub).
		// Java: Catalog.countUse(getClass()); -- Catalog is unported.
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StoneOfEnchantment::onItemSelected: curUser is null (Java "
				"NPE'd at curUser.pos, StoneOfEnchantment.java:56)");
		}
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
	//       Enchanting.show(curUser, item); (:69-70)
	// -- sprite VFX and the unported Enchanting effect. Java dereferences
	// curUser first (its NPE); guarded like Stylus::inscribe: a headless hero
	// has no sprite, a real one refuses.
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"StoneOfEnchantment::onItemSelected: curUser is null (Java NPE'd "
			"at curUser.sprite, StoneOfEnchantment.java:69)");
	}
	if (curUser->sprite != nullptr) {
		unportedMethod("StoneOfEnchantment::onItemSelected",
		               "Enchanting and Sample");
	}

	// Java: GLog.p(Messages.get(this, "weapon"/"armor")); (:72-76) -- the
	// message log is unported.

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
