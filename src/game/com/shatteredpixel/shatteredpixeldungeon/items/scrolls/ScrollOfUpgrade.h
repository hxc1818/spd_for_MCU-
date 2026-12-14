// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfUpgrade (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   ScrollOfUpgrade.java (173 lines)
// for the headless item core:
//
//   * the instance initializer (:47-54): unique = true and talentFactor = 2f
//     (icon and preferredBag are unported);
//   * usableOnItem() (:56-59): only items the item itself calls upgradable;
//   * upgradeItem() (:80-147): the real Weapon/Armor/Wand/Ring dispatch, the
//     curse-state branches and the ported Statistics counter;
//   * upgrade()/weakenCurse()/removeCurse() (:149-162) as guarded VFX hooks;
//   * value()/energyVal() (:164-172): 50*quantity / 10*quantity once known,
//     the inherited Scroll price otherwise.
//
// INVENTORYSCROLL: Java's direct superclass is InventoryScroll, an abstract
// UI base (WndBag item selector, WndOptions cancellation, Sample) that the
// item converter skips as an abstract base class. This port therefore derives
// straight from Scroll and carries only the members ScrollOfUpgrade uses.
// messageClass()/isInstanceOf() still model the REAL Java chain, including
// InventoryScroll, because Messages resolution and class identity are defined
// by it (the same reduction ScrollOfIdentify documents).
//
// WHAT IS A LOUD STUB / NOT PORTED:
//   * doRead() -- InventoryScroll (:38-50) detaches the scroll from the
//     backpack and opens the WndBag selector. Bag and GameScene.selectItem
//     are unported; the identify-by-use head is real, then the port refuses.
//   * onItemSelected() (:61-66) -- opens WndUpgrade, which is unported.
//   * reShowSelector() (:68-72) and getSelector() (:74-78) -- both return or
//     refresh a WndBag.ItemSelector. WndBag is unported, so they are not
//     declared; the identifiedByUse bookkeeping they share belongs to that
//     unported flow.
//   * upgrade()/weakenCurse()/removeCurse() -- the sprite emitter particles,
//     GLog and Badges hooks are unported. They are guarded: a headless hero
//     (null sprite) is a no-op, a real sprite refuses loudly.
//   * Degrade.detach(curUser, Degrade.class) in upgradeItem() -- Degrade is
//     unported, so no such buff can be attached; there is nothing to detach.
//   * Badges.validateItemLevelAquired()/validateMageUnlock()/validateClericUnlock()
//     and Catalog.countUse() -- unported achievement/journal hooks.
//     Statistics.upgradesUsed is real and is incremented.
//
// BUNDLE: ScrollOfUpgrade adds no save keys (Item's format is the whole
// item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

class ScrollOfUpgrade : public Scroll {
public:
	const char* javaClassName() const override;

	// Java (:47-54).
	ScrollOfUpgrade();
	~ScrollOfUpgrade() override = default;

	// Java (:56-59). protected in Java; public here so callers and tests can
	// reach it (the same rule ScrollOfIdentify follows).
	virtual bool usableOnItem(Item& item) const;

	// Java (:61-66). protected/abstract in Java; public here. LOUD STUB at
	// the WndUpgrade window.
	virtual void onItemSelected(Item& item);

	// Java (:80-147). Returns the upgraded item (Java reassigns `item`; every
	// ported upgrade() override returns *this, so the reference is unchanged).
	Item& upgradeItem(Item& item);

	// Java (:149-162). Guarded VFX hooks: the particle emitters are unported,
	// and a headless hero has no sprite.
	static void upgrade(actors::hero::Hero* hero);
	static void weakenCurse(actors::hero::Hero* hero);
	static void removeCurse(actors::hero::Hero* hero);

	// C++ hides the inherited Item::upgrade() overloads behind a same-named
	// static member; this keeps them visible, exactly like Java.
	using Item::upgrade;

	// Java InventoryScroll (:38-50). LOUD STUB at the selector.
	void doRead() override;

	// Java (:164-167).
	int value() override;
	// Java (:169-172).
	int energyVal() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
