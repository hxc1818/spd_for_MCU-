// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// InventoryScroll (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   InventoryScroll.java (148 lines)
// for the headless item core:
//
//   * identifiedByUse (:36), the static flag the selector flow keeps;
//   * doRead() (:38-50): the identify-on-first-use head, then the selector;
//   * preferredBag (:89), usableOnItem() (:91-93), the abstract
//     onItemSelected() (:95) and the anonymous WndBag.ItemSelector's logic
//     (:97-147), kept as plain methods exactly like InventoryStone's;
//   * the nested WndConfirmCancel (:56-83) reduced to its non-UI logic:
//     confirmCancelation() opens the window (unported) and
//     onCancelSelected(index) is its onSelect switch.
//
// THE SELECTOR: Java's `WndBag.ItemSelector itemSelector` is an anonymous
// inner class of a UI type that is not ported (WndBag belongs to the window
// layer). Its non-UI methods are kept as plain methods here:
//   textPrompt()      -> inventoryTitle()
//   itemSelectable(i) -> usableOnItem(i)
//   onSelect(i)       -> the curItem instanceof InventoryScroll guard, the
//                        identify-on-use detach bookkeeping, onItemSelected()
//                        dispatch, readAnimation() and the cancel branches.
// The interface's preferredBag() is NOT reintroduced as a method because the
// class already has the field of that name (C++ cannot have both spellings);
// the field is what a future selector reads.
//
// TEST SEAM: GameScene.selectItem(itemSelector) is the UI call the port cannot
// make. setSelectItemHookForTest() installs a hook that receives the selector
// (the InventoryScroll) instead, so a test can drive doRead()'s bookkeeping
// and then call onSelect() itself; without a hook selectItem() refuses loudly.
//
// WHAT IS A LOUD STUB:
//   * selectItem() -- GameScene.selectItem and WndBag.
//   * confirmCancelation() -- GameScene.show and WndOptions.
//   * onSelect()'s `curItem = detach(curUser.belongings.backpack)`: Item's
//     detach ends in the loud detachAll() stub. The assignment is skipped (the
//     same policy as the sibling scrolls' doRead): Item::execute already set
//     curItem to this scroll, which is the same object when quantity == 1.
//
// BUNDLE: InventoryScroll adds no save keys (Item's format is the whole item).
#pragma once

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

// Java: public abstract class InventoryScroll extends Scroll
// (InventoryScroll.java:34). Abstract in Java and here: onItemSelected() is
// pure virtual.
class InventoryScroll : public Scroll {
public:
	InventoryScroll() = default;
	~InventoryScroll() override = default;

	// Java (:38-50). The identify head is real; the selector call needs the
	// test hook or refuses.
	void doRead() override;

	// Java (:52-54) + WndConfirmCancel (:56-83). LOUD STUB: the window.
	void confirmCancelation();

	// Java WndConfirmCancel.onSelect (:66-77), as a plain method: index 0
	// spends the read time and clears identifiedByUse, index 1 reopens the
	// selector. Java's switch has no other case.
	void onCancelSelected(int32_t index);

	// Java (:92-95): the selector's textPrompt().
	spd::String textPrompt();

	// Java (:110-113): the selector's itemSelectable(Item).
	bool itemSelectable(Item& item);

	// Java (:115-147): the selector's onSelect(Item). `item` may be null
	// (WndBag passes null when the window is cancelled), like Java.
	void onSelect(Item* item);

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Test seam: installed hook receives the selector instead of WndBag.
	typedef void (*SelectItemHook)(InventoryScroll&);
	static void setSelectItemHookForTest(SelectItemHook hook);

protected:
	// Java (:84-86). Protected like Java; itemSelectable() and subclasses
	// call it.
	virtual bool usableOnItem(Item& item);

	// Java (:95): protected abstract void onItemSelected(Item item).
	virtual void onItemSelected(Item& item) = 0;

	// Java (:36): protected static boolean identifiedByUse = false;
	static bool identifiedByUse;

	// Java (:89): protected Class<? extends Bag> preferredBag = null;
	// The registry entry is the port's Class (compat/Bundle.h).
	const spd::Class* preferredBag = nullptr;

	// Java (:78-80): private String inventoryTitle().
	spd::String inventoryTitle();

	// Java: GameScene.selectItem(itemSelector). The hook replaces the UI.
	void selectItem();
};

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
