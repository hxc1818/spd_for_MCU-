// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// LostBackpack (SPN v4.0.3), implementation. LostBackpack.h owns the port's
// scope and the skip list.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/LostBackpack.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/MagicalHolster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.LostBackpack";

// The -fno-rtti spellings of the classes doPickUp() asks about.
const char* const kLostInventoryName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory";
const char* const kMagicalHolsterName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.MagicalHolster";
const char* const kEquipableItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kCloakOfShadowsName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.CloakOfShadows";
const char* const kHolyTomeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HolyTome";
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kMagesStaffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MagesStaff";

}  // namespace

// Java's instance initialiser (:41-45). `image = ItemSpriteSheet.BACKPACK` is
// an unported asset id (the Dagger policy).
LostBackpack::LostBackpack() {
	unique = true;
}

// Java (:47-86).
bool LostBackpack::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"LostBackpack::doPickUp: hero is null (Java NPE'd at "
			"hero.buff, LostBackpack.java:49)");
	}

	// Java (:49-51).
	spd::Ref<actors::buffs::Buff> const lostInventory =
		hero->buff(kLostInventoryName);
	if (lostInventory != nullptr) {
		lostInventory->detach();
	}

	// Java (:53): MagicalHolster holster =
	//     hero.belongings.getItem(MagicalHolster.class);
	bags::MagicalHolster* holster = nullptr;
	{
		const spd::Ref<Item> holsterItem =
			hero->belongings.getItem(kMagicalHolsterName);
		if (holsterItem != nullptr) {
			holster = static_cast<bags::MagicalHolster*>(holsterItem.get());
		}
	}

	// Java (:54-74): for (Item i : hero.belongings).
	for (actors::hero::Belongings::ItemIterator it =
	         hero->belongings.iterator();
	     it.hasNext();) {
		const spd::Ref<Item> i = it.next();

		if (i->keptThroughLostInventory()) {
			// don't reactivate, was previously activated
			i->keptThoughLostInvent = false;
		} else {
			if (i->isInstanceOf(kEquipableItemName) && i->isEquipped(hero)) {
				static_cast<EquipableItem*>(i.get())->activate(hero);
			} else if (i->isInstanceOf(kCloakOfShadowsName) &&
			           hero->hasTalent(actors::hero::Talent::LIGHT_CLOAK)) {
				// Java casts to CloakOfShadows, but activate() is
				// EquipableItem's virtual method; the cast would only
				// restate the class check above.
				static_cast<EquipableItem*>(i.get())->activate(hero);
			} else if (i->isInstanceOf(kHolyTomeName) &&
			           hero->hasTalent(actors::hero::Talent::LIGHT_READING)) {
				static_cast<EquipableItem*>(i.get())->activate(hero);
			} else if (i->isInstanceOf(kWandName)) {
				wands::Wand* const wand = static_cast<wands::Wand*>(i.get());
				if (holster != nullptr && holster->contains(i.get())) {
					wand->charge(hero,
					             bags::MagicalHolster::HOLSTER_SCALE_FACTOR);
				} else {
					wand->charge(hero);
				}
			} else if (i->isInstanceOf(kMagesStaffName)) {
				static_cast<weapon::melee::MagesStaff*>(i.get())
					->applyWandChargeBuff(hero);
			}
		}
	}

	// Java (:76).
	hero->updateHT(false);

	// Java (:78).
	Item::updateQuickslot();

	// Java: Sample.INSTANCE.play(Assets.Sounds.DEWDROP); -- audio only.

	// Java (:80).
	hero->spendAndNext(pickupDelay());

	// Java: GameScene.pickUp(this, pos); -- the toolbar animation only
	// (GameScene.java:1282-1284); the headless port has no toolbar.
	(void)pos;

	// Java: ((HeroSprite)hero.sprite).updateArmor(); -- the port does not
	// downcast the hero's sprite here yet; a headless hero has no sprite
	// (Java's own no-op state), a real one refuses.
	if (hero->sprite != nullptr) {
		unportedMethod("LostBackpack::doPickUp(updateArmor)", "HeroSprite");
	}

	// Java: Notes.remove(Notes.Landmark.LOST_PACK); -- Notes is unported.

	return true;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* LostBackpack::javaClassName() const {
	return kName;
}

const messages::MessageClass* LostBackpack::staticMessageClass() {
	static const messages::MessageClass kLostBackpackClass{
		kName, Item::staticMessageClass()};
	return &kLostBackpackClass;
}

const messages::MessageClass* LostBackpack::messageClass() const {
	return staticMessageClass();
}

bool LostBackpack::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredLostBackpack = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.LostBackpack",
	LostBackpack);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
