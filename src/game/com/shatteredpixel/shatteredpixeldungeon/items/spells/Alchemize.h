// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// Alchemize (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/spells/
//   Alchemize.java (259 lines) up to the unported window layer:
//
//   * the instance initializer (:47-52): talentChance = 1/OUT_QUANTITY (the
//     image is an unported asset id);
//   * onCast() (:57-59) -> the selector seam;
//   * value()/energyVal() (:61-69);
//   * the anonymous item selector's logic (:108-130): textPrompt(),
//     itemSelectable() and onSelect();
//   * WndAlchemizeItem::consumeAlchemize() (:232-254), the non-UI core of the
//     window.
//
// NOT PORTED: the nested Recipe (Recipe is unported; its OUT_QUANTITY = 8 is
// kept as a documented constant), the static parentWnd (a WndBag, UI-only),
// and WndAlchemizeItem itself (WndInfoItem/RedButton/windows). onSelect()
// refuses loudly at the window; a test drives consumeAlchemize() directly.
// The selector adapter itself is real: textPrompt/itemSelectable run through
// GameScene.selectItem (Shopkeeper::canSell is ported).
//
// BUNDLE: Alchemize adds no save keys (Item's format is the whole item).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Spell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

class Alchemize : public Spell {
public:
	// Java Recipe.OUT_QUANTITY, kept although the nested Recipe is unported.
	static constexpr int32_t OUT_QUANTITY = 8;

	// Java's instance initializer (:47-52).
	Alchemize();
	~Alchemize() override = default;

	// Java (:57-59).
	void onCast(actors::hero::Hero& hero) override;

	// Java (:61-64) / (:66-69). Lower value, as it is very cheap to make.
	int value() override;
	int energyVal() override;

	// Java (:108-110): the selector's textPrompt().
	spd::String textPrompt();

	// Java (:112-116): the selector's itemSelectable(Item).
	bool itemSelectable(Item& item);

	// Java (:118-127): the selector's onSelect(Item). LOUD REFUSAL at the
	// window (its logic is consumeAlchemize()).
	void onSelect(Item* item);

	// Java WndAlchemizeItem.consumeAlchemize() (:232-254).
	void consumeAlchemize();

	// Test seam: replaces GameScene.selectItem(itemSelector).
	typedef void (*SelectItemHook)(Alchemize&);
	static void setSelectItemHookForTest(SelectItemHook hook);

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java: GameScene.selectItem(itemSelector). The hook replaces the UI.
	void selectItem();
};

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
