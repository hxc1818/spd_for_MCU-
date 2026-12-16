// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndEnergizeItem
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndEnergizeItem.java
//
// WHAT THIS IS: the "energize item" window -- an item description plus one
// button (single item) or two buttons (energize one / energize all). Energizing
// turns an item into energy: in an AlchemyScene it feeds Dungeon.energy,
// otherwise it picks up EnergyCrystal of the item's value.
//
// PORT NOTES / SEAMS
//   * WndBag is forward-declared here (the constructor takes its raw borrow)
//     and fully included by the .cpp, where the ItemSelector lives and
//     openItemSelector() shows the bag. GameScene::selectItem() is still a
//     documented seam, so its WndBag fallback branch is inlined (the
//     WndBlacksmith pattern).
//   * SEAM: AlchemyScene and GLog are not ported. The AlchemyScene branch is a
//     TODO; the EnergyCrystal pickup path is real.
//   * Trinket detection is Item::isInstanceOf (no RTTI), the port's
//     established replacement for `instanceof`.
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndBag;

class WndEnergizeItem : public WndInfoItem {
public:
	// Java: private static final float GAP = 2; BTN_HEIGHT = 18;
	static constexpr float GAP = 2.0f;
	static constexpr int BTN_HEIGHT = 18;

	// Java: public WndEnergizeItem(Item item, WndBag owner)
	WndEnergizeItem(spd::Ref<items::Item> item, WndBag* owner);

	// Java: @Override public void hide()
	void hide() override;

	// Java: public static void energizeAll(Item item)
	static void energizeAll(items::Item& item);
	// Java: public static void energizeOne(Item item)
	static void energizeOne(items::Item& item);

	// Java: public static WndBag openItemSelector(). Shows the WndBag selector
	// and returns the shown window (null when there is no scene).
	static WndBag* openItemSelector();

private:
	static void energize(items::Item& item);

	WndBag* owner_ = nullptr;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
