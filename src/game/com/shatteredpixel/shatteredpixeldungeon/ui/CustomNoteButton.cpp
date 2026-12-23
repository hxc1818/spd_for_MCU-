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
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTextInput.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUseItem.h"
#include "game/com/watabou/noosa/Game.h"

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
constexpr const char* kEquipableItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
constexpr const char* kWand =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
constexpr const char* kTrinket =
    "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket";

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

// Java: Messages.get(CustomNoteButton.CustomNoteWindow.class, ...).
const messages::MessageClass* customNoteWindowMessageClass() {
	static const messages::MessageClass cls = {
	    "com.shatteredpixel.shatteredpixeldungeon.ui.CustomNoteButton$"
	    "CustomNoteWindow",
	    nullptr};
	return &cls;
}

// Java: Notes.CustomRecord.class -- the registry entry.
const spd::Class* customRecordClass() {
	return spd::findClass(kCustomRecordName);
}

// Java: Game.scene().addToFront(...). The scene owns the window. (Named to
// avoid Group::addToFront, which would need a `this`.)
void addWindowToFront(const spd::Ref<ui::Window>& w) {
	if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

// Java: CustomRecord.icon() -- Notes is owned by another lane and its icon()
// is a documented seam, so the same switch is built here from the public
// fields.
spd::Ref<watabou::noosa::Image> customRecordIcon(
    const spd::Ref<journal::Notes::CustomRecord>& rec) {
	using Notes = journal::Notes;
	if (rec == nullptr) return ui::get(Icons::SCROLL_COLOR);
	switch (rec->type) {
		case Notes::CustomType::DEPTH:
			return ui::get(Icons::STAIRS);
		case Notes::CustomType::ITEM_TYPE:
		case Notes::CustomType::SPECIFIC_ITEM: {
			if (rec->itemClass == nullptr) return ui::get(Icons::SCROLL_COLOR);
			spd::Bundlable* raw = rec->itemClass->factory();
			if (raw == nullptr) return ui::get(Icons::SCROLL_COLOR);
			spd::Ref<items::Item> item(static_cast<items::Item*>(raw));
			return spd::makeRef<sprites::ItemSprite>(item.get());
		}
		case Notes::CustomType::TEXT:
		default:
			return ui::get(Icons::SCROLL_COLOR);
	}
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

// Java's anonymous WndTextInput in addNote(): the positive action passes the
// entered text to the callback.
class NoteInputWindow : public windows::WndTextInput {
public:
	NoteInputWindow(const std::string& title, const std::string& body,
	                const std::string& initialValue, int maxLength,
	                bool multiLine,
	                std::function<void(const std::string&)> onConfirmed)
	    : WndTextInput(
	          title, body, initialValue, maxLength, multiLine,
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

// Java's anonymous WndBag.ItemSelector in CustomNoteButton (:158-199). The
// callback is set by WndNoteTypeSelect::onSelect, whose lambda keeps the
// enclosing class's private access for CustomNoteButton::addNote.
class NoteItemSelector : public windows::WndBag::ItemSelector {
public:
	std::function<void(spd::Ref<items::Item>)> onSelectItem;

	std::string textPrompt() override {
		return messages::Messages::get(customNoteMessageClass(),
		                               "new_inv_prompt")
		    .str();
	}

	bool hideAfterSelecting() override { return false; }

	bool itemSelectable(spd::Ref<items::Item> item) override {
		if (item == nullptr) return false;
		const spd::Class* const cls = spd::findClass(item->javaClassName());
		if (item->isInstanceOf(kEquipableItem)) {
			// Java: a ring's note is per class, not per customNoteID.
			if (item->isInstanceOf(kRing) &&
			    journal::Notes::findCustomRecord(cls) != nullptr) {
				return false;
			}
			return item->customNoteID == -1 ||
			       journal::Notes::findCustomRecord(item->customNoteID) ==
			           nullptr;
		}
		return journal::Notes::findCustomRecord(cls) == nullptr;
	}

	void onSelect(spd::Ref<items::Item> item) override {
		if (onSelectItem) onSelectItem(std::move(item));
	}
};

// Java's anonymous WndOptions inside CustomNoteWindow's delete button.
class DeleteNoteWindow : public windows::WndOptions {
public:
	explicit DeleteNoteWindow(std::function<void(int)> onSelect)
	    : WndOptions(
	          ui::get(Icons::WARNING),
	          messages::Messages::get(customNoteWindowMessageClass(),
	                                  "delete")
	              .str(),
	          messages::Messages::get(customNoteWindowMessageClass(),
	                                  "delete_warn")
	              .str(),
	          {messages::Messages::get(customNoteWindowMessageClass(),
	                                   "confirm")
	               .str(),
	           messages::Messages::get(customNoteWindowMessageClass(),
	                                   "cancel")
	               .str()}),
	      onSelect_(std::move(onSelect)) {}

protected:
	void onSelect(int index) override {
		if (onSelect_) onSelect_(index);
	}

private:
	std::function<void(int)> onSelect_;
};

}  // namespace

// Java: public static class CustomNoteWindow extends WndJournalItem (:273-380)
CustomNoteButton::CustomNoteWindow::CustomNoteWindow(
    spd::Ref<journal::Notes::CustomRecord> rec, Window* parentWindow,
    windows::WndUseItem* parentUseItem, bool parentIsJournal)
    : WndJournalItem(customRecordIcon(rec),
	                 rec != nullptr ? rec->title().str() : std::string(),
	                 rec != nullptr ? rec->desc().str() : std::string()),
      rec_(std::move(rec)),
      parentWindow_(parentWindow),
      parentUseItem_(parentUseItem),
      parentIsJournal_(parentIsJournal) {
	if (rec_ == nullptr) return;

	const int screenHeight =
	    scenes::PixelScene::uiCamera
	        ? scenes::PixelScene::uiCamera->height
	        : watabou::noosa::Game::height;

	// Java: RedButton title = new RedButton(
	//     Messages.get(CustomNoteWindow.class, "edit_title")) {...}
	spd::Ref<ui::RedButton> titleBtn = ui::RedButton::create(
	    messages::Messages::get(customNoteWindowMessageClass(),
	                            "edit_title")
	        .str());
	titleBtn->setOnClick([this]() {
		CustomNoteWindow* self = this;
		spd::Ref<journal::Notes::CustomRecord> rec = rec_;
		Window* parentWindow = parentWindow_;
		windows::WndUseItem* parentUse = parentUseItem_;
		bool parentJournal = parentIsJournal_;
		ui::Window* useOwner = parentUse != nullptr ? parentUse->owner
		                                           : nullptr;
		spd::Ref<items::Item> useItem =
		    parentUse != nullptr ? parentUse->item : nullptr;

		scenes::GameScene::show(spd::makeRef<NoteInputWindow>(
		    messages::Messages::get(customNoteWindowMessageClass(),
		                            "edit_title")
		        .str(),
		    std::string(), rec->title().str(), 50, false,
		    [self, rec, parentWindow, parentUse, parentJournal, useOwner,
		     useItem](const std::string& text) {
			    if (text.empty()) return;
			    rec->editText(spd::String(text), rec->desc());
			    self->hide();
			    if (parentUse != nullptr) {
				    auto newParent =
				        spd::makeRef<windows::WndUseItem>(useOwner,
				                                          useItem);
				    scenes::GameScene::show(newParent);
				    scenes::GameScene::show(spd::makeRef<CustomNoteWindow>(
				        rec, newParent.get(), newParent.get()));
			    } else {
				    scenes::GameScene::show(spd::makeRef<CustomNoteWindow>(
				        rec, parentWindow, nullptr, parentJournal));
			    }
		    }));
	});
	add(titleBtn);
	titleBtn->setRect(0.0f,
	                  static_cast<float>(std::min(
	                      static_cast<int>(height()) + 2,
	                      screenHeight - 50)),
	                  width_ / 2.0f - 1.0f, 16.0f);

	const std::string editBodyText =
	    rec_->desc().empty()
	        ? messages::Messages::get(customNoteWindowMessageClass(),
	                                  "add_text")
	              .str()
	        : messages::Messages::get(customNoteWindowMessageClass(),
	                                  "edit_text")
	              .str();
	spd::Ref<ui::RedButton> bodyBtn =
	    ui::RedButton::create(editBodyText);
	bodyBtn->setOnClick([this, editBodyText]() {
		CustomNoteWindow* self = this;
		spd::Ref<journal::Notes::CustomRecord> rec = rec_;
		Window* parentWindow = parentWindow_;
		windows::WndUseItem* parentUse = parentUseItem_;
		bool parentJournal = parentIsJournal_;
		scenes::GameScene::show(spd::makeRef<NoteInputWindow>(
		    editBodyText, std::string(), rec->desc().str(), 500, true,
		    [self, rec, parentWindow, parentUse,
		     parentJournal](const std::string& text) {
			    rec->editText(rec->title(), spd::String(text));
			    self->hide();
			    // Java re-opens with only parentWindow; the port keeps
                // the typed parent so the instanceof checks still work
                // (-fno-rtti).
			    scenes::GameScene::show(spd::makeRef<CustomNoteWindow>(
			        rec, parentWindow, parentUse, parentJournal));
		    }));
	});
	add(bodyBtn);
	bodyBtn->setRect(titleBtn->right() + 2.0f, titleBtn->top(),
	                 width_ / 2.0f - 1.0f, 16.0f);

	spd::Ref<ui::RedButton> deleteBtn = ui::RedButton::create(
	    messages::Messages::get(customNoteWindowMessageClass(), "delete")
	        .str());
	deleteBtn->setOnClick([this]() {
		CustomNoteWindow* self = this;
		spd::Ref<journal::Notes::CustomRecord> rec = rec_;
		Window* parentWindow = parentWindow_;
		windows::WndUseItem* parentUse = parentUseItem_;
		bool parentJournal = parentIsJournal_;
		ui::Window* useOwner = parentUse != nullptr ? parentUse->owner
		                                           : nullptr;
		spd::Ref<items::Item> useItem =
		    parentUse != nullptr ? parentUse->item : nullptr;
		scenes::GameScene::show(spd::makeRef<DeleteNoteWindow>(
		    [self, rec, parentWindow, parentUse, parentJournal, useOwner,
		     useItem](int index) {
			    if (index != 0) return;
			    journal::Notes::remove(*rec);
			    self->hide();
			    if (parentJournal || parentWindow == nullptr) {
				    addWindowToFront(
				        scenes::PixelScene::makeRestorableWindow<
				            windows::WndJournal>());
			    } else if (parentUse != nullptr) {
				    scenes::GameScene::show(spd::makeRef<windows::WndUseItem>(
				        useOwner, useItem));
			    }
		    }));
	});
	add(deleteBtn);
	deleteBtn->setRect(0.0f, titleBtn->bottom() + 1.0f, width_, 16.0f);

	resize(width_, static_cast<int>(deleteBtn->bottom()));
}

bool CustomNoteButton::CustomNoteWindow::useHighlighting() {
	// BitmapText has no highlighting markup in the port, so this changes
	// nothing (see WndTitledMessage.h); kept for Java parity.
	return false;
}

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
			btnDepth->setOnClick([this, finalI]() {
				// Java: addNote(WndDepthSelect.this,
				//     new Notes.CustomRecord(finalI, "", ""),
				//     Messages.get(CustomNoteButton.class, "new_floor"),
				//     Messages.get(CustomNoteButton.class,
				//                  "new_floor_title", finalI));
				CustomNoteButton::addNote(
				    this,
				    spd::makeRef<journal::Notes::CustomRecord>(
				        finalI, spd::String(), spd::String()),
				    messages::Messages::get(customNoteMessageClass(),
				                            "new_floor")
				        .str(),
				    messages::Messages::get(customNoteMessageClass(),
				                            "new_floor_title", finalI)
				        .str());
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
			itemButton->onClickCallback = [this, item]() {
				// Java: addNote(WndItemtypeSelect.this,
				//     new Notes.CustomRecord(item.getClass(), "", ""),
				//     Messages.get(CustomNoteButton.class, "new_type"),
				//     Messages.get(CustomNoteButton.class,
				//         "new_item_title",
				//         Messages.titleCase(item.name())));
				const spd::Class* cls = spd::findClass(item->javaClassName());
				CustomNoteButton::addNote(
				    this,
				    spd::makeRef<journal::Notes::CustomRecord>(
				        cls, spd::String(), spd::String()),
				    messages::Messages::get(customNoteMessageClass(),
				                            "new_type")
				        .str(),
				    messages::Messages::get(customNoteMessageClass(),
				                            "new_item_title",
				                            messages::Messages::titleCase(
				                                item->name())
				                                .str())
				        .str());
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
			// Java: Notes.CustomRecord custom = new Notes.CustomRecord("", "");
			// addNote(null, custom, new_text, new_text_title);
			CustomNoteButton::addNote(
			    nullptr,
			    spd::makeRef<journal::Notes::CustomRecord>(spd::String(),
			                                              spd::String()),
			    messages::Messages::get(customNoteMessageClass(), "new_text")
			        .str(),
			    messages::Messages::get(customNoteMessageClass(),
			                            "new_text_title")
			        .str());
		} else if (index == 1) {
			scenes::GameScene::show(spd::makeRef<WndDepthSelect>());
		} else if (index == 2) {
			// Java: GameScene.selectItem(itemSelector).
			spd::Ref<NoteItemSelector> selector =
			    spd::makeRef<NoteItemSelector>();
			selector->onSelectItem = [](spd::Ref<items::Item> item) {
				if (item == nullptr) return;
				spd::Ref<journal::Notes::CustomRecord> custom;
				if (item->isInstanceOf(kEquipableItem) ||
				    item->isInstanceOf(kWand) ||
				    item->isInstanceOf(kTrinket)) {
					// Java: new Notes.CustomRecord(item, "", "");
					custom = spd::makeRef<journal::Notes::CustomRecord>(
					    *item, spd::String(), spd::String());
					custom->assignID();
					item->customNoteID = custom->id();
				} else {
					// Java: new Notes.CustomRecord(item.getClass(), "", "");
					custom = spd::makeRef<journal::Notes::CustomRecord>(
					    spd::findClass(item->javaClassName()), spd::String(),
					    spd::String());
					custom->assignID();
				}
				CustomNoteButton::addNote(
				    nullptr, custom,
				    messages::Messages::get(customNoteMessageClass(), "new_inv")
				        .str(),
				    messages::Messages::get(customNoteMessageClass(),
				                            "new_item_title",
				                            messages::Messages::titleCase(
				                                item->name())
				                                .str())
				        .str());
			};
			scenes::GameScene::selectItem(selector);
		} else {
			scenes::GameScene::show(spd::makeRef<WndItemtypeSelect>());
		}
	}
};

// Java: private static WndNoteTypeSelect NOTE_SELECT_INSTANCE;
CustomNoteButton::WndNoteTypeSelect* CustomNoteButton::NOTE_SELECT_INSTANCE =
    nullptr;

// Java: private static void addNote( Window parentWindow,
//     Notes.CustomRecord note, String promptTitle, String prompttext ).
void CustomNoteButton::addNote(Window* parentWindow,
                               spd::Ref<journal::Notes::CustomRecord> note,
                               const std::string& promptTitle,
                               const std::string& prompttext) {
	// The WndTextInput hides itself after onSelect() (the positive button and
	// enterPressed both do), so this callback never destroys the window that
	// is running it.
	scenes::GameScene::show(spd::makeRef<NoteInputWindow>(
	    promptTitle, prompttext, std::string(), 50, false,
	    [parentWindow, note](const std::string& text) {
		    journal::Notes::add(note);
		    note->editText(spd::String(text), spd::String());
		    if (parentWindow != nullptr) {
			    parentWindow->hide();
		    }
		    if (windows::WndBag::INSTANCE != nullptr) {
			    windows::WndBag::INSTANCE->hide();
		    }
		    if (NOTE_SELECT_INSTANCE != nullptr) {
			    NOTE_SELECT_INSTANCE->onBackPressed();
		    }
		    auto wnd = scenes::PixelScene::makeRestorableWindow<
		        windows::WndJournal>();
		    addWindowToFront(wnd);
		    addWindowToFront(spd::makeRef<CustomNoteWindow>(note, wnd.get(),
		                                              nullptr, true));
	    }));
}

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
