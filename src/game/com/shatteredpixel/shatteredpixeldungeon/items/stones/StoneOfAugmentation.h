// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// StoneOfAugmentation (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/stones/
//   StoneOfAugmentation.java (177 lines)
//
// WHAT THIS IS: the InventoryStone that opens the augment choice for a weapon
// or armor, plus the two apply() effects behind the window's buttons.
//
// PORTED:
//   * the instance initializer (:43-46): preferredBag = Belongings.Backpack
//     (image is an unported asset id);
//   * apply(Weapon, Weapon.Augment) (:60-70) and apply(Armor, Armor.Augment)
//     (:72-82): the augment assignment is real, then useAnimation() (a loud
//     stub in InventoryStone), ScrollOfUpgrade::upgrade (guarded VFX hook),
//     the backpack detach (Bag limitation, documented) and
//     Talent.onRunestoneUsed;
//   * value()/energyVal() (:84-92): 30/5 per quantity.
//
// LOUD REFUSALS (unported dependencies):
//   * usableOnItem() (:48-51) -- ScrollOfEnchantment::enchantable;
//   * onItemSelected() (:53-58) -- WndAugment, the item window (IconTitle,
//     RenderedTextBlock and the button layout are UI).
//
// value()/energyVal() are real, and the class is registered under its Java
// name.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/InventoryStone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

class StoneOfAugmentation : public InventoryStone {
public:
	// Java (:43-46): the instance initializer.
	StoneOfAugmentation();
	~StoneOfAugmentation() override = default;

	// Java (:48-51). LOUD REFUSAL: ScrollOfEnchantment::enchantable.
	bool usableOnItem(Item& item) const override;

	// Java (:53-58). LOUD REFUSAL: WndAugment.
	void onItemSelected(Item& item) override;

	// Java (:60-70).
	void apply(weapon::Weapon& weapon, weapon::Weapon::Augment augment);
	// Java (:72-82).
	void apply(armor::Armor& armor, armor::Armor::Augment augment);

	// Java (:84-87) / (:89-92).
	int value() override;
	int energyVal() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
