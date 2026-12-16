// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.CustomNoteButton.
// See CustomNoteButton.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CustomNoteButton.h"

#include <algorithm>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

// JVM binary names for `instanceof` checks (no RTTI in the port).
constexpr const char* kScroll =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
constexpr const char* kRing =
    "com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";

constexpr const char* kCustomRecordName =
    "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$CustomRecord";

// Java: Messages.get(CustomNoteButton.class, ...). UI classes are not in the
// save registry, so the name is spelled here; the superclass chain is reduced
// to null (Messages then only misses the parent fallback).
const messages::MessageClass* customNoteMessageClass() {
	static const messages::MessageClass cls = {
	    "com.shatteredpixel.shatteredpixeldungeon.ui.CustomNoteButton",
	    nullptr};
	return &cls;
}

// Java: Notes.CustomRecord.class -- the registry entry.
const spd::Class* customRecordClass() {
	return spd::findClass(kCustomRecordName);
}

// Java: private static void addNote( Window parentWindow,
//     Notes.CustomRecord note, String promptTitle, String prompttext ).
// File-local because its parameter type belongs to Notes.h. Unused until
// WndTextInput lands (every call site is a TODO), hence maybe_unused.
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
	spd::javaLog("CustomNoteButton.addNote: WndTextInput is not ported");
}

// Java: Reflection.newInstance( itemClass ) inside WndItemtypeSelect, through
// the save registry (-fno-rtti). Unported classes abort with their Java name,
// exactly like Generator's selection.
spd::Ref<items::Item> newItem(const char* javaClassName) {
	spd::Class* cls = spd::findClass(javaClassName);
	if (cls == nullptr) {
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "CustomNoteButton.WndItemtypeSelect: item class %s is not ported",
		    javaClassName);
	}
	spd::Bundlable* raw = cls->factory();
	if (raw == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "CustomNoteButton.WndItemtypeSelect: registry factory for %s "
		    "returned null",
		    javaClassName);
	}
	return spd::Ref<items::Item>(static_cast<items::Item*>(raw));
}

// Java's anonymous ItemButton inside WndItemtypeSelect. A file-local subclass
// with a callback replaces the anonymous override.
class ItemtypeButton : public ItemButton {
public:
	std::function<void()> onClickCallback;

protected:
	void onClick() override {
		if (onClickCallback) onClickCallback();
	}
};

}  // namespace

// Java: private class WndDepthSelect extends WndTitledMessage (:123-156)
class CustomNoteButton::WndDepthSelect : public windows::WndTitledMessage {
public:
	WndDepthSelect()
	    : WndTitledMessage(
	          ui::get(Icons::STAIRS),
	          messages::Messages::get(customNoteMessageClass(), "new_floor")
	              .str(),
	          messages::Messages::get(customNoteMessageClass(),
	                                  "new_floor_prompt")
	              .str()) {
		int top = height() + 2;
		int left = 0;

		for (int i = Statistics::deepestFloor; i > 0; i--) {
			if (i % 5 == 0 && left > 0) {
				left = 0;
				top += 17;
			}
			const int finalI = i;
			spd::Ref<RedButton> btnDepth =
			    RedButton::create(std::to_string(finalI));
			btnDepth->setOnClick([finalI]() {
				// TODO(WndTextInput): Java calls
				// addNote(WndDepthSelect.this,
				//     new Notes.CustomRecord(finalI, "", ""),
				//     Messages.get(CustomNoteButton.class, "new_floor"),
				//     Messages.get(CustomNoteButton.class,
				//                  "new_floor_title", finalI));
				// WndTextInput is not ported.
				spd::javaLog("CustomNoteButton.WndDepthSelect: WndTextInput "
				             "is not ported (depth %d)",
				             finalI);
			});
			btnDepth->setRect(static_cast<float>(left),
			                  static_cast<float>(top), 23.0f, 16.0f);
			left += 24;
			add(btnDepth);
		}

		resize(width(), top + (left == 0 ? 0 : 16));
	}
};

// Java: private static class WndItemtypeSelect extends WndTitledMessage
// (:203-254)
class CustomNoteButton::WndItemtypeSelect
    : public windows::WndTitledMessage {
public:
	WndItemtypeSelect()
	    : WndTitledMessage(
	          ui::get(Icons::SCROLL_COLOR),
	          messages::Messages::get(customNoteMessageClass(), "new_type")
	              .str(),
	          messages::Messages::get(customNoteMessageClass(),
	                                  "new_type_prompt")
	              .str()) {
		int top = height() + 2;
		int left = 0;

		// Java: items from Generator.Category.POTION/SCROLL/RING classes.
		std::vector<spd::Ref<items::Item>> items;
		const items::Generator::Category categories[] = {
		    items::Generator::Category::POTION,
		    items::Generator::Category::SCROLL,
		    items::Generator::Category::RING};
		for (const items::Generator::Category cat : categories) {
			for (const char* cls : items::Generator::info(cat).classes) {
				items.push_back(newItem(cls));
			}
		}

		// Java: Collections.sort(items, itemVisualcomparator) -- stable.
		std::stable_sort(
		    items.begin(), items.end(),
		    [](const spd::Ref<items::Item>& a,
		       const spd::Ref<items::Item>& b) {
			    return itemVisualComparator(a, b) < 0;
		    });

		for (const spd::Ref<items::Item>& item : items) {
			auto itemButton = spd::makeRef<ItemtypeButton>();
			itemButton->init();
			itemButton->item(item);
			itemButton->setRect(static_cast<float>(left),
			                    static_cast<float>(top), 19.0f, 19.0f);
			itemButton->onClickCallback = [item]() {
				// TODO(WndTextInput): Java calls
				// addNote(WndItemtypeSelect.this,
				//     new Notes.CustomRecord(item.getClass(), "", ""),
				//     Messages.get(CustomNoteButton.class, "new_type"),
				//     Messages.get(CustomNoteButton.class,
				//         "new_item_title",
				//         Messages.titleCase(item.name())));
				// WndTextInput is not ported.
				spd::javaLog("CustomNoteButton.WndItemtypeSelect: "
				             "WndTextInput is not ported");
			};
			add(itemButton);

			const spd::Class* cls = spd::findClass(item->javaClassName());
			if (cls != nullptr &&
			    journal::Notes::findCustomRecord(cls) != nullptr) {
				itemButton->slot()->enable(false);
			}

			left += 20;
			if (left >= width() - 19) {
				top += 20;
				left = 0;
			}
		}
		if (left > 0) {
			top += 20;
			left = 0;
		}

		resize(width(), top);
	}
};

// Java: private class WndNoteTypeSelect extends WndOptions (:82-121)
class CustomNoteButton::WndNoteTypeSelect : public windows::WndOptions {
public:
	WndNoteTypeSelect()
	    : WndOptions(
	          ui::get(Icons::SCROLL_COLOR),
	          messages::Messages::get(customNoteMessageClass(), "title").str(),
	          messages::Messages::get(customNoteMessageClass(), "desc").str(),
	          {messages::Messages::get(customNoteMessageClass(), "new_text")
	               .str(),
	           messages::Messages::get(customNoteMessageClass(), "new_floor")
	               .str(),
	           messages::Messages::get(customNoteMessageClass(), "new_inv")
	               .str(),
	           messages::Messages::get(customNoteMessageClass(), "new_type")
	               .str()}) {
		NOTE_SELECT_INSTANCE = this;
	}

	// Java: @Override public void hide() -- do nothing, so stepping back in the
	// note-creation flow does not close the selector.
	void hide() override {}

	// Java: @Override public void onBackPressed()
	void onBackPressed() override {
		// Java: super.hide(); -- actually hide in this case.
		Window::hide();
		NOTE_SELECT_INSTANCE = nullptr;
	}

protected:
	// Java: @Override protected void onSelect( int index )
	void onSelect(int index) override {
		if (index == 0) {
			// TODO(WndTextInput): Java creates Notes.CustomRecord("", "") and
			// calls addNote(null, custom, ...). WndTextInput is not ported.
		} else if (index == 1) {
			scenes::GameScene::show(spd::makeRef<WndDepthSelect>());
		} else if (index == 2) {
			// TODO(WndBag): Java calls GameScene.selectItem(itemSelector).
			// WndBag (and its ItemSelector) is not ported.
		} else {
			scenes::GameScene::show(spd::makeRef<WndItemtypeSelect>());
		}
	}
};

// Java: private static WndNoteTypeSelect NOTE_SELECT_INSTANCE;
CustomNoteButton::WndNoteTypeSelect* CustomNoteButton::NOTE_SELECT_INSTANCE =
    nullptr;

// Java: public CustomNoteButton() (:53-58)
CustomNoteButton::CustomNoteButton() : IconButton(ui::get(Icons::PLUS)) {
	// Java's constructor chain already ran createChildren(); init() is the
	// C++ stand-in.
	init();
	width_ = 11.0f;
	height_ = 11.0f;
}

// Java: @Override protected void onClick() (:60-73)
void CustomNoteButton::onClick() {
	// Java: super.onClick(); -- Button's body is empty here too.
	IconButton::onClick();

	const spd::Class* recordClass = customRecordClass();
	if (recordClass != nullptr &&
	    journal::Notes::getRecords(recordClass).size() >=
	        journal::Notes::customRecordLimit()) {
		// Java: GameScene.show(new WndTitledMessage(Icons.INFO.get(),
		//     Messages.get(this, "limit_title"),
		//     Messages.get(this, "limit_text")));
		auto wnd = spd::makeRef<windows::WndTitledMessage>(
		    ui::get(Icons::INFO),
		    messages::Messages::get(customNoteMessageClass(), "limit_title")
		        .str(),
		    messages::Messages::get(customNoteMessageClass(), "limit_text")
		        .str());
		scenes::GameScene::show(wnd);
		return;
	}

	scenes::GameScene::show(spd::makeRef<WndNoteTypeSelect>());
}

// Java: @Override protected String hoverText() (:75-78)
std::string CustomNoteButton::hoverText() {
	return messages::Messages::get(customNoteMessageClass(), "title").str();
}

// Java: private static Comparator<Item> itemVisualcomparator (:257-271).
// Items are sorted first potions -> scrolls -> rings, then by sprite.
int CustomNoteButton::itemVisualComparator(
    const spd::Ref<items::Item>& i1, const spd::Ref<items::Item>& i2) {
	int i1Idx = i1->image();
	int i2Idx = i2->image();

	if (i1->isInstanceOf(kScroll)) i1Idx += 1000;
	if (i1->isInstanceOf(kRing)) i1Idx += 2000;

	if (i2->isInstanceOf(kScroll)) i2Idx += 1000;
	if (i2->isInstanceOf(kRing)) i2Idx += 2000;

	return i1Idx - i2Idx;
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
