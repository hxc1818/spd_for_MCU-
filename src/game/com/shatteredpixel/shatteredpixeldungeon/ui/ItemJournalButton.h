// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.ItemJournalButton (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   ItemJournalButton.java
//
// WHAT THIS IS: the journal icon shown next to an item. Clicking it looks up
// (or creates) the item's custom note and opens the note window.
//
// PORT NOTES
//   * Java's `item.getClass()` lookup becomes the registry entry from
//     spd::findClass(item.javaClassName()) (-fno-rtti).
//   * The "note exists" branch opens the real
//     CustomNoteButton.CustomNoteWindow (windows.WndJournalItem is ported).
//   * addNote() opens the real windows.WndTextInput.
//   * Java's `parentWindow instanceof WndUseItem` cannot be a virtual check
//     without RTTI, so the constructor takes an optional typed parent that
//     WndUseItem passes explicitly (the WndInfoItem::useItemLayout pattern).
//   * IconButton's Java constructor runs createChildren(); the port calls
//     init() in the constructor body (fully constructed there), the same
//     pattern as Tooltip.
//
// NAME NOTE: `item` has no same-named method in this class, so the Java field
// names are kept.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
}  // namespace items
namespace windows {
class WndUseItem;
}  // namespace windows

namespace ui {

class Window;

class ItemJournalButton : public IconButton {
public:
	// Java: public ItemJournalButton( Item item, Window parentWnd )
	// The third argument is port-only (Java's `instanceof WndUseItem`).
	ItemJournalButton(spd::Ref<items::Item> itemArg, Window* parentWndArg,
	                  windows::WndUseItem* parentUseItemArg = nullptr);

protected:
	// Java: @Override protected void onClick()
	void onClick() override;

private:
	// Java: private void customNote()
	void customNote();

	// Java fields.
	spd::Ref<items::Item> item;
	Window* parentWnd = nullptr;
	// Port-only: typed parent for Java's `parentWindow instanceof WndUseItem`.
	windows::WndUseItem* parentUseItem = nullptr;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
