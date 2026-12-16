// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.CustomNoteButton (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   CustomNoteButton.java
//
// WHAT THIS IS: the "+" button that starts custom-note creation. It checks the
// note limit, then walks a small window flow (note type -> depth / inventory
// item / item type) before a text prompt creates the note. It also owns the
// window that edits an existing note.
//
// PORTED
//   * the outer button: constructor, onClick() limit check, hoverText();
//   * WndNoteTypeSelect (a WndOptions), WndDepthSelect and WndItemtypeSelect
//     (both WndTitledMessage), including the item visual comparator.
//
// SEAMS / TODOs (each names the missing Java class at its call site)
//   * addNote() opens windows.WndTextInput -- not ported; it logs instead.
//   * CustomNoteWindow extends windows.WndJournalItem -- not ported, so the
//     nested class is omitted (see ItemJournalButton.cpp for the caller seam).
//   * itemSelector is a WndBag.ItemSelector -- WndBag is not ported, so the
//     field is omitted and WndNoteTypeSelect's "new_inv" branch is a TODO.
//   * WndNoteTypeSelect's static NOTE_SELECT_INSTANCE is a raw borrow here:
//     the scene owns the window (the same ownership decision as
//     TargetHealthIndicator::instance).
//
// NAME NOTE: every Java field name is kept; no field collides with a method.
#pragma once

#include <string>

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

class CustomNoteButton : public IconButton {
public:
	// Java: public CustomNoteButton() (:53-58)
	CustomNoteButton();

	// Java: @Override protected String hoverText() (:75-78). Button has no
	// hover hook in the C++ port, so this is a plain method (the MenuPane
	// convention).
	std::string hoverText();

protected:
	// Java: @Override protected void onClick() (:60-73)
	void onClick() override;

private:
	// Java: private class WndNoteTypeSelect extends WndOptions (:82-121)
	class WndNoteTypeSelect;
	// Java: private class WndDepthSelect extends WndTitledMessage (:123-156)
	class WndDepthSelect;
	// Java: private static class WndItemtypeSelect extends WndTitledMessage
	// (:203-254)
	class WndItemtypeSelect;

	// Java: private static WndNoteTypeSelect NOTE_SELECT_INSTANCE;
	static WndNoteTypeSelect* NOTE_SELECT_INSTANCE;

	// Java: private static Comparator<Item> itemVisualcomparator (:257-271).
	// A function instead of a Comparator object.
	static int itemVisualComparator(const spd::Ref<items::Item>& i1,
	                                const spd::Ref<items::Item>& i2);
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
