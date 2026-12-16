// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndQuickBag (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndQuickBag.java
//
// WHAT THIS IS: the quick inventory popup above the toolbar -- a compact grid
// of 16x20 InventorySlots for the hero's usable items (or one bag's), with the
// equipped items first and Generator's category order after that, sized to fit
// the screen.
//
// PORT NOTES / SEAMS
//   * The static `bag` field is a Bag* (Java keeps an Item reference).
//   * QuickSlotButton and WndUseItem are ported: the out-of-inventory click
//     and the long click open WndUseItem, and targeting calls
//     QuickSlotButton::useTargeting().
//   * GameScene.uiCamera is not a separate camera in the port; PixelScene's
//     uiCamera stands in for it.
//   * Java's Comparator<Item> is a static compare function here (no
//     java.util.Comparator type in C++).
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
namespace bags {
class Bag;
}  // namespace bags
}  // namespace items

namespace windows {

class WndQuickBag : public ui::Window {
public:
	explicit WndQuickBag(items::bags::Bag* bag);

	// Java: public static final Comparator<Item> quickBagComparator.
	static int quickBagComparator(items::Item& lhs, items::Item& rhs);

	void hide() override;

private:
	class QuickBagSlot;

	// Java: private static Item bag;
	static items::bags::Bag* bag_;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
