// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// StoneOfEnchantment (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/stones/
//   StoneOfEnchantment.java (92 lines)
//
// WHAT THIS IS: the InventoryStone that imbues a weapon with an enchantment
// or an armor with a glyph.
//
// PORTED:
//   * the instance initializer (:39-44): preferredBag = Belongings.Backpack
//     and unique = true;
//   * onItemSelected() (:52-80) up to its effect calls: the Talent bookkeeping
//     runs for a non-anonymous stone, then Weapon::enchant() or
//     Armor::inscribe() (both real entries whose own bodies are loud stubs for
//     the unported enchantment/glyph families), then the sprite/Enchanting/GLog
//     tail is guarded exactly like Stylus::inscribe, and useAnimation() (the
//     loud InventoryStone stub) finishes;
//   * value()/energyVal() (:82-90): 30/5 per quantity.
//
// LOUD REFUSAL: usableOnItem() (:46-49) -- ScrollOfEnchantment::enchantable is
// not ported.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/InventoryStone.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

class StoneOfEnchantment : public InventoryStone {
public:
	// Java (:39-44): the instance initializer.
	StoneOfEnchantment();
	~StoneOfEnchantment() override = default;

	// Java (:46-49). LOUD REFUSAL: ScrollOfEnchantment::enchantable.
	bool usableOnItem(Item& item) const override;

	// Java (:51-80).
	void onItemSelected(Item& item) override;

	// Java (:82-85).
	int value() override;
	// Java (:87-90).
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
