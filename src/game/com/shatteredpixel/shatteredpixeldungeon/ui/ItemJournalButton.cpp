// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.ItemJournalButton.
// See ItemJournalButton.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemJournalButton.h"

#include <utility>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

// JVM binary names for the `instanceof` checks (no RTTI in the port).
constexpr const char* kEquipableItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
constexpr const char* kWand =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
constexpr const char* kTrinket =
    "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket";

// The registry entry of Notes.CustomRecord (Java: Notes.CustomRecord.class).
const spd::Class* customRecordClass() {
	return spd::findClass(
	    "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$"
	    "CustomRecord");
}

// Java: Messages.get(CustomNoteButton.class, ...). UI classes are not in the
// save registry, so the message class is spelled here; the superclass chain is
// reduced to null (documented in CustomNoteButton.cpp too).
const messages::MessageClass* customNoteMessageClass() {
	static const messages::MessageClass cls = {
	    "com.shatteredpixel.shatteredpixeldungeon.ui.CustomNoteButton",
	    nullptr};
	return &cls;
}

// Java: private static void addNote( Window parentWindow,
//     Notes.CustomRecord note, String promptTitle, String prompttext ).
// File-local because its parameter type belongs to Notes.h. Unused until
// WndTextInput lands (the call site is a TODO), hence maybe_unused.
[[maybe_unused]] void addNote(Window* parentWindow,
                              spd::Ref<journal::Notes::CustomRecord> note,
                              const std::string& promptTitle,
                              const std::string& prompttext) {
	(void)parentWindow;
	(void)note;
	(void)promptTitle;
	(void)prompttext;
	// TODO(WndTextInput): Java opens a WndTextInput whose onSelect() adds the
	// note, edits its text, hides the parent windows and re-opens the journal.
	// windows.WndTextInput is not ported.
	spd::javaLog("ItemJournalButton.addNote: WndTextInput is not ported");
}

}  // namespace

// Java: public ItemJournalButton( Item item, Window parentWnd ) (:40-44)
ItemJournalButton::ItemJournalButton(spd::Ref<items::Item> itemArg,
                                     Window* parentWndArg)
    : IconButton(ui::get(Icons::JOURNAL)),
      item(std::move(itemArg)),
      parentWnd(parentWndArg) {
	// Java's constructor chain already ran createChildren(); init() is the
	// C++ stand-in (see the header note).
	init();
}

// Java: @Override protected void onClick() (:46-50)
void ItemJournalButton::onClick() {
	customNote();
}

// Java: private void customNote() (:52-82)
void ItemJournalButton::customNote() {
	if (item == nullptr) return;

	spd::Ref<journal::Notes::CustomRecord> note;

	// Java: if (item instanceof EquipableItem || item instanceof Wand ||
	//             item instanceof Trinket) note =
	//             Notes.findCustomRecord(item.customNoteID);
	if (item->isInstanceOf(kEquipableItem) || item->isInstanceOf(kWand) ||
	    item->isInstanceOf(kTrinket)) {
		note = journal::Notes::findCustomRecord(item->customNoteID);
	} else {
		// Java: Notes.findCustomRecord( item.getClass() ). The class is the
		// registry entry here; an unregistered class has no record.
		const spd::Class* cls = spd::findClass(item->javaClassName());
		if (cls != nullptr) {
			note = journal::Notes::findCustomRecord(cls);
		}
	}

	if (note == nullptr) {
		const spd::Class* recordClass = customRecordClass();
		if (recordClass == nullptr) {
			spd::javaLog("ItemJournalButton.customNote: Notes$CustomRecord is "
			             "not registered");
			return;
		}

		if (journal::Notes::getRecords(recordClass).size() >=
		    journal::Notes::customRecordLimit()) {
			// Java: GameScene.show(new WndTitledMessage(Icons.INFO.get(),
			//     Messages.get(CustomNoteButton.class, "limit_title"),
			//     Messages.get(CustomNoteButton.class, "limit_text")));
			auto wnd = spd::makeRef<windows::WndTitledMessage>(
			    ui::get(Icons::INFO),
			    messages::Messages::get(customNoteMessageClass(),
			                            "limit_title")
			        .str(),
			    messages::Messages::get(customNoteMessageClass(), "limit_text")
			        .str());
			scenes::GameScene::show(wnd);
		} else {
			// TODO(WndTextInput): Java creates a Notes.CustomRecord for the
			// item (instance-keyed for EquipableItem/Wand/Trinket,
			// class-keyed otherwise), calls assignID(), stores the id on the
			// item and opens WndTextInput via addNote(). WndTextInput is not
			// ported.
		}
	} else {
		// TODO(WndJournalItem): Java opens
		// `new CustomNoteButton.CustomNoteWindow(note, parentWnd)`.
		// CustomNoteWindow extends windows.WndJournalItem, which is not
		// ported.
		(void)parentWnd;
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
