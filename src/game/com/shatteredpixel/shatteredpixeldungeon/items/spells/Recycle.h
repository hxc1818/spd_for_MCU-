// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// Recycle (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/spells/
//   Recycle.java (117 lines):
//
//   * the instance initializer (:39-45): talentFactor = 2 and
//     talentChance = 1/OUT_QUANTITY;
//   * usableOnItem() (:47-53): the potion (not elixir/brew), scroll, seed,
//     runestone and tipped-dart families;
//   * the reroll loop of onItemSelected() (:55-84) as transmute(), a port-only
//     seam that returns the replacement item. The surrounding side effects
//     (detach, GLog, collect/drop, the transmuting VFX and the follow-up
//     selector) stay in onItemSelected().
//   * value()/energyVal() (:86-94).
//
// NOT PORTED (each at its Java call site in onItemSelected()): the detach from
// the backpack (Item::detach/detachAll are ported; the call site still skips
// it), GLog, the Transmuting/Speck VFX, and the nested Recipe (Recipe is
// unported).
//
// BUNDLE: Recycle adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/InventorySpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

class Recycle : public InventorySpell {
public:
	// Java's instance initializer (:39-45).
	Recycle();
	~Recycle() override = default;

	// Java (:47-53). protected in Java; public here.
	bool usableOnItem(Item& item) override;

	// Java (:55-84).
	void onItemSelected(Item& item) override;

	// Port-only seam: the do/while reroll loop of onItemSelected(), which
	// produces the replacement item. Returns a non-null item.
	spd::Ref<Item> transmute(Item& item);

	// Java (:86-90) / (:92-94).
	int value() override;
	int energyVal() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
