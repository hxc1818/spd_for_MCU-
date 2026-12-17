// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndResurrect
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndResurrect.java
//
// WHAT THIS IS: the ankh revival dialog -- a title, a message, two item slots
// (weapon and armor to keep) and a Continue button. Continue warns through
// WndOptions when a slot is empty, otherwise it resurrects: the ankh is
// detached, the kept items are marked, and the game switches to the
// resurrection InterlevelScene mode.
//
// PORT NOTES / SEAMS
//   * Java's `public static Object instance` is the pending-window marker
//     Dungeon.saveAll() checks. The port shows the window synchronously (no
//     render thread), so the marker is a strong reference to the real window,
//     installed by the creator (Hero::die) and cleared by destroy().
//   * IconTitle is not ported: WndTitledMessage's TextTitleBar renders the
//     title text without the ankh sprite.
//   * RenderedTextBlock is replaced by BitmapText.
//   * ui.ItemButton is not ported. Its child widget, InventorySlot, stands in
//     as the local seam: same item()/clear() surface and button hooks, but the
//     Java item-button chrome is missing.
//   * GameScene.selectItem() and InterlevelScene are not ported: the slot
//     click cannot open the bag selector and resurrect() cannot switch scenes
//     yet (TODOs at both sites).
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Ankh.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/InventorySlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndResurrect : public ui::Window {
public:
	// Java: public static Object instance; -- the pending-resurrect marker.
	// A strong reference here (see the header note): Dungeon::saveAll only
	// compares it with null.
	static spd::Ref<WndResurrect> instance;

	explicit WndResurrect(spd::Ref<items::Ankh> ankh);

	void destroy() override;
	void onBackPressed() override;

protected:
	// Java: protected WndBag.ItemSelector itemSelector.
	spd::Ref<WndBag::ItemSelector> itemSelector;

private:
	class ResurrectItemButton;
	class ItemSelectorImpl;

	void resurrect(spd::Ref<items::Ankh> ankh);

	spd::Ref<ui::InventorySlot> btnItem1;
	spd::Ref<ui::InventorySlot> btnItem2;
	spd::Ref<ui::InventorySlot> btnPressed;

	spd::Ref<ui::RedButton> btnContinue;

	// Java: private static final int WIDTH = 120; BTN_HEIGHT = 20;
	// GAP = 2; BTN_GAP = 10; BTN_SIZE = 36.
	static constexpr int WIDTH = 120;
	static constexpr int BTN_HEIGHT = 20;
	static constexpr float GAP = 2.0f;
	static constexpr float BTN_GAP = 10.0f;
	static constexpr int BTN_SIZE = 36;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
