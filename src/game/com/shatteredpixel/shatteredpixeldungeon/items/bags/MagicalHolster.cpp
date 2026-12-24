// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bags.MagicalHolster
// (SPN v4.0.3), implementation. MagicalHolster.h owns the port's scope and the
// unported-item note; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/MagicalHolster.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bags {

using wands::Wand;
using weapon::missiles::MissileWeapon;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.MagicalHolster";
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kMissileWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";

}  // namespace

// Java's instance initializer only sets `image` (see MagicalHolster.h); Bag's
// constructor already supplies AC_OPEN and unique = true.
MagicalHolster::MagicalHolster() {
	image_ = sprites::ItemSpriteSheet::HOLSTER;
}

// Java (:39-46): wands and thrown weapons fit (and, in Java, bombs); everything
// else is refused without consulting the base class.
bool MagicalHolster::canHold(Item* item) {
	// Java's `instanceof` is false for null, so a null item is refused here --
	// unlike Bag::canHold, which NPEs on it.
	if (item != nullptr &&
	    (item->isInstanceOf(kWandName) ||
	     item->isInstanceOf(kMissileWeaponName))) {
		return Bag::canHold(item);
	}
	return false;
}

// Java (:48-50).
int32_t MagicalHolster::capacity() {
	return 19;
}

// Java (:52-68). Bag::collect is the super call; its contents loop is the
// documented REDUCTION (Bag.h): Item::collect is a loud stub today.
bool MagicalHolster::collect(Bag* container) {
	if (Bag::collect(container)) {
		if (owner != nullptr) {
			for (const spd::Ref<Item>& item : items) {
				if (item->isInstanceOf(kWandName)) {
					static_cast<Wand*>(item.get())
						->charge(owner, HOLSTER_SCALE_FACTOR);
				} else if (item->isInstanceOf(kMissileWeaponName)) {
					static_cast<MissileWeapon*>(item.get())->holster = true;
				}
			}
		}
		return true;
	}
	return false;
}

// Java (:70-80).
void MagicalHolster::onDetach() {
	Bag::onDetach();
	for (const spd::Ref<Item>& item : items) {
		if (item->isInstanceOf(kWandName)) {
			static_cast<Wand*>(item.get())->stopCharging();
		} else if (item->isInstanceOf(kMissileWeaponName)) {
			static_cast<MissileWeapon*>(item.get())->holster = false;
		}
	}
}

// Java (:82-85).
int MagicalHolster::value() {
	return 60;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* MagicalHolster::javaClassName() const {
	return kName;
}

const messages::MessageClass* MagicalHolster::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kBagClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag", &kItemClass};
	static const messages::MessageClass kMagicalHolsterClass{kName,
	                                                         &kBagClass};
	return &kMagicalHolsterClass;
}

const messages::MessageClass* MagicalHolster::messageClass() const {
	return staticMessageClass();
}

bool MagicalHolster::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Bag::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.MagicalHolster",
	MagicalHolster);

}  // namespace

}  // namespace bags
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
