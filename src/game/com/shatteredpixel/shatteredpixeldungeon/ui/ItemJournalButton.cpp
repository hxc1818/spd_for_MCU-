// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.ItemJournalButton.
// See ItemJournalButton.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemJournalButton.h"

#include <functional>
#include <string>
#include <utility>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CustomNoteButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTextInput.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUseItem.h"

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

// Java: Messages.get(CustomNoteButton.CustomNoteWindow.class, ...).
const messages::MessageClass* customNoteWindowMessageClass() {
	static const messages::MessageClass cls = {
	    "com.shatteredpixel.shatteredpixeldungeon.ui.CustomNoteButton$"
	    "CustomNoteWindow",
	    nullptr};
	return &cls;
}

// Java's anonymous WndTextInput in addNote(): the positive action passes the
// entered text to the callback.
class NoteInputWindow : public windows::WndTextInput {
public:
	NoteInputWindow(const std::string& title, const std::string& body,
	                std::function<void(const std::string&)> onConfirmed)
	    : WndTextInput(
	          title, body, "", 50, false,
	          messages::Messages::get(customNoteWindowMessageClass(),
	                                  "confirm")
	              .str(),
	          messages::Messages::get(customNoteWindowMessageClass(), "cancel")
	              .str()),
	      onConfirmed_(std::move(onConfirmed)) {}

	void onSelect(bool positive, const std::string& text) override {
		if (positive && !text.empty() && onConfirmed_) {
			onConfirmed_(text);
		}
	}

private:
	std::function<void(const std::string&)> onConfirmed_;
};

// Java: private static void addNote( Window parentWindow,
//     Notes.CustomRecord note, String promptTitle, String prompttext ).
void addNote(Window* parentWindow, windows::WndUseItem* parentUseItem,
             spd::Ref<journal::Notes::CustomRecord> note,
             const std::string& promptTitle, const std::string& prompttext) {
	// The WndTextInput hides itself after onSelect(), so this callback never
	// destroys the window that is running it.
	scenes::GameScene::show(spd::makeRef<NoteInputWindow>(
	    promptTitle, prompttext,
	    [parentWindow, parentUseItem, note](const std::string& text) {
		    journal::Notes::add(note);
		    note->editText(spd::String(text), spd::String());
		    ui::Window* useOwner =
		        parentUseItem != nullptr ? parentUseItem->owner : nullptr;
		    spd::Ref<items::Item> useItem =
		        parentUseItem != nullptr ? parentUseItem->item : nullptr;
		    if (parentWindow != nullptr) {
			    parentWindow->hide();
		    }
		    if (parentUseItem != nullptr) {
			    // Java: GameScene.show(new WndUseItem(owner, item)).
			    scenes::GameScene::show(
			        spd::makeRef<windows::WndUseItem>(useOwner, useItem));
		    }
	    }));
}

}  // namespace

// Java: public ItemJournalButton( Item item, Window parentWnd ) (:40-44)
ItemJournalButton::ItemJournalButton(spd::Ref<items::Item> itemArg,
                                     Window* parentWndArg,
                                     windows::WndUseItem* parentUseItemArg)
    : IconButton(ui::get(Icons::JOURNAL)),
      item(std::move(itemArg)),
      parentWnd(parentWndArg),
      parentUseItem(parentUseItemArg) {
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
			// Java: instance-keyed for EquipableItem/Wand/Trinket,
			// class-keyed otherwise; assignID() then store the id on the
			// item; finally addNote().
			if (item->isInstanceOf(kEquipableItem) ||
			    item->isInstanceOf(kWand) ||
			    item->isInstanceOf(kTrinket)) {
				note = spd::makeRef<journal::Notes::CustomRecord>(
				    *item, spd::String(), spd::String());
				note->assignID();
				item->customNoteID = note->id();
			} else {
				const spd::Class* cls = spd::findClass(item->javaClassName());
				if (cls == nullptr) {
					// Java always has a Class object; the port's registry
					// may not know an unported class.
					spd::javaLog("ItemJournalButton.customNote: %s is not "
					             "registered",
					             item->javaClassName());
					return;
				}
				note = spd::makeRef<journal::Notes::CustomRecord>(
				    cls, spd::String(), spd::String());
				note->assignID();
			}

			addNote(parentWnd, parentUseItem, note,
			        messages::Messages::get(customNoteMessageClass(),
			                                "new_inv")
			            .str(),
			        messages::Messages::get(
			            customNoteMessageClass(), "new_item_title",
			            messages::Messages::titleCase(item->name()).str())
			            .str());
		}
	} else {
		// Java: GameScene.show(new CustomNoteButton.CustomNoteWindow(note,
		// parentWnd));
		scenes::GameScene::show(spd::makeRef<
		                        CustomNoteButton::CustomNoteWindow>(
		    note, parentWnd, parentUseItem));
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
