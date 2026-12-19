// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfEnchantment (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfEnchantment.java (268 lines) for the headless item core:
//
//   * the instance initializer (:47-53): unique = true and talentFactor = 2f
//     are real; icon is an unported asset id;
//   * doRead() (:57-68): the identify-on-first-use head, then the selector;
//   * enchantable(Item) (:70-73): the Weapon/Armor + upgradable/SpiritBow rule;
//   * the anonymous WndBag.ItemSelector's non-UI methods (:89-173):
//     textPrompt(), itemSelectable() and onSelect() -- the weapon/armor
//     branches open the real WndEnchantSelect/WndGlyphSelect windows
//     (windows/), and the cancel branch is confirmCancelation();
//   * confirmCancelation()'s WndConfirmCancel switch as onCancelSelected()
//     (:75-87, :175-199).
//
// THE SELECTOR: GameScene.selectItem(itemSelector) is the real WndBag flow;
// setSelectItemHookForTest() still lets a test receive the scroll instead.
// confirmCancelation() shows the real WndOptions.
//
// PORT NOTES / SEAMS
//   * curItem = detach(curUser.belongings.backpack) in the weapon/armor
//     branches is skipped, like the sibling scrolls;
//   * the nested WndEnchantSelect/WndGlyphSelect/WndConfirmCancel windows live
//     in windows/WndEnchantSelect.* and windows/WndGlyphSelect.* (Java nests
//     them here). They are UI, not Bundlables, so they have no registry entry.
//   * currentItem()/currentUser() below are port-only: the standalone windows
//     are Java's nested classes and read Item's protected static
//     curItem/curUser directly.
//
// BUNDLE: ScrollOfEnchantment adds no save keys.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace hero {
class Hero;
}  // namespace hero
}  // namespace actors

namespace items {
namespace scrolls {
namespace exotic {

class ScrollOfEnchantment : public ExoticScroll {
public:
	const char* javaClassName() const override;

	// Java (:47-53).
	ScrollOfEnchantment();
	~ScrollOfEnchantment() override = default;

	// Java (:57-68).
	void doRead() override;

	// Java (:70-73). public static in Java.
	static bool enchantable(Item& item);

	// Java (:91-93): the selector's textPrompt().
	spd::String textPrompt();

	// Java (:110-113): the selector's itemSelectable(Item).
	bool itemSelectable(Item& item);

	// Java (:115-170): the selector's onSelect(Item). `item` may be null
	// (WndBag passes null when the window is cancelled), like Java.
	void onSelect(Item* item);

	// Java WndConfirmCancel.onSelect (:66-77 in InventoryScroll's sibling,
	// :75-87 here): the non-UI switch. index 0 spends the read turn and
	// clears identifiedByUse; index 1 reopens the selector.
	void onCancelSelected(int32_t index);

	// Java (:75-87): shows the real WndOptions.
	void confirmCancelation();

	// Port-only accessors for the standalone selector windows: Java's nested
	// WndEnchantSelect/WndGlyphSelect/WndConfirmCancel read Item's protected
	// static curItem/curUser directly.
	static spd::Ref<Item> currentItem();
	static actors::hero::Hero* currentUser();

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Test seam: installed hook receives the scroll instead of WndBag.
	typedef void (*SelectItemHook)(ScrollOfEnchantment&);
	static void setSelectItemHookForTest(SelectItemHook hook);

protected:
	// Java (:55): protected static boolean identifiedByUse = false;
	static bool identifiedByUse;

	// Java: GameScene.selectItem(itemSelector). The hook replaces the UI.
	void selectItem();

private:
	// Java WndOptions.onSelect index 1: GameScene.selectItem(itemSelector).
	static SelectItemHook selectItemHook;
};

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
