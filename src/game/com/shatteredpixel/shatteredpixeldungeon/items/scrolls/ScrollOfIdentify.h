// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfIdentify (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   ScrollOfIdentify.java (87 lines)
// for the headless item core:
//
//   * the instance initializer (:36-42): bones = true (icon is an unported
//     asset id);
//   * usableOnItem() (:44-47): only unidentified items may be selected;
//   * onItemSelected() (:49-55) minus the Identification particle effect;
//   * IDItem() (:57-81): item.identify() plus the unported hooks;
//   * value() (:83-86): 30 * quantity once known, Scroll's price otherwise.
//
// INVENTORYSCROLL: Java's direct superclass is InventoryScroll, an abstract
// UI base (WndBag item selector, WndOptions cancellation, Sample) that the
// item converter skips as an abstract base class. This port therefore derives
// straight from Scroll and carries only the members ScrollOfIdentify uses.
// messageClass()/isInstanceOf() still model the REAL Java chain, including
// InventoryScroll, because Messages resolution and class identity are defined
// by it.
//
// WHAT IS A LOUD STUB / NOT PORTED:
//   * doRead() -- InventoryScroll (:39-50) detaches the scroll from the
//     backpack and opens the WndBag selector. Bag and GameScene.selectItem
//     are unported; the identify-by-use head is real, then the port refuses.
//   * onItemSelected()'s Identification effect -- the sprite/particle layer
//     is unported (rendering only, so it is skipped like the other
//     visual-only calls); IDItem() still runs.
//   * IDItem()'s ShardOfOblivion branch -- the trinket is unported, and with
//     no trinket equipped passiveIDDisabled() is false (the same rule
//     Wand.cpp/Ring.cpp document), so the setIDReady() branch is unreachable.
//     GLog and Badges.validateItemLevelAquired() are UI/achievement hooks
//     with no headless state: skipped, not faked.
//
// BUNDLE: ScrollOfIdentify adds no save keys (Item's format is the whole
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

class ScrollOfIdentify : public Scroll {
public:
	const char* javaClassName() const override;

	// Java (:36-42).
	ScrollOfIdentify();
	~ScrollOfIdentify() override = default;

	// Java (:44-47). protected in Java; public here so callers and tests can
	// reach it (the same rule Ring::buff follows).
	virtual bool usableOnItem(Item& item) const;

	// Java (:49-55). protected/abstract in Java; public here.
	virtual void onItemSelected(Item& item);

	// Java (:57-81).
	static void IDItem(Item& item);

	// Java InventoryScroll (:38-50). LOUD STUB at the selector.
	void doRead() override;

	// Java (:83-86).
	int value() override;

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
