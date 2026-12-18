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
// INVENTORYSCROLL: Java's direct superclass is InventoryScroll, the abstract
// base carrying the WndBag item selector, the WndOptions cancellation and the
// identify-by-use detach. It is real since Wave 56 lane A, so this class
// derives from it and inherits doRead() exactly like Java (the
// messageClass()/isInstanceOf() chain still models the same Java types).
//
// WHAT IS A LOUD STUB / NOT PORTED:
//   * onItemSelected()'s Identification effect -- the sprite/particle layer
//     is unported (rendering only, so it is skipped like the other
//     visual-only calls); IDItem() still runs.
//   * IDItem()'s ShardOfOblivion branch -- the trinket is unported, and with
//     no trinket equipped passiveIDDisabled() is false (the same rule
//     Wand.cpp/Ring.cpp document), so the setIDReady() branch is unreachable.
//     Badges.validateItemLevelAquired() is an achievement hook with no
//     headless state: skipped, not faked.
//
// BUNDLE: ScrollOfIdentify adds no save keys (Item's format is the whole
// item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/InventoryScroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

class ScrollOfIdentify : public InventoryScroll {
public:
	const char* javaClassName() const override;

	// Java (:36-42).
	ScrollOfIdentify();
	~ScrollOfIdentify() override = default;

	// Java (:44-47). protected in Java; public here so callers and tests can
	// reach it (the same rule Ring::buff follows).
	bool usableOnItem(Item& item) override;

	// Java (:49-55). protected in Java; public here.
	void onItemSelected(Item& item) override;

	// Java (:57-81).
	static void IDItem(Item& item);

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
