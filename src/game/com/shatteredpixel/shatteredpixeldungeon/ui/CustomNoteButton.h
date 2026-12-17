// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.CustomNoteButton (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   CustomNoteButton.java
//
// WHAT THIS IS: the "+" button that starts custom-note creation. It checks the
// note limit, then walks a small window flow (note type -> depth / inventory
// item / item type) through a WndTextInput prompt that creates the note. It
// also owns the window that edits an existing note.
//
// PORTED
//   * the outer button: constructor, onClick() limit check, hoverText();
//   * WndNoteTypeSelect (a WndOptions), WndDepthSelect and WndItemtypeSelect
//     (both WndTitledMessage), including the item visual comparator;
//   * addNote() through the ported WndTextInput, and CustomNoteWindow
//     (extended from the ported WndJournalItem).
//
// SEAMS / TODOs (each names the missing Java class at its call site)
//   * itemSelector is a WndBag.ItemSelector and its branch needs
//     GameScene::selectItem(), which the GameScene port does not expose, so
//     WndNoteTypeSelect's "new_inv" branch stays a TODO.
//   * CustomNoteWindow's parent checks use port-only typed parameters instead
//     of Java's `instanceof` (-fno-rtti).
//   * WndNoteTypeSelect's static NOTE_SELECT_INSTANCE is a raw borrow here:
//     the scene owns the window (the same ownership decision as
//     TargetHealthIndicator::instance).
//
// NAME NOTE: every Java field name is kept; no field collides with a method.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournalItem.h"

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

class CustomNoteButton : public IconButton {
public:
	// Java: public CustomNoteButton() (:53-58)
	CustomNoteButton();

	// Java: @Override protected String hoverText() (:75-78). Button has no
	// hover hook in the C++ port, so this is a plain method (the MenuPane
	// convention).
	std::string hoverText() override;

	// Java: public static class CustomNoteWindow extends WndJournalItem
	// (:273-380).
	class CustomNoteWindow : public windows::WndJournalItem {
	public:
		// Port-only typed parents: Java checks `parentWindow instanceof
		// WndUseItem` / `WndJournal` (-fno-rtti).
		CustomNoteWindow(spd::Ref<journal::Notes::CustomRecord> rec,
		                 Window* parentWindow,
		                 windows::WndUseItem* parentUseItem = nullptr,
		                 bool parentIsJournal = false);

	protected:
		// Java: @Override protected boolean useHighlighting() (:378-381)
		bool useHighlighting() override;

	private:
		spd::Ref<journal::Notes::CustomRecord> rec_;
		Window* parentWindow_ = nullptr;
		windows::WndUseItem* parentUseItem_ = nullptr;
		bool parentIsJournal_ = false;
	};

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

	// Java: private static void addNote( Window parentWindow,
	//     Notes.CustomRecord note, String promptTitle, String prompttext )
	static void addNote(Window* parentWindow,
	                    spd::Ref<journal::Notes::CustomRecord> note,
	                    const std::string& promptTitle,
	                    const std::string& prompttext);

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
