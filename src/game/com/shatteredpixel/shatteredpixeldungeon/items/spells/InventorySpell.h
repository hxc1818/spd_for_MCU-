// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// InventorySpell (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/spells/
//   InventorySpell.java (95 lines), mirroring the wave-29
//   items/scrolls/InventoryScroll.{h,cpp} pattern:
//
//   * onCast() (:26-28) -> the inventory-selector seam;
//   * inventoryTitle() (:30-32), preferredBag (:34), usableOnItem()
//     (:36-38) and the abstract onItemSelected() (:40);
//   * the anonymous WndBag.ItemSelector's logic (:42-94) as plain methods:
//     textPrompt(), itemSelectable() and onSelect().
//
// THE SELECTOR: WndBag is the unported window layer. setSelectItemHookForTest()
// installs a hook that receives the selector (this spell) instead of the UI; a
// test can then call onSelect() itself. Without a hook selectItem() refuses
// loudly.
//
// WHAT IS A LOUD STUB / NOT PORTED:
//   * `curItem = detach(curUser.belongings.backpack)` -- Item::detach ends in
//     the loud detachAll() stub at quantity 1, so the assignment is skipped
//     (Item::execute already set curItem to this spell, the same object when
//     quantity == 1).
//   * curUser.sprite.operate() -- the sprite layer refuses for a real sprite.
//   * Sample READ, Catalog.countUse -- audio and the journal.
//
// BUNDLE: InventorySpell adds no save keys (Item's format is the whole item).
#pragma once

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Spell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

// Java: public abstract class InventorySpell extends Spell
// (InventorySpell.java:23). Abstract in Java and here: onItemSelected() is
// pure virtual.
class InventorySpell : public Spell {
public:
	InventorySpell() = default;
	~InventorySpell() override = default;

	// Java (:44-47): the selector's textPrompt().
	spd::String textPrompt();

	// Java (:49-52): the selector's itemSelectable(Item).
	bool itemSelectable(Item& item);

	// Java (:54-94): the selector's onSelect(Item). `item` may be null (WndBag
	// passes null when the window is cancelled), like Java.
	void onSelect(Item* item);

	// Test seam: the installed hook receives the selector instead of WndBag.
	typedef void (*SelectItemHook)(InventorySpell&);
	static void setSelectItemHookForTest(SelectItemHook hook);

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:26-28).
	void onCast(actors::hero::Hero& hero) override;

	// Java (:36-38). Protected like Java; itemSelectable() and subclasses
	// call it.
	virtual bool usableOnItem(Item& item);

	// Java (:40): protected abstract void onItemSelected(Item item).
	virtual void onItemSelected(Item& item) = 0;

	// Java (:34): protected Class<? extends Bag> preferredBag = null;
	// The registry entry is the port's Class (compat/Bundle.h).
	const spd::Class* preferredBag = nullptr;

	// Java: GameScene.selectItem(itemSelector). The hook replaces the UI.
	// Protected because Java's itemSelector field is protected: a sibling
	// spell (Recycle) reopens another instance's selector.
	void selectItem();

private:
	// Java (:30-32): private String inventoryTitle().
	spd::String inventoryTitle();
};

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
