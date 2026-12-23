// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. InventoryClericSpell (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/InventoryClericSpell.java (74 lines)
//
// PORTED:
//   * onCast() (:35-58) -> the inventory-selector seam;
//   * inventoryPrompt() (:60-62), preferredBag() (:64-66), usableOnItem()
//     (:68-70) and the abstract onItemSelected() (:72), whose Java nullable
//     Item is an Item* here.
//
// THE SELECTOR: onCast() hands a real WndBag.ItemSelector to
// GameScene::selectItem (the window layer is ported). setSelectItemHookForTest()
// installs a hook that receives the spell, the tome and the hero; a test can
// then call onSelect() itself instead of driving the window.
//
// Headless (no active GameScene) selectItem() simply keeps no selector.
#pragma once

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
namespace artifacts {
class HolyTome;
}  // namespace artifacts
}  // namespace items

namespace actors {
namespace hero {
namespace spells {

// Java: public abstract class InventoryClericSpell extends ClericSpell
// (:32). Abstract in Java and here (onItemSelected is pure virtual).
class InventoryClericSpell : public ClericSpell {
public:
	InventoryClericSpell() = default;
	~InventoryClericSpell() override = default;

	// Java (:35-58).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	// Java (:44-47): the selector's textPrompt().
	spd::String textPrompt();

	// Java (:49-52): the selector's itemSelectable(Item).
	bool itemSelectable(items::Item& item);

	// Java (:54-58): the selector's onSelect(Item). `item` is null when the
	// window is cancelled, like Java.
	void onSelect(items::artifacts::HolyTome& tome, Hero& hero,
	              items::Item* item);

	// Test seam: replaces GameScene.selectItem(itemSelector).
	typedef void (*SelectItemHook)(InventoryClericSpell&,
	                               items::artifacts::HolyTome&, Hero&);
	static void setSelectItemHookForTest(SelectItemHook hook);

	// The Messages chain keeps Java's superclass walk: HolyIntuition ->
	// InventoryClericSpell -> ClericSpell -> Object.
	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:60-62).
	virtual spd::String inventoryPrompt();

	// Java (:64-66): Class<? extends Bag>, null for no preference.
	virtual const spd::Class* preferredBag();

	// Java (:68-70).
	virtual bool usableOnItem(items::Item& item);

	// Java (:72): protected abstract void onItemSelected(HolyTome tome,
	// Hero hero, Item item).
	virtual void onItemSelected(items::artifacts::HolyTome& tome, Hero& hero,
	                            items::Item* item) = 0;

private:
	// Java: GameScene.selectItem(itemSelector). The hook replaces the UI.
	static SelectItemHook selectItemHook;
};

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
