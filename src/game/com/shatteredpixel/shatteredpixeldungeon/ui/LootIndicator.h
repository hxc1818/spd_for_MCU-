// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.LootIndicator
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   LootIndicator.java
//
// WHAT THIS IS: the blue tag that previews the heap under the hero and opens it
// on click. The heap's top item (or a chest/tomb pseudo-item) is drawn in an
// ItemSlot; the tag flashes whenever the shown item or its stack count changes.
//
// PORT NOTES
//   * Java's constructor runs createChildren() through Component. C++ cannot
//     dispatch to a virtual from a constructor, so makeRef + init() (or the
//     create() factory) is the pattern here, exactly like Tag.
//   * ItemSlot's static "virtual item" constants (CHEST, LOCKED_CHEST, TOMB,
//     SKELETON, REMAINS, ...) are ported, so update() switches on the heap type
//     exactly like Java.
//   * Hero.handle(int) is ported (Hero.h) and the slot's click calls it, then
//     advances the hero exactly like Java (:61-67).
//   * Button declares secondaryTooltipAction() virtual and the LootSlot
//     override (SPDAction::WAIT_OR_PICKUP) is wired through the Tooltip layer.
//
// NAME NOTE: Java has the field `slot` and no method of that name, so every
// field keeps its Java spelling.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Tag.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
}
namespace ui {

class ItemSlot;

class LootIndicator : public Tag {
public:
	LootIndicator();

	// makeRef + init().
	static spd::Ref<LootIndicator> create();

	// Java: @Override public void update() (:97-132)
	void update() override;

protected:
	// Java: @Override protected void createChildren() (:45-81)
	void createChildren() override;
	// Java: @Override protected void layout() (:83-95)
	void layout() override;

private:
	// Java's anonymous ItemSlot in createChildren().
	class LootSlot;

	// Java: private ItemSlot slot; (:32)
	spd::Ref<ItemSlot> slot;
	// Java: private Item lastItem = null; (:34)
	spd::Ref<items::Item> lastItem;
	// Java: private int lastQuantity = 0; (:35)
	int lastQuantity = 0;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
