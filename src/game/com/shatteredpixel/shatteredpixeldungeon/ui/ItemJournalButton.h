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
// PORT NOTES / SEAMS
//   * Java's `item.getClass()` lookup becomes the registry entry from
//     spd::findClass(item.javaClassName()) (-fno-rtti).
//   * The "note exists" branch opens CustomNoteButton.CustomNoteWindow, which
//     extends windows.WndJournalItem -- not ported. The branch is a documented
//     TODO.
//   * addNote() opens windows.WndTextInput, which is not ported; the helper is
//     a documented TODO that logs instead of opening a window.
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

namespace ui {

class Window;

class ItemJournalButton : public IconButton {
public:
	// Java: public ItemJournalButton( Item item, Window parentWnd )
	ItemJournalButton(spd::Ref<items::Item> itemArg, Window* parentWndArg);

protected:
	// Java: @Override protected void onClick()
	void onClick() override;

private:
	// Java: private void customNote()
	void customNote();

	// Java fields.
	spd::Ref<items::Item> item;
	Window* parentWnd = nullptr;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
