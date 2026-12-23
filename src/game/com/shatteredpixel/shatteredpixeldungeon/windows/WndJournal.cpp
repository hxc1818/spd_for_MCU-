// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndJournal.
// See WndJournal.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournal.h"

#include <algorithm>
#include <cstring>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/Key.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfWarding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/BlacksmithSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GhostSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ImpSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatKingSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ShopkeeperSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpawnerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/StatueSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WandmakerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WardSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/TerrainFeaturesTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BadgesGrid.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BadgesList.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CustomNoteButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickRecipe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollingGridPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollingListPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/UiAtlas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournalItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndStory.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

WndJournal* WndJournal::INSTANCE = nullptr;
int WndJournal::last_index = 0;

namespace {

const messages::MessageClass WND_JOURNAL = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndJournal", nullptr};
const messages::MessageClass GUIDE_TAB = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndJournal$GuideTab",
    &WND_JOURNAL};
const messages::MessageClass NOTES_TAB = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndJournal$NotesTab",
    &WND_JOURNAL};
const messages::MessageClass ALCHEMY_TAB = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndJournal$AlchemyTab",
    &WND_JOURNAL};
const messages::MessageClass CATALOG_TAB = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndJournal$CatalogTab",
    &WND_JOURNAL};
const messages::MessageClass BADGES_TAB = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndJournal$BadgesTab",
    &WND_JOURNAL};

void addToWindow(const spd::Ref<ui::Window>& w) {
	if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

class LambdaIconTab : public WndTabbed::IconTab {
public:
	LambdaIconTab(WndTabbed* owner, spd::Ref<watabou::noosa::Image> icon,
	              std::function<void(bool)> callback,
	              std::string hoverText = std::string())
	    : IconTab(owner, std::move(icon)),
	      callback_(std::move(callback)),
	      hoverText_(std::move(hoverText)) {}

	void select(bool value) override {
		IconTab::select(value);
		if (callback_) callback_(value);
	}

	std::string hoverText() override { return hoverText_; }

private:
	std::function<void(bool)> callback_;
	std::string hoverText_;
};

spd::Ref<WndTabbed::Tab> lambdaTab(
    WndTabbed* owner, spd::Ref<watabou::noosa::Image> icon,
    std::function<void(bool)> callback,
    std::string hoverText = std::string()) {
	return spd::makeRef<LambdaIconTab>(owner, std::move(icon),
	                                  std::move(callback),
	                                  std::move(hoverText));
}

// Java: Document.pageSprite(page) -- the UI asset id Document drops. The lore
// documents use their region's page sprite; INTROS uses Icons.STAIRS.
spd::Ref<watabou::noosa::Image> lorePageSprite(journal::Document::Type doc) {
	switch (doc) {
		case journal::Document::Type::INTROS:
			return ui::get(ui::Icons::STAIRS);
		case journal::Document::Type::SEWERS_GUARD:
			return spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::SEWER_PAGE, nullptr);
		case journal::Document::Type::PRISON_WARDEN:
			return spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::PRISON_PAGE, nullptr);
		case journal::Document::Type::CAVES_EXPLORER:
			return spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::CAVES_PAGE, nullptr);
		case journal::Document::Type::CITY_WARLOCK:
			return spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::CITY_PAGE, nullptr);
		case journal::Document::Type::HALLS_KING:
			return spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::HALLS_PAGE, nullptr);
		default:
			return spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::TORN_PAGE, nullptr);
	}
}

// Java's anonymous GridItem inside addGridDocuments(): opens the page (story
// when found, "???" info when not) and marks it read.
class LoreGridItem : public ui::ScrollingGridPane::GridItem {
public:
	LoreGridItem(spd::Ref<watabou::noosa::Image> icon,
	             journal::Document::Type doc, spd::String page, bool seen)
	    : GridItem(std::move(icon), false),
	      doc_(doc),
	      page_(std::move(page)),
	      seen_(seen) {
		init();
	}

	bool onClick(float px, float py) override {
		if (!inside(px, py)) return false;
		// Java: Sample.INSTANCE.play(Assets.Sounds.CLICK, 0.7f, 0.7f, 1.2f).
		watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK, 0.7f,
		                                       1.2f);
		// Java: Image sprite = new Image(icon);
		spd::Ref<watabou::noosa::Image> sprite =
		    spd::makeRef<watabou::noosa::Image>();
		if (icon) sprite->copy(*icon);
		if (seen_) {
			addToWindow(spd::makeRef<WndStory>(
			    sprite,
			    journal::Document::pageTitle(doc_, page_).str(),
			    journal::Document::pageBody(doc_, page_).str()));
			journal::Document::readPage(doc_, page_);
			hardLightBG(1.0f, 1.0f, 1.0f);
		} else {
			addToWindow(spd::makeRef<WndJournalItem>(
			    sprite, "???",
			    messages::Messages::get(&CATALOG_TAB, "not_seen_lore").str() +
			        "\n\n" + journal::Document::discoverHint(doc_).str()));
		}
		return true;
	}

private:
	journal::Document::Type doc_;
	spd::String page_;
	bool seen_;
};

}  // namespace

// Java: @Override public boolean onSignal(KeyEvent event) -- the JOURNAL key
// closes the window. Window has no virtual onSignal in the port, so this is a
// separate key listener (the WndTabbed::TabKeyListener pattern).
class WndJournal::JournalKeyListener
    : public watabou::input::KeyEvent::Listener {
public:
	explicit JournalKeyListener(WndJournal* owner) : owner_(owner) {}

	bool onSignal(
	    const spd::Ref<watabou::input::KeyEvent>& event) override {
		if (owner_ == nullptr || !event) return false;
		if (event->pressed &&
		    watabou::input::KeyBindings::getActionForKey(*event) ==
		        SPDAction::JOURNAL()) {
			owner_->onBackPressed();
			return true;
		}
		return false;
	}

private:
	WndJournal* owner_;
};

// -------------------------------------------------------------- GuideTab

class WndJournal::GuideTab : public watabou::noosa::ui::Component {
public:
	void relayout() { layout(); }

	void updateList() {
		if (!list) return;
		list->addTitle(
		    journal::Document::title(journal::Document::ADVENTURERS_GUIDE)
		        .str());

		for (const spd::String& page :
		     journal::Document::pageNames(
		         journal::Document::ADVENTURERS_GUIDE)) {
			const bool found = journal::Document::isPageFound(
			    journal::Document::ADVENTURERS_GUIDE, page);
			spd::Ref<GuideItem> item = spd::makeRef<GuideItem>(
			    page, found,
			    found
			        ? messages::Messages::titleCase(
			              journal::Document::pageTitle(
			                  journal::Document::ADVENTURERS_GUIDE, page))
			              .str()
			        : messages::Messages::titleCase(
			              messages::Messages::get(&GUIDE_TAB, "missing"))
			              .str());
			item->init();
			if (!found) {
				item->hardlight(0x999999);
				item->hardlightIcon(0x999999);
			}
			list->addItem(item);
		}

		list->setRect(x_, y_, width_, height_);
	}

protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();
		list = ui::ScrollingListPane::create();
		add(list);
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();
		if (list) list->setRect(x_, y_, width_, height_);
	}

private:
	class GuideItem : public ui::ScrollingListPane::ListItem {
	public:
		GuideItem(const spd::String& page, bool found,
		          const std::string& text)
		    : ListItem(nullptr, std::string(), text),
		      page_(page),
		      found_(found) {}

		bool onClick(float px, float py) override {
			if (inside(px, py) && found_) {
				// Java: Sample.INSTANCE.play(Assets.Sounds.CLICK, 0.7f, 0.7f,
				// 1.2f). One volume in the port, so 0.7 and the 1.2 pitch.
				watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK,
				                                       0.7f, 1.2f);
				addToWindow(spd::makeRef<WndStory>(
				    nullptr,
				    journal::Document::pageTitle(
				        journal::Document::ADVENTURERS_GUIDE, page_)
				        .str(),
				    journal::Document::pageBody(
				        journal::Document::ADVENTURERS_GUIDE, page_)
				        .str()));
				journal::Document::readPage(
				    journal::Document::ADVENTURERS_GUIDE, page_);
				return true;
			}
			return false;
		}

	private:
		spd::String page_;
		bool found_;
	};

	spd::Ref<ui::ScrollingListPane> list;
};

// ------------------------------------------------------------- AlchemyTab

class WndJournal::AlchemyTab : public watabou::noosa::ui::Component {
public:
	static constexpr int NUM_BUTTONS = 9;
	static int currentPageIdx;

	void relayout() { layout(); }

	void updateList() {
		if (currentPageIdx != -1 &&
		    !journal::Document::isPageFound(
		        journal::Document::ALCHEMY_GUIDE, currentPageIdx)) {
			currentPageIdx = -1;
		}

		for (int i = 0; i < NUM_BUTTONS; ++i) {
			if (i == currentPageIdx) {
				if (pageButtons[i]->icon()) {
					pageButtons[i]->icon()->color(ui::Window::TITLE_COLOR);
				}
			} else if (pageButtons[i]->icon()) {
				pageButtons[i]->icon()->resetColor();
			}
		}

		if (currentPageIdx == -1 || !list) return;

		for (const spd::Ref<ui::QuickRecipe>& r : recipes) {
			if (r) {
				r->killAndErase();
				r->destroy();
			}
		}
		recipes.clear();

		spd::Ref<watabou::noosa::ui::Component> content = list->content();
		content->clear();

		title->visible = true;
		title->label(journal::Document::pageTitle(
		                 journal::Document::ALCHEMY_GUIDE, currentPageIdx)
		                 .str());
		title->setRect(0.0f, 0.0f, width_, 10.0f);
		content->add(title);

		body->maxWidth(static_cast<int>(width_));
		body->text(journal::Document::pageBody(
		               journal::Document::ALCHEMY_GUIDE, currentPageIdx)
		               .str());
		body->x = 0.0f;
		body->y = title->bottom();
		content->add(body);

		journal::Document::readPage(journal::Document::ALCHEMY_GUIDE,
		                            currentPageIdx);

		// Java's row layout of QuickRecipe.getRecipes(pageIdx): null entries
		// are section breaks, each row spreads its recipes over the width and
		// a thin ColorBlock separates rows.
		spd::ArrayList<spd::Ref<ui::QuickRecipe>> toAdd =
		    ui::QuickRecipe::getRecipes(currentPageIdx);

		float top = body->y + body->heightScaled() + 2.0f;
		spd::ArrayList<spd::Ref<ui::QuickRecipe>> toAddThisRow;
		while (!toAdd.isEmpty()) {
			if (toAdd.get(0) == nullptr) {
				toAdd.remove(0);
				top += 6.0f;
			}

			float w = 0.0f;
			while (!toAdd.isEmpty() && toAdd.get(0) != nullptr &&
			       w + toAdd.get(0)->width() <= width_) {
				toAddThisRow.add(toAdd.remove(0));
				w += toAddThisRow.get(0)->width();
			}

			const float spacing =
			    (width_ - w) / static_cast<float>(toAddThisRow.size() + 1);
			float left = spacing;
			while (!toAddThisRow.isEmpty()) {
				spd::Ref<ui::QuickRecipe> r = toAddThisRow.remove(0);
				r->setPos(left, top);
				left += r->width() + spacing;
				if (!toAddThisRow.isEmpty()) {
					spd::Ref<watabou::noosa::ColorBlock> spacer =
					    spd::makeRef<watabou::noosa::ColorBlock>(
					        1.0f, 16.0f, static_cast<int>(0xFF222222u));
					spacer->y = top;
					spacer->x = left - spacing / 2.0f - 0.5f;
					scenes::PixelScene::align(spacer.get());
					content->add(spacer);
				}
				recipes.add(r);
				content->add(r);
			}

			if (!toAdd.isEmpty() && toAdd.get(0) == nullptr) {
				toAdd.remove(0);
			}

			if (!toAdd.isEmpty() && toAdd.get(0) != nullptr) {
				spd::Ref<watabou::noosa::ColorBlock> spacer =
				    spd::makeRef<watabou::noosa::ColorBlock>(
				        width_, 1.0f, static_cast<int>(0xFF222222u));
				spacer->y = top + 16.0f;
				spacer->x = 0.0f;
				content->add(spacer);
			}
			top += 17.0f;
			toAddThisRow.clear();
		}
		top -= 1.0f;

		content->setSize(width_, top);
		list->setSize(list->width(), list->height());
		list->scrollTo(0.0f, 0.0f);
	}

protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();

		for (int i = 0; i < NUM_BUTTONS; ++i) {
			spd::Ref<ui::RedButton> button = ui::RedButton::create("");
			button->setOnClick([this, i]() {
				currentPageIdx = i;
				updateList();
			});
			if (journal::Document::isPageFound(
			        journal::Document::ALCHEMY_GUIDE, i)) {
				button->icon(spd::makeRef<sprites::ItemSprite>(
				    kSprites[i], nullptr));
			} else {
				button->icon(spd::makeRef<sprites::ItemSprite>(
				    sprites::ItemSpriteSheet::SOMETHING, nullptr));
				button->enable(false);
			}
			pageButtons.push_back(button);
			add(button);
		}

		title = spd::makeRef<IconTitle>();
		title->icon(spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::ALCH_PAGE, nullptr));
		title->visible = false;

		body = scenes::PixelScene::renderTextBlock(std::string(), 6);

		list = spd::makeRef<ui::ScrollPane>(
		    spd::makeRef<watabou::noosa::ui::Component>());
		list->init();
		add(list);
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();

		if (width_ >= 180.0f) {
			const float buttonWidth =
			    width_ / static_cast<float>(pageButtons.size());
			for (int i = 0; i < NUM_BUTTONS; ++i) {
				pageButtons[i]->setRect(
				    x_ + static_cast<float>(i) * buttonWidth, y_,
				    buttonWidth, static_cast<float>(ITEM_HEIGHT));
				scenes::PixelScene::align(pageButtons[i].get());
			}
		} else {
			float buttonWidth = width_ / 5.0f;
			float rowY = 0.0f;
			float colX = 0.0f;
			for (int i = 0; i < NUM_BUTTONS; ++i) {
				pageButtons[i]->setRect(x_ + colX, y_ + rowY,
				                        buttonWidth,
				                        static_cast<float>(ITEM_HEIGHT));
				scenes::PixelScene::align(pageButtons[i].get());
				colX += buttonWidth;
				if (i == 4) {
					rowY += static_cast<float>(ITEM_HEIGHT);
					colX = 0.0f;
					buttonWidth = width_ / 4.0f;
				}
			}
		}

		list->setRect(x_,
		              pageButtons[NUM_BUTTONS - 1]->bottom() + 1.0f,
		              width_,
		              height_ -
		                  pageButtons[NUM_BUTTONS - 1]->bottom() + y_ -
		                  1.0f);

		updateList();
	}

private:
	static constexpr int kSprites[NUM_BUTTONS] = {
	    sprites::ItemSpriteSheet::SEED_HOLDER,
	    sprites::ItemSpriteSheet::STONE_HOLDER,
	    sprites::ItemSpriteSheet::FOOD_HOLDER,
	    sprites::ItemSpriteSheet::POTION_HOLDER,
	    sprites::ItemSpriteSheet::SCROLL_HOLDER,
	    sprites::ItemSpriteSheet::BOMB_HOLDER,
	    sprites::ItemSpriteSheet::MISSILE_HOLDER,
	    sprites::ItemSpriteSheet::ELIXIR_HOLDER,
	    sprites::ItemSpriteSheet::SPELL_HOLDER};

	std::vector<spd::Ref<ui::RedButton>> pageButtons;
	spd::Ref<IconTitle> title;
	spd::Ref<watabou::noosa::BitmapText> body;
	spd::Ref<ui::ScrollPane> list;
	spd::ArrayList<spd::Ref<ui::QuickRecipe>> recipes;
};

int WndJournal::AlchemyTab::currentPageIdx = 0;

// --------------------------------------------------------------- NotesTab

namespace {

// Java: Notes.Record.icon()/secondIcon() (Notes.java:82-84 base, :156-...,
// :312-..., :441-...). journal.Notes is outside this lane and keeps them as a
// documented seam, so the same switches are built here from the records'
// public fields (the CustomNoteButton::customRecordIcon pattern).
// `itemSprite` is Java's `icon instanceof ItemSprite` (GridItem's typed copy).
struct NoteIcon {
	spd::Ref<watabou::noosa::Image> image;
	bool itemSprite = false;
};

template <class S>
spd::Ref<watabou::noosa::Image> spriteImage() {
	S sprite;
	return spd::makeRef<watabou::noosa::Image>(sprite);
}

bool isRecord(const journal::Notes::Record& rec, const char* javaClassName) {
	return rec.isInstanceOf(javaClassName);
}

NoteIcon recordIcon(const journal::Notes::Record& rec) {
	using Notes = journal::Notes;

	// Java: KeyRecord.icon() -> new ItemSprite(key).
	if (isRecord(
	        rec,
	        "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$KeyRecord")) {
		const Notes::KeyRecord& keyRec =
		    static_cast<const Notes::KeyRecord&>(rec);
		if (keyRec.key == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "WndJournal.NotesTab: KeyRecord.icon with a null key (Java "
			    "NPE'd at new ItemSprite(key), Notes.java:312)");
		}
		return {spd::makeRef<sprites::ItemSprite>(keyRec.key.get()), true};
	}

	// Java: CustomRecord.icon() (Notes.java:441-452).
	if (isRecord(
	        rec,
	        "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$"
	        "CustomRecord")) {
		const Notes::CustomRecord& customRec =
		    static_cast<const Notes::CustomRecord&>(rec);
		switch (customRec.type) {
		case Notes::CustomType::DEPTH:
			return {ui::get(ui::Icons::STAIRS), false};
		case Notes::CustomType::ITEM_TYPE:
		case Notes::CustomType::SPECIFIC_ITEM: {
			if (customRec.itemClass == nullptr) {
				spd::throwJavaException(
				    "NullPointerException",
				    "WndJournal.NotesTab: CustomRecord.icon with a null "
				    "itemClass (Java Reflection.newInstance(null))");
			}
			spd::Bundlable* const raw =
			    spd::newInstance(customRec.itemClass->name);
			if (raw == nullptr) {
				spd::throwJavaException(
				    "UnsupportedOperationException",
				    "WndJournal.NotesTab: %s is not ported",
				    customRec.itemClass->name);
			}
			spd::Ref<items::Item> item(static_cast<items::Item*>(raw));
			return {spd::makeRef<sprites::ItemSprite>(item.get()), true};
		}
		case Notes::CustomType::TEXT:
		default:
			return {ui::get(ui::Icons::SCROLL_COLOR), false};
		}
	}

	// Java: LandmarkRecord.icon() (Notes.java:156-...).
	if (isRecord(rec, "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$"
	                  "LandmarkRecord")) {
		const Notes::LandmarkRecord& lm =
		    static_cast<const Notes::LandmarkRecord&>(rec);
		switch (lm.landmark) {
		case Notes::Landmark::CHASM_FLOOR:
			return {ui::get(ui::Icons::STAIRS_CHASM), false};
		case Notes::Landmark::WATER_FLOOR:
			return {ui::get(ui::Icons::STAIRS_WATER), false};
		case Notes::Landmark::GRASS_FLOOR:
			return {ui::get(ui::Icons::STAIRS_GRASS), false};
		case Notes::Landmark::DARK_FLOOR:
			return {ui::get(ui::Icons::STAIRS_DARK), false};
		case Notes::Landmark::LARGE_FLOOR:
			return {ui::get(ui::Icons::STAIRS_LARGE), false};
		case Notes::Landmark::TRAPS_FLOOR:
			return {ui::get(ui::Icons::STAIRS_TRAPS), false};
		case Notes::Landmark::SECRETS_FLOOR:
			return {ui::get(ui::Icons::STAIRS_SECRETS), false};

		case Notes::Landmark::SHOP:
			if (lm.depth() == 20) {
				return {spriteImage<actors::sprites::ImpSprite>(), false};
			}
			return {spriteImage<actors::sprites::ShopkeeperSprite>(), false};
		case Notes::Landmark::ALCHEMY:
			return {ui::get(ui::Icons::ALCHEMY), false};
		case Notes::Landmark::GARDEN:
			return {ui::get(ui::Icons::GRASS), false};
		case Notes::Landmark::DISTANT_WELL:
			return {ui::get(ui::Icons::DISTANT_WELL), false};
		case Notes::Landmark::WELL_OF_HEALTH:
			return {ui::get(ui::Icons::WELL_HEALTH), false};
		case Notes::Landmark::WELL_OF_AWARENESS:
			return {ui::get(ui::Icons::WELL_AWARENESS), false};
		case Notes::Landmark::SACRIFICIAL_FIRE:
			return {ui::get(ui::Icons::SACRIFICE_ALTAR), false};
		case Notes::Landmark::STATUE:
			return {spriteImage<actors::sprites::StatueSprite>(), false};

		case Notes::Landmark::LOST_PACK:
			return {ui::get(ui::Icons::BACKPACK_LRG), false};
		case Notes::Landmark::BEACON_LOCATION:
			return {spd::makeRef<sprites::ItemSprite>(
			            sprites::ItemSpriteSheet::RETURN_BEACON),
			        true};

		case Notes::Landmark::GHOST:
			return {spriteImage<actors::sprites::GhostSprite>(), false};
		case Notes::Landmark::RAT_KING:
			return {spriteImage<actors::sprites::RatKingSprite>(), false};
		case Notes::Landmark::WANDMAKER:
			return {spriteImage<actors::sprites::WandmakerSprite>(), false};
		case Notes::Landmark::TROLL:
			return {spriteImage<actors::sprites::BlacksmithSprite>(), false};
		case Notes::Landmark::IMP:
			return {spriteImage<actors::sprites::ImpSprite>(), false};

		case Notes::Landmark::DEMON_SPAWNER:
			return {spriteImage<actors::sprites::SpawnerSprite>(), false};
		}
	}

	// Java: Record.icon() -> Icons.STAIRS.get().
	return {ui::get(ui::Icons::STAIRS), false};
}

spd::Ref<watabou::noosa::Visual> recordSecondIcon(
    const journal::Notes::Record& rec) {
	using Notes = journal::Notes;

	// Java: KeyRecord.secondIcon() (Notes.java:317-325): the quantity text.
	if (isRecord(
	        rec,
	        "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$KeyRecord")) {
		const Notes::KeyRecord& keyRec =
		    static_cast<const Notes::KeyRecord&>(rec);
		if (keyRec.quantity() > 1) {
			spd::Ref<watabou::noosa::BitmapText> text =
			    spd::makeRef<watabou::noosa::BitmapText>(
			        std::to_string(keyRec.quantity()));
			text->measure();
			return text;
		}
		return nullptr;
	}

	// Java: CustomRecord.secondIcon() (Notes.java:455-475).
	if (isRecord(
	        rec,
	        "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$"
	        "CustomRecord")) {
		const Notes::CustomRecord& customRec =
		    static_cast<const Notes::CustomRecord&>(rec);
		switch (customRec.type) {
		case Notes::CustomType::DEPTH: {
			spd::Ref<watabou::noosa::BitmapText> text =
			    spd::makeRef<watabou::noosa::BitmapText>(
			        std::to_string(customRec.depth()));
			text->measure();
			return text;
		}
		case Notes::CustomType::ITEM_TYPE:
		case Notes::CustomType::SPECIFIC_ITEM: {
			if (customRec.itemClass == nullptr) {
				spd::throwJavaException(
				    "NullPointerException",
				    "WndJournal.NotesTab: CustomRecord.secondIcon with a "
				    "null itemClass (Java Reflection.newInstance(null))");
			}
			spd::Bundlable* const raw =
			    spd::newInstance(customRec.itemClass->name);
			if (raw == nullptr) {
				spd::throwJavaException(
				    "UnsupportedOperationException",
				    "WndJournal.NotesTab: %s is not ported",
				    customRec.itemClass->name);
			}
			spd::Ref<items::Item> item(static_cast<items::Item*>(raw));
			if (item->isIdentified() && item->icon != -1) {
				return WndJournal::catalogSecondIcon(item->icon);
			}
			return nullptr;
		}
		case Notes::CustomType::TEXT:
		default:
			return nullptr;
		}
	}

	// Java: Record.secondIcon() -> null.
	return nullptr;
}

// Java's anonymous ScrollingGridPane.GridItem inside NotesTab.updateList():
// a click opens the record's detail window.
class NoteGridItem : public ui::ScrollingGridPane::GridItem {
public:
	NoteGridItem(spd::Ref<watabou::noosa::Image> icon, bool itemSprite,
	             std::function<void()> onClick)
	    : GridItem(std::move(icon), itemSprite), onClick_(std::move(onClick)) {
		init();
	}

	bool onClick(float px, float py) override {
		if (!inside(px, py)) return false;
		onClick_();
		return true;
	}

private:
	std::function<void()> onClick_;
};

}  // namespace

class WndJournal::NotesTab : public watabou::noosa::ui::Component {
public:
	void relayout() { layout(); }

	void updateList() {
		if (!grid) return;
		grid->addHeader(
		    "_" + messages::Messages::get(&NOTES_TAB, "title").str() + "_",
		    9, true);
		grid->addHeader(
		    messages::Messages::get(&NOTES_TAB, "desc").str(), 6, true);

		// Java: ArrayList<Notes.CustomRecord> customRecs =
		//           Notes.getRecords(Notes.CustomRecord.class);
		const spd::Class* const customClass = spd::findClass(
		    "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$"
		    "CustomRecord");
		if (customClass != nullptr) {
			const spd::ArrayList<spd::Ref<journal::Notes::Record>>
			    customRecs = journal::Notes::getRecords(customClass);
			if (!customRecs.isEmpty()) {
				grid->addHeader(
				    "_" +
				        messages::Messages::get(&NOTES_TAB, "custom_notes")
				            .str() +
				        "_ (" + std::to_string(customRecs.size()) + "/" +
				        std::to_string(
				            journal::Notes::customRecordLimit()) +
				        ")");
				for (const spd::Ref<journal::Notes::Record>& base :
				     customRecs) {
					spd::Ref<journal::Notes::CustomRecord> rec =
					    std::static_pointer_cast<
					        journal::Notes::CustomRecord>(base);
					const NoteIcon icon = recordIcon(*rec);
					spd::Ref<NoteGridItem> gridItem =
					    spd::makeRef<NoteGridItem>(
					        icon.image, icon.itemSprite, [rec]() {
						        // Java: Sample.INSTANCE.play(
						        //   Assets.Sounds.CLICK, .7f, .7f, 1.2f);
						        watabou::noosa::Sample::instance().play(
						            Assets::Sounds::CLICK, 0.7f, 1.2f);
						        scenes::GameScene::show(spd::makeRef<
						            ui::CustomNoteButton::
						                CustomNoteWindow>(
						            rec, WndJournal::INSTANCE,
						            nullptr, true));
					        });
					const spd::Ref<watabou::noosa::Visual> second =
					    recordSecondIcon(*rec);
					if (second != nullptr) {
						gridItem->addSecondIcon(second);
					}
					grid->addItem(gridItem);
				}
			}
		}

		// Java: for (int i = Statistics.deepestFloor; i > 0; i--).
		for (int i = Statistics::deepestFloor; i > 0; i--) {
			const spd::ArrayList<spd::Ref<journal::Notes::Record>> recs =
			    journal::Notes::getRecords(i);

			if (i == Dungeon::depth) {
				grid->addHeader(
				    "_" +
				    messages::Messages::get(&NOTES_TAB, "floor_header", i)
				        .str() +
				    "_");
			} else {
				grid->addHeader(
				    messages::Messages::get(&NOTES_TAB, "floor_header", i)
				        .str());
			}

			for (const spd::Ref<journal::Notes::Record>& rec : recs) {
				const NoteIcon icon = recordIcon(*rec);
				spd::Ref<NoteGridItem> gridItem =
				    spd::makeRef<NoteGridItem>(
				        icon.image, icon.itemSprite, [rec]() {
					        // Java: GameScene.show(new WndJournalItem(
					        //   rec.icon(), Messages.titleCase(rec.title()),
					        //   rec.desc())). Each call builds a new icon.
					        const NoteIcon clickIcon = recordIcon(*rec);
					        scenes::GameScene::show(
					            spd::makeRef<WndJournalItem>(
					                clickIcon.image,
					                messages::Messages::titleCase(
					                    rec->title())
					                    .str(),
					                rec->desc().str()));
				        });
				const spd::Ref<watabou::noosa::Visual> second =
				    recordSecondIcon(*rec);
				if (second != nullptr) {
					gridItem->addSecondIcon(second);
				}
				grid->addItem(gridItem);
			}
		}

		custom = spd::makeRef<ui::CustomNoteButton>();
		grid->content()->add(custom);
		custom->setPos(width_ - custom->width() - 1.0f, 0.0f);

		grid->setRect(x_, y_, width_, height_);
	}

protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();
		grid = ui::ScrollingGridPane::create();
		add(grid);
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();
		if (grid) grid->setRect(x_, y_, width_, height_);
	}

private:
	spd::Ref<ui::ScrollingGridPane> grid;
	spd::Ref<ui::CustomNoteButton> custom;
};

// ------------------------------------------------------------- CatalogTab

namespace {

// Java: addGridItems() decides the entry family with
// `Item.class.isAssignableFrom` / `Weapon.Enchantment...` / `Armor.Glyph...`.
// Without RTTI the catalog the classes come from answers it: only the
// ENCHANTMENTS and GLYPHS catalogs hold non-Item entries.
enum class CatalogFamily { ITEM, ENCHANTMENT, GLYPH };

CatalogFamily catalogFamily(journal::Catalog::Type cat) {
	if (cat == journal::Catalog::Type::ENCHANTMENTS) {
		return CatalogFamily::ENCHANTMENT;
	}
	if (cat == journal::Catalog::Type::GLYPHS) {
		return CatalogFamily::GLYPH;
	}
	return CatalogFamily::ITEM;
}

// Java's anonymous ScrollingGridPane.GridItem inside addGridItems(): a click
// opens WndJournalItem with the entry's title/description.
//
// The icon stays TYPED as an ItemSprite, because only ItemSprite's typed copy
// carries the glow across (Java's @Override copy does `other instanceof
// ItemSprite`; -fno-rtti cannot express that through Image::copy).
class CatalogGridItem : public ui::ScrollingGridPane::GridItem {
public:
	CatalogGridItem(spd::Ref<sprites::ItemSprite> icon, std::string title,
	                std::string desc)
	    : GridItem(icon, true),
	      icon_(std::move(icon)),
	      title_(std::move(title)),
	      desc_(std::move(desc)) {
		init();
		// GridItem::createChildren() copies the source through the untyped
		// Image overload, which drops the glow. Swap the displayed copy for
		// the typed source (its frame is the same, and it keeps the glow).
		if (icon_ != nullptr) {
			remove(this->icon.get());
			this->icon = icon_;
			add(this->icon);
		}
	}

	bool onClick(float px, float py) override {
		if (!inside(px, py)) return false;
		// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK, 0.7f, 0.7f, 1.2f ).
		watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK, 0.7f,
		                                       1.2f);
		// Java: Image sprite = new ItemSprite(); sprite.copy(icon).
		spd::Ref<sprites::ItemSprite> sprite =
		    spd::makeRef<sprites::ItemSprite>();
		if (icon_ != nullptr) sprite->copy(*icon_);
		const spd::Ref<WndJournalItem> wnd =
		    spd::makeRef<WndJournalItem>(sprite, title_, desc_);
		// Java: GameScene.show when the active scene is a GameScene, else
		// addToFront. -fno-rtti: the tracked instance IS the GameScene.
		if (watabou::noosa::Game::scene() != nullptr &&
		    watabou::noosa::Game::scene() ==
		        static_cast<watabou::noosa::Scene*>(scenes::GameScene::scene)) {
			scenes::GameScene::show(wnd);
		} else if (watabou::noosa::Game::scene() != nullptr) {
			watabou::noosa::Game::scene()->addToFront(wnd);
		}
		return true;
	}

private:
	spd::Ref<sprites::ItemSprite> icon_;
	std::string title_;
	std::string desc_;
};

// Java: private static void addGridItems( ScrollingGridPane grid,
// Collection<Class<?>> classes ) (:749-880).
void addGridItems(const spd::Ref<ui::ScrollingGridPane>& grid,
                  journal::Catalog::Type cat) {
	const CatalogFamily family = catalogFamily(cat);
	for (const spd::Class* cls : journal::Catalog::items(cat)) {
		if (cls == nullptr) continue;

		const bool seen = journal::Catalog::isSeen(cls);
		spd::Ref<sprites::ItemSprite> sprite;
		spd::Ref<watabou::noosa::Image> secondIcon;
		std::string title;
		std::string desc;

		if (family == CatalogFamily::ITEM) {
			// Java: (Item) Reflection.newInstance(itemClass).
			spd::Ref<items::Item> item(
			    static_cast<items::Item*>(spd::newInstance(cls->name)));
			if (item == nullptr) continue;

			if (seen) {
				// Java anonymizes these three while they are unidentified.
				if (item->isInstanceOf(
				        "com.shatteredpixel.shatteredpixeldungeon.items.rings."
				        "Ring")) {
					static_cast<items::rings::Ring&>(*item).anonymize();
				} else if (item->isInstanceOf(
				               "com.shatteredpixel.shatteredpixeldungeon.items."
				               "potions.Potion")) {
					static_cast<items::potions::Potion&>(*item).anonymize();
				} else if (item->isInstanceOf(
				               "com.shatteredpixel.shatteredpixeldungeon.items."
				               "scrolls.Scroll")) {
					static_cast<items::scrolls::Scroll&>(*item).anonymize();
				}
			}

			sprite = spd::makeRef<sprites::ItemSprite>(
			    item->image(), seen ? item->glowing() : nullptr);

			if (!seen) {
				if (item->isInstanceOf(
				        "com.shatteredpixel.shatteredpixeldungeon.items."
				        "potions.exotic.ExoticPotion")) {
					sprite->frame(sprites::ItemSpriteSheet::POTION_CRIMSON);
				}
				sprite->lightness(0.0f);
				title = "???";
				desc = messages::Messages::get(&CATALOG_TAB, "not_seen_item")
				           .str();
				desc += "\n\n" +
				        messages::Messages::get(item->messageClass(),
				                                "discover_hint")
				            .str();
			} else {
				title = messages::Messages::titleCase(item->name()).str();
				// Some items do not include direct stats (ClassArmor,
				// SpiritBow), Java shows their description instead.
				if (item->isInstanceOf(
				        "com.shatteredpixel.shatteredpixeldungeon.items.armor."
				        "ClassArmor") ||
				    item->isInstanceOf(
				        "com.shatteredpixel.shatteredpixeldungeon.items."
				        "SpiritBow")) {
					desc += item->desc().str();
				} else {
					desc += item->info().str();
				}

				const int uses = journal::Catalog::useCount(cls);
				if (uses > 1) {
					if (item->isUpgradable() ||
					    item->isInstanceOf(
					        "com.shatteredpixel.shatteredpixeldungeon.items."
					        "artifacts.Artifact")) {
						desc += "\n\n" +
						        messages::Messages::get(&CATALOG_TAB,
						                                "upgrade_count", uses)
						            .str();
					} else if (item->isInstanceOf(
					               "com.shatteredpixel.shatteredpixeldungeon."
					               "items.trinkets.Trinket")) {
						desc += "\n\n" +
						        messages::Messages::get(&CATALOG_TAB,
						                                "trinket_count", uses)
						            .str();
					} else if (item->isInstanceOf(
					               "com.shatteredpixel.shatteredpixeldungeon."
					               "items.Gold")) {
						desc += "\n\n" +
						        messages::Messages::get(&CATALOG_TAB,
						                                "gold_count", uses)
						            .str();
					} else if (item->isInstanceOf(
					               "com.shatteredpixel.shatteredpixeldungeon."
					               "items.EnergyCrystal")) {
						desc += "\n\n" +
						        messages::Messages::get(&CATALOG_TAB,
						                                "energy_count", uses)
						            .str();
					} else {
						desc += "\n\n" +
						        messages::Messages::get(&CATALOG_TAB,
						                                "use_count", uses)
						            .str();
					}
				}

				// Java: the mage's staff has 2 extra top pixels for its
				// particle effects; chop them off in the grid.
				if (item->isInstanceOf(
				        "com.shatteredpixel.shatteredpixeldungeon.items.staff."
				        "MagesStaff")) {
					watabou::utils::RectF frame = sprite->frame();
					frame.top += frame.height() / 8.0f;
					sprite->frame(frame);
				}

				if (item->icon != -1) {
					secondIcon = WndJournal::catalogSecondIcon(item->icon);
				}
			}
		} else if (family == CatalogFamily::ENCHANTMENT) {
			// Java: (Weapon.Enchantment) Reflection.newInstance(itemClass).
			spd::Ref<items::weapon::Weapon::Enchantment> ench(
			    static_cast<items::weapon::Weapon::Enchantment*>(
			        spd::newInstance(cls->name)));
			if (ench == nullptr) continue;
			if (seen) {
				sprite = spd::makeRef<sprites::ItemSprite>(
				    sprites::ItemSpriteSheet::WORN_SHORTSWORD,
				    ench->glowing());
				title =
				    messages::Messages::titleCase(ench->name()).str();
				desc = ench->desc().str();
			} else {
				sprite = spd::makeRef<sprites::ItemSprite>(
				    sprites::ItemSpriteSheet::WORN_SHORTSWORD);
				sprite->lightness(0.0f);
				title = "???";
				desc =
				    messages::Messages::get(&CATALOG_TAB,
				                            "not_seen_enchantment")
				        .str();
				desc += "\n\n" +
				        messages::Messages::get(ench->messageClass(),
				                                "discover_hint")
				            .str();
			}
		} else {
			// Java: (Armor.Glyph) Reflection.newInstance(itemClass).
			spd::Ref<items::armor::Armor::Glyph> glyph(
			    static_cast<items::armor::Armor::Glyph*>(
			        spd::newInstance(cls->name)));
			if (glyph == nullptr) continue;
			if (seen) {
				sprite = spd::makeRef<sprites::ItemSprite>(
				    sprites::ItemSpriteSheet::ARMOR_CLOTH,
				    glyph->glowing());
				title =
				    messages::Messages::titleCase(glyph->name()).str();
				desc = glyph->desc().str();
			} else {
				sprite = spd::makeRef<sprites::ItemSprite>(
				    sprites::ItemSpriteSheet::ARMOR_CLOTH);
				sprite->lightness(0.0f);
				title = "???";
				desc = messages::Messages::get(&CATALOG_TAB, "not_seen_glyph")
				           .str();
				desc += "\n\n" +
				        messages::Messages::get(glyph->messageClass(),
				                                "discover_hint")
				            .str();
			}
		}

		if (sprite == nullptr) continue;
		const spd::Ref<CatalogGridItem> gridItem =
		    spd::makeRef<CatalogGridItem>(sprite, title, desc);
		if (secondIcon != nullptr) gridItem->addSecondIcon(secondIcon);
		if (!seen) gridItem->hardLightBG(2.0f, 1.0f, 2.0f);
		grid->addItem(gridItem);
	}
}

// Java's anonymous ScrollingGridPane.GridItem inside addGridEntities(): a
// click opens WndJournalItem with the entity's icon/title/description.
class BestiaryGridItem : public ui::ScrollingGridPane::GridItem {
public:
	BestiaryGridItem(spd::Ref<watabou::noosa::Image> icon, std::string title,
	                 std::string desc,
	                 spd::Ref<actors::mobs::Mob> mob = nullptr,
	                 bool seen = false)
	    : GridItem(std::move(icon), false),
	      title_(std::move(title)),
	      desc_(std::move(desc)),
	      mob_(std::move(mob)),
	      seen_(seen) {
		init();
	}

	bool onClick(float px, float py) override {
		if (!inside(px, py)) return false;
		// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK, 0.7f, 0.7f, 1.2f ).
		watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK, 0.7f,
		                                       1.2f);
		// Java: image = seen && mob != null ? mob.sprite() : new Image(icon).
		// newSprite() is Java's "new instance per sprite() call" half without
		// the loud refusal for a sprite class the port has not got (the
		// catalog skipped those entries when it was built).
		spd::Ref<watabou::noosa::Image> image;
		if (seen_ && mob_ != nullptr) {
			image = mob_->newSprite();
		}
		if (image == nullptr) {
			image = spd::makeRef<watabou::noosa::Image>();
			if (icon) image->copy(*icon);
		}
		const spd::Ref<WndJournalItem> wnd =
		    spd::makeRef<WndJournalItem>(image, title_, desc_);
		if (watabou::noosa::Game::scene() != nullptr &&
		    watabou::noosa::Game::scene() ==
		        static_cast<watabou::noosa::Scene*>(scenes::GameScene::scene)) {
			scenes::GameScene::show(wnd);
		} else if (watabou::noosa::Game::scene() != nullptr) {
			watabou::noosa::Game::scene()->addToFront(wnd);
		}
		return true;
	}

private:
	std::string title_;
	std::string desc_;
	// Java's captured `finalMob` (null for trap/plant entries) and `seen`.
	spd::Ref<actors::mobs::Mob> mob_;
	bool seen_ = false;
};

// The class names the bestiary mob branch tests: Java's `instanceof` checks
// (:894-906) plus the unseen-entry `instanceof WandOfRegrowth.Lotus` (:921).
// Char has no isInstanceOf seam (-fno-rtti), so the exact JVM binary names are
// compared (the WandOfLivingEarth::isMimic convention). Java's instanceof
// includes subclasses: Mimic's three concrete subclasses are listed with it.
const char* const kMimicName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";
const char* const kGoldenMimicName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic";
const char* const kEbonyMimicName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.EbonyMimic";
const char* const kCrystalMimicName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic";
const char* const kPylonName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Pylon";
const char* const kCrystalSpireName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalSpire";
const char* const kWardName =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfWarding$Ward";
const char* const kWardSentryName =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfWarding$Ward$"
    "WardSentry";
const char* const kLotusName =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfRegrowth$Lotus";

bool isClass(const actors::Char& ch, const char* javaClassName) {
	return std::strcmp(ch.javaClassName(), javaClassName) == 0;
}

// Java: mob instanceof Mimic (true for GoldenMimic/EbonyMimic/CrystalMimic).
bool isMimic(const actors::Char& ch) {
	return isClass(ch, kMimicName) || isClass(ch, kGoldenMimicName) ||
	       isClass(ch, kEbonyMimicName) || isClass(ch, kCrystalMimicName);
}

// Java: Messages.get(mob, key), which walks the runtime class chain. The port
// has no per-mob MessageClass seam (Mob declares no messageClass()), so the
// exact binary name is used with no superclass fallback -- the same
// replacement WndInfoMob uses for a mob's name (WndInfoMob.cpp:51).
spd::String mobText(const actors::mobs::Mob& mob, const char* key) {
	const messages::MessageClass mobClass{mob.javaClassName(), nullptr};
	return messages::Messages::get(&mobClass, key);
}

// Java: private static void addGridEntities( ScrollingGridPane grid,
// Collection<Class<?>> classes ) (:881-1017).
//
// Java decides each entry's family with `Mob.class.isAssignableFrom` /
// `Trap...` / `Plant...`. Without RTTI the Bestiary category answers it: the
// TRAP and PLANT tables hold only traps and plants (the WandOfRegrowth plant
// forms included), every other table holds mobs only.
void addGridEntities(const spd::Ref<ui::ScrollingGridPane>& grid,
                     journal::Bestiary::Type bestiary) {
	for (const spd::Class* cls : journal::Bestiary::entities(bestiary)) {
		if (cls == nullptr) continue;

		const bool seen = journal::Bestiary::isSeen(cls);
		// Java: Mob mob = null; Image icon = null;
		spd::Ref<actors::mobs::Mob> mob;
		spd::Ref<watabou::noosa::Image> icon;
		std::string title;
		std::string desc;

		if (bestiary == journal::Bestiary::Type::TRAP) {
			spd::Ref<levels::traps::Trap> trap(
			    static_cast<levels::traps::Trap*>(
			        spd::newInstance(cls->name)));
			if (trap == nullptr) continue;
			icon = tiles::TerrainFeaturesTilemap::getTrapVisual(*trap);
			if (seen) {
				title =
				    messages::Messages::titleCase(trap->name()).str();
				desc = trap->desc().str();
				const int encounters =
				    journal::Bestiary::encounterCount(cls);
				if (encounters > 1) {
					desc += "\n\n" +
					        messages::Messages::get(&CATALOG_TAB,
					                                "trap_count",
					                                encounters)
					            .str();
				}
			} else {
				if (icon != nullptr) icon->lightness(0.0f);
				title = "???";
				desc = messages::Messages::get(&CATALOG_TAB,
				                               "not_seen_trap")
				           .str();
				desc += "\n\n" +
				        messages::Messages::get(trap->messageClass(),
				                                "discover_hint")
				            .str();
			}
		} else if (bestiary == journal::Bestiary::Type::PLANT) {
			spd::Ref<plants::Plant> plant(static_cast<plants::Plant*>(
			    spd::newInstance(cls->name)));
			if (plant == nullptr) continue;
			icon = tiles::TerrainFeaturesTilemap::getPlantVisual(*plant);
			if (seen) {
				title =
				    messages::Messages::titleCase(plant->name()).str();
				desc = plant->desc().str();
				const int encounters =
				    journal::Bestiary::encounterCount(cls);
				if (encounters > 1) {
					desc += "\n\n" +
					        messages::Messages::get(&CATALOG_TAB,
					                                "plant_count",
					                                encounters)
					            .str();
				}
			} else {
				if (icon != nullptr) icon->lightness(0.0f);
				title = "???";
				desc = messages::Messages::get(&CATALOG_TAB,
				                               "not_seen_plant")
				           .str();
				desc += "\n\n" +
				        messages::Messages::get(plant->messageClass(),
				                                "discover_hint")
				            .str();
			}
		} else {
			// Java: mob = (Mob) Reflection.newInstance(entityCls);
			mob = spd::Ref<actors::mobs::Mob>(
			    static_cast<actors::mobs::Mob*>(spd::newInstance(cls->name)));
			if (mob == nullptr) continue;

			// Java: if (mob instanceof Mimic || mob instanceof Pylon ||
			//             mob instanceof CrystalSpire)
			//           mob.alignment = Char.Alignment.ENEMY;
			if (isMimic(*mob) || isClass(*mob, kPylonName) ||
			    isClass(*mob, kCrystalSpireName)) {
				mob->alignment = actors::Char::Alignment::ENEMY;
			}
			// Java: if (mob instanceof WandOfWarding.Ward) { if (WardSentry)
			//           upgrade(3) x4; else upgrade(0); } (:897-906).
			// The name test is Java's instanceof; the downcast is then
			// checked by construction.
			if (isClass(*mob, kWardName) || isClass(*mob, kWardSentryName)) {
				items::wands::WandOfWarding::Ward& ward =
				    static_cast<items::wands::WandOfWarding::Ward&>(*mob);
				if (isClass(*mob, kWardSentryName)) {
					ward.upgrade(3);
					ward.upgrade(3);
					ward.upgrade(3);
					ward.upgrade(3);
				} else {
					ward.upgrade(0);
				}
			}

			// Java: CharSprite sprite = mob.sprite(); sprite.idle();
			// newSprite() is the port's factory half of Mob::sprite() for
			// callers that own the instance (Java's sprite() returns a NEW
			// sprite on every call); a sprite class the port has not got
			// yields null and the entry is skipped, like a null
			// trap/plant icon.
			spd::Ref<actors::sprites::CharSprite> sprite = mob->newSprite();
			if (sprite == nullptr) continue;
			// Java: Ward::sprite() (:426-431) is super.sprite() followed by
			// sprite.linkVisuals( this ). The port's Ward does not override
			// Mob::sprite(), so the link half is reproduced here; the tier
			// upgraded above is what linkVisuals selects the frame from.
			if (isClass(*mob, kWardName) || isClass(*mob, kWardSentryName)) {
				static_cast<actors::sprites::WardSprite*>(sprite.get())
				    ->linkVisuals(*mob);
			}
			sprite->idle();

			// Java: icon = new Image(sprite); -- MovieClip extends Image,
			// so this is Image's copy constructor on the sprite.
			icon = spd::makeRef<watabou::noosa::Image>(*sprite);

			if (seen) {
				// Java: title = Messages.titleCase(mob.name());
				//       desc = mob.description();
				title =
				    messages::Messages::titleCase(mobText(*mob, "name")).str();
				desc = mobText(*mob, "desc").str();
				const int encounters =
				    journal::Bestiary::encounterCount(cls);
				if (encounters > 1) {
					desc += "\n\n" +
					        messages::Messages::get(&CATALOG_TAB,
					                                "enemy_count",
					                                encounters)
					            .str();
				}
			} else {
				// Java: icon.lightness(0f); title = "???";
				icon->lightness(0.0f);
				title = "???";
				if (isClass(*mob, kLotusName)) {
					desc = messages::Messages::get(&CATALOG_TAB,
					                               "not_seen_plant")
					           .str();
				} else if (mob->alignment ==
				           actors::Char::Alignment::ENEMY) {
					desc = messages::Messages::get(&CATALOG_TAB,
					                               "not_seen_enemy")
					           .str();
				} else {
					desc = messages::Messages::get(&CATALOG_TAB,
					                               "not_seen_ally")
					           .str();
				}
				desc += "\n\n" + mobText(*mob, "discover_hint").str();
			}

			// Java: clip the sprite's bounds if it is larger than 17x17
			// (:931-946). width()/height() are Java's scaled getters.
			if (icon->widthScaled() >= 17 || icon->heightScaled() >= 17) {
				watabou::utils::RectF frame = icon->frame();

				const float wShrink =
				    frame.width() * (1.0f - 17.0f / icon->widthScaled());
				if (wShrink > 0) {
					frame.left += wShrink / 2.0f;
					frame.right -= wShrink / 2.0f;
				}
				const float hShrink =
				    frame.height() * (1.0f - 17.0f / icon->heightScaled());
				if (hShrink > 0) {
					frame.top += hShrink / 2.0f;
					frame.bottom -= hShrink / 2.0f;
				}
				icon->frame(frame);
			}
		}

		if (icon == nullptr) continue;
		const spd::Ref<BestiaryGridItem> gridItem =
		    spd::makeRef<BestiaryGridItem>(icon, title, desc, mob, seen);
		if (!seen) gridItem->hardLightBG(2.0f, 1.0f, 2.0f);
		grid->addItem(gridItem);
	}
}

}  // namespace

class WndJournal::CatalogTab : public watabou::noosa::ui::Component {
public:
	static constexpr int NUM_BUTTONS = 4;
	static int currentItemIdx;

	void relayout() { layout(); }

	void updateList() {
		if (!grid) return;

		grid->clear();

		for (int i = 0; i < NUM_BUTTONS; ++i) {
			if (i == currentItemIdx) {
				if (itemButtons[i]->icon()) {
					itemButtons[i]->icon()->color(ui::Window::TITLE_COLOR);
				}
			} else if (itemButtons[i]->icon()) {
				itemButtons[i]->icon()->resetColor();
			}
		}

		grid->scrollTo(0.0f, 0.0f);

		if (currentItemIdx == EQUIP_IDX) {
			int totalItems = 0;
			int totalSeen = 0;
			for (const journal::Catalog::Type catalog :
			     journal::Catalog::equipmentCatalogs) {
				totalItems += journal::Catalog::totalItems(catalog);
				totalSeen += journal::Catalog::totalSeen(catalog);
			}
			grid->addHeader("_" +
			                    messages::Messages::get(
			                        &CATALOG_TAB, "title_equipment")
			                        .str() +
			                    "_ (" + std::to_string(totalSeen) + "/" +
			                    std::to_string(totalItems) + ")",
			                9, true);

			for (const journal::Catalog::Type catalog :
			     journal::Catalog::equipmentCatalogs) {
				grid->addHeader(
				    "_" +
				        messages::Messages::titleCase(
				            journal::Catalog::title(catalog))
				            .str() +
				        "_ (" +
				        std::to_string(
				            journal::Catalog::totalSeen(catalog)) +
				        "/" +
				        std::to_string(
				            journal::Catalog::totalItems(catalog)) +
				        "):");
				addGridItems(grid, catalog);
			}
		} else if (currentItemIdx == CONSUM_IDX) {
			int totalItems = 0;
			int totalSeen = 0;
			for (const journal::Catalog::Type catalog :
			     journal::Catalog::consumableCatalogs) {
				totalItems += journal::Catalog::totalItems(catalog);
				totalSeen += journal::Catalog::totalSeen(catalog);
			}
			grid->addHeader("_" +
			                    messages::Messages::get(
			                        &CATALOG_TAB, "title_consumables")
			                        .str() +
			                    "_ (" + std::to_string(totalSeen) + "/" +
			                    std::to_string(totalItems) + ")",
			                9, true);

			for (const journal::Catalog::Type catalog :
			     journal::Catalog::consumableCatalogs) {
				grid->addHeader(
				    "_" +
				        messages::Messages::titleCase(
				            journal::Catalog::title(catalog))
				            .str() +
				        "_ (" +
				        std::to_string(
				            journal::Catalog::totalSeen(catalog)) +
				        "/" +
				        std::to_string(
				            journal::Catalog::totalItems(catalog)) +
				        "):");
				addGridItems(grid, catalog);
			}
		} else if (currentItemIdx == BESTIARY_IDX) {
			int totalItems = 0;
			int totalSeen = 0;
			for (const journal::Bestiary::Type bestiary :
			     journal::Bestiary::values()) {
				totalItems += journal::Bestiary::totalEntities(bestiary);
				totalSeen += journal::Bestiary::totalSeen(bestiary);
			}
			grid->addHeader("_" +
			                    messages::Messages::get(
			                        &CATALOG_TAB, "title_bestiary")
			                        .str() +
			                    "_ (" + std::to_string(totalSeen) + "/" +
			                    std::to_string(totalItems) + ")",
			                9, true);

			for (const journal::Bestiary::Type bestiary :
			     journal::Bestiary::values()) {
				grid->addHeader(
				    "_" +
				        messages::Messages::titleCase(
				            journal::Bestiary::title(bestiary))
				            .str() +
				        "_ (" +
				        std::to_string(
				            journal::Bestiary::totalSeen(bestiary)) +
				        "/" +
				        std::to_string(
				            journal::Bestiary::totalEntities(bestiary)) +
				        "):");
				addGridEntities(grid, bestiary);
			}
		} else {
			// Java: the lore branch of CatalogTab.updateList.
			int totalItems = 0;
			int totalSeen = 0;
			for (const journal::Document::Type doc :
			     journal::Document::values()) {
				if (!journal::Document::isLoreDoc(doc)) continue;
				for (const spd::String& page :
				     journal::Document::pageNames(doc)) {
					++totalItems;
					if (journal::Document::isPageFound(doc, page)) {
						++totalSeen;
					}
				}
			}
			grid->addHeader("_" +
			                    messages::Messages::get(
			                        &CATALOG_TAB, "title_lore")
			                        .str() +
			                    "_ (" + std::to_string(totalSeen) + "/" +
			                    std::to_string(totalItems) + ")",
			                9, true);

			for (const journal::Document::Type doc :
			     journal::Document::values()) {
				if (!journal::Document::isLoreDoc(doc)) continue;

				int docItems = 0;
				int docSeen = 0;
				for (const spd::String& page :
				     journal::Document::pageNames(doc)) {
					++docItems;
					if (journal::Document::isPageFound(doc, page)) {
						++docSeen;
					}
				}
				if (!journal::Document::anyPagesFound(doc)) {
					grid->addHeader("_???_ (" + std::to_string(docSeen) +
					                "/" + std::to_string(docItems) +
					                "):");
				} else {
					grid->addHeader(
					    "_" +
					        messages::Messages::titleCase(
					            journal::Document::title(doc))
					            .str() +
					        "_ (" + std::to_string(docSeen) + "/" +
					        std::to_string(docItems) + "):");
				}

				// Java: addGridDocuments(grid, doc).
				for (const spd::String& page :
				     journal::Document::pageNames(doc)) {
					const bool seen =
					    journal::Document::isPageFound(doc, page);
					const bool read =
					    journal::Document::isPageRead(doc, page);

					spd::Ref<watabou::noosa::Image> pageSprite =
					    lorePageSprite(doc);
					if (!seen) pageSprite->lightness(0.0f);

					spd::Ref<LoreGridItem> gridItem =
					    spd::makeRef<LoreGridItem>(pageSprite, doc, page,
					                               seen);
					if (seen) {
						// Java: BitmapText text = new BitmapText(
						//     Integer.toString(doc.pageIdx(page)+1),
						//     PixelScene.pixelFont);
						spd::Ref<watabou::noosa::BitmapText> pageNo =
						    scenes::PixelScene::renderTextBlock(
						        std::to_string(journal::Document::pageIdx(
						                           doc, page) +
						                       1),
						        6);
						gridItem->addSecondIcon(pageNo);
						if (!read) {
							gridItem->hardLightBG(0.6f, 1.0f, 2.0f);
						}
					} else {
						gridItem->hardLightBG(2.2f, 1.0f, 2.2f);
					}
					grid->addItem(gridItem);
				}
			}
		}

		grid->setRect(x_, itemButtons[NUM_BUTTONS - 1]->bottom() + 1.0f,
		              width_,
		              height_ -
		                  itemButtons[NUM_BUTTONS - 1]->height() - 1.0f);

		// Java: grid.scrollTo(0, scrollPositions[currentItemIdx]).
		grid->scrollTo(0.0f, scrollPositions[currentItemIdx]);
	}

	// Java's anonymous ScrollingGridPane override inside createChildren():
	//   scrollPositions[currentItemIdx] = content.camera.scroll.y;
	void update() override {
		watabou::noosa::ui::Component::update();
		if (grid) scrollPositions[currentItemIdx] = grid->scrollY();
	}

protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();

		for (int i = 0; i < NUM_BUTTONS; ++i) {
			spd::Ref<ui::RedButton> button = ui::RedButton::create("");
			button->setOnClick([this, i]() {
				currentItemIdx = i;
				updateList();
			});
			itemButtons.push_back(button);
			add(button);
		}
		itemButtons[EQUIP_IDX]->icon(spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::WEAPON_HOLDER, nullptr));
		itemButtons[CONSUM_IDX]->icon(spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::POTION_HOLDER, nullptr));
		itemButtons[BESTIARY_IDX]->icon(spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::MOB_HOLDER, nullptr));
		itemButtons[LORE_IDX]->icon(spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::DOCUMENT_HOLDER, nullptr));

		grid = ui::ScrollingGridPane::create();
		add(grid);
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();

		const int perRow = NUM_BUTTONS;
		const float buttonWidth = width_ / static_cast<float>(perRow);

		for (int i = 0; i < NUM_BUTTONS; ++i) {
			itemButtons[i]->setRect(
			    x_ + static_cast<float>(i % perRow) * buttonWidth,
			    y_ + static_cast<float>(i / perRow) *
			             static_cast<float>(ITEM_HEIGHT),
			    buttonWidth, static_cast<float>(ITEM_HEIGHT));
			scenes::PixelScene::align(itemButtons[i].get());
		}

		grid->setRect(x_,
		              itemButtons[NUM_BUTTONS - 1]->bottom() + 1.0f,
		              width_,
		              height_ - itemButtons[NUM_BUTTONS - 1]->height() -
		                  1.0f);
	}

private:
	static constexpr int EQUIP_IDX = 0;
	static constexpr int CONSUM_IDX = 1;
	static constexpr int BESTIARY_IDX = 2;
	static constexpr int LORE_IDX = 3;

	// Java: private static float[] scrollPositions = new float[NUM_BUTTONS];
	inline static float scrollPositions[NUM_BUTTONS] = {};

	std::vector<spd::Ref<ui::RedButton>> itemButtons;
	spd::Ref<ui::ScrollingGridPane> grid;
};

int WndJournal::CatalogTab::currentItemIdx = 0;

// Java: WndJournal.CatalogTab.currentItemIdx, reached from MenuPane.
int WndJournal::catalogItemIdx() {
	return CatalogTab::currentItemIdx;
}

void WndJournal::catalogItemIdx(int index) {
	CatalogTab::currentItemIdx = index;
}

// Java WndJournal.java:811-814 (inline in CatalogTab): the small second icon
// drawn over a catalog item's sprite. The sheet resolves through UiAtlas, so
// the lookup is retried on every call instead of pinning whatever the first
// miss returned: a loader installed after this window was first built still
// upgrades later icons, and a headless run gets the neutral 128x64 stand-in
// rather than a null texture.
//
// The frame geometry comes from sprites::ItemSpriteSheet::Icons::ensureFilm(),
// which retries the sheet through UiAtlas and rebuilds the film when it
// arrives late (the same late-loading rule as the sheet above).
spd::Ref<watabou::noosa::Image> WndJournal::catalogSecondIcon(int icon) {
	if (icon == -1) {
		return nullptr;
	}
	const watabou::noosa::TextureFilm* const film =
	    sprites::ItemSpriteSheet::Icons::ensureFilm();
	const watabou::utils::RectF* const frame =
	    film != nullptr ? film->get(icon) : nullptr;
	if (frame == nullptr) {
		return nullptr;
	}
	spd::Ref<watabou::noosa::Image> secondIcon =
	    spd::makeRef<watabou::noosa::Image>(
	        ui::uiAtlas(Assets::Sprites::ITEM_ICONS));
	secondIcon->frame(*frame);
	return secondIcon;
}

// -------------------------------------------------------------- BadgesTab

class WndJournal::BadgesTab : public watabou::noosa::ui::Component {
public:
	// Java: public static boolean global = false;
	inline static bool global = false;

	void relayout() { layout(); }

	void updateList() {
		if (btnLocal) {
			badgesLocal->visible = badgesLocal->active = !global;
			badgesGlobal->visible = badgesGlobal->active = global;

			btnLocal->textColor(global ? ui::Window::WHITE
			                           : ui::Window::TITLE_COLOR);
			btnGlobal->textColor(global ? ui::Window::TITLE_COLOR
			                            : ui::Window::WHITE);
		} else {
			badgesGlobal->visible = badgesGlobal->active = true;
		}
	}

protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();

		if (Dungeon::hero) {
			btnLocal = ui::RedButton::create(
			    messages::Messages::get(&BADGES_TAB, "this_run").str());
			btnLocal->setOnClick([this]() {
				global = false;
				updateList();
			});
			btnLocal->icon(ui::get(ui::Icons::BADGES));
			add(btnLocal);

			btnGlobal = ui::RedButton::create(
			    messages::Messages::get(&BADGES_TAB, "overall").str());
			btnGlobal->setOnClick([this]() {
				global = true;
				updateList();
			});
			btnGlobal->icon(ui::get(ui::Icons::BADGES));
			add(btnGlobal);

			// Java: <= 8 badges -> list, else grid.
			if (Badges::filterReplacedBadges(false).size() <= 8) {
				spd::Ref<ui::BadgesList> list = ui::BadgesList::create(false);
				badgesLocal = list;
				add(list);
			} else {
				spd::Ref<ui::BadgesGrid> grid =
				    spd::makeRef<ui::BadgesGrid>(false);
				badgesLocal = grid;
				add(grid);
			}
		} else {
			title = scenes::PixelScene::renderTextBlock(
			    messages::Messages::get(&BADGES_TAB, "title_main_menu")
			        .str(),
			    9);
			title->hardlight(ui::Window::TITLE_COLOR);
			add(title);
		}

		badgesGlobal = spd::makeRef<ui::BadgesGrid>(true);
		add(badgesGlobal);
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();

		if (btnLocal) {
			btnLocal->setRect(x_, y_, width_ / 2.0f, 18.0f);
			btnGlobal->setRect(x_ + width_ / 2.0f, y_, width_ / 2.0f, 18.0f);

			badgesLocal->setRect(x_, y_ + 20.0f, width_, height_ - 20.0f);
			badgesGlobal->setRect(x_, y_ + 20.0f, width_, height_ - 20.0f);
		} else {
			title->x = x_ + (width_ - title->widthScaled()) / 2.0f;
			title->y = y_ + (12.0f - title->heightScaled()) / 2.0f;

			badgesGlobal->setRect(x_, y_ + 14.0f, width_, height_ - 14.0f);
		}
	}

private:
	spd::Ref<ui::RedButton> btnLocal;
	spd::Ref<ui::RedButton> btnGlobal;
	spd::Ref<watabou::noosa::BitmapText> title;

	spd::Ref<watabou::noosa::ui::Component> badgesLocal;
	spd::Ref<watabou::noosa::ui::Component> badgesGlobal;
};

// Port additions, see WndJournal.h: BadgesTab's body is private to this file,
// and PixelScene::showBadge writes Java's public static global flag.
bool WndJournal::badgesTabGlobal() {
	return BadgesTab::global;
}

void WndJournal::badgesTabGlobal(bool global) {
	BadgesTab::global = global;
}

// ------------------------------------------------------------------ WndJournal

// Port addition, see the header: JournalScene builds exactly one tab.
spd::Ref<watabou::noosa::ui::Component> WndJournal::createSceneTab(
	watabou::noosa::Group& parent, int index, float x, float y, float width,
	float height) {
	spd::Ref<watabou::noosa::ui::Component> tab;
	switch (index) {
	case 1: {
		const spd::Ref<CatalogTab> t = spd::makeRef<CatalogTab>();
		t->init();
		tab = t;
		break;
	}
	case 2: {
		const spd::Ref<GuideTab> t = spd::makeRef<GuideTab>();
		t->init();
		tab = t;
		break;
	}
	case 3: {
		const spd::Ref<AlchemyTab> t = spd::makeRef<AlchemyTab>();
		t->init();
		tab = t;
		break;
	}
	case 0:
	default: {
		const spd::Ref<BadgesTab> t = spd::makeRef<BadgesTab>();
		t->init();
		tab = t;
		break;
	}
	}

	// Java's JournalScene order: add(tab) first (layout() reads the camera the
	// tab inherits from the scene), then setRect.
	parent.add(tab);
	tab->setRect(x, y, width, height);

	// JournalScene.updateList calls, in Java's order: setRect then updateList
	// (only for these two).
	if (index == 1) {
		static_cast<CatalogTab&>(*tab).updateList();
	} else if (index == 2) {
		static_cast<GuideTab&>(*tab).updateList();
	}
	return tab;
}

void WndJournal::updateAlchemyTab(watabou::noosa::ui::Component& tab) {
	static_cast<AlchemyTab&>(tab).updateList();
}

WndJournal::WndJournal() : WndTabbed() {
	if (INSTANCE != nullptr) {
		INSTANCE->hide();
	}

	// Java's onSignal override: JOURNAL closes the window. Added after
	// WndTabbed's tab listener, so (stack mode) it runs first.
	journalListener_ = spd::makeRef<JournalKeyListener>(this);
	watabou::input::KeyEvent::addKeyListener(journalListener_);

	const int width =
	    scenes::PixelScene::landscape() ? WIDTH_L : WIDTH_P;
	const int height =
	    scenes::PixelScene::landscape() ? HEIGHT_L : HEIGHT_P;

	resize(width, height);

	guideTab = spd::makeRef<GuideTab>();
	guideTab->init();
	add(guideTab);
	guideTab->setRect(0.0f, 0.0f, static_cast<float>(width),
	                  static_cast<float>(height));
	guideTab->updateList();

	alchemyTab = spd::makeRef<AlchemyTab>();
	alchemyTab->init();
	add(alchemyTab);
	alchemyTab->setRect(0.0f, 0.0f, static_cast<float>(width),
	                   static_cast<float>(height));

	notesTab = spd::makeRef<NotesTab>();
	notesTab->init();
	add(notesTab);
	notesTab->setRect(0.0f, 0.0f, static_cast<float>(width),
	                  static_cast<float>(height));
	notesTab->updateList();

	catalogTab = spd::makeRef<CatalogTab>();
	catalogTab->init();
	add(catalogTab);
	catalogTab->setRect(0.0f, 0.0f, static_cast<float>(width),
	                    static_cast<float>(height));
	catalogTab->updateList();

	badgesTab = spd::makeRef<BadgesTab>();
	badgesTab->init();
	add(badgesTab);
	badgesTab->setRect(0.0f, 0.0f, static_cast<float>(width),
	                   static_cast<float>(height));
	badgesTab->updateList();

	// Java's IconTab.hoverText() returns Messages.get(<tab>, "title").
	add(lambdaTab(
	    this, ui::get(ui::Icons::JOURNAL),
	    [this](bool value) {
		    notesTab->active = notesTab->visible = value;
		    if (value) last_index = 0;
	    },
	    messages::Messages::get(&NOTES_TAB, "title").str()));
	add(lambdaTab(
	    this, spd::makeRef<sprites::ItemSprite>(
	              sprites::ItemSpriteSheet::MASTERY, nullptr),
	    [this](bool value) {
		    guideTab->active = guideTab->visible = value;
		    if (value) last_index = 1;
	    },
	    messages::Messages::get(&GUIDE_TAB, "title").str()));
	add(lambdaTab(
	    this, ui::get(ui::Icons::ALCHEMY),
	    [this](bool value) {
		    alchemyTab->active = alchemyTab->visible = value;
		    if (value) last_index = 2;
	    },
	    messages::Messages::get(&ALCHEMY_TAB, "title").str()));
	add(lambdaTab(
	    this, ui::get(ui::Icons::CATALOG),
	    [this](bool value) {
		    catalogTab->active = catalogTab->visible = value;
		    if (value) last_index = 3;
	    },
	    messages::Messages::get(&CATALOG_TAB, "title").str()));
	add(lambdaTab(
	    this, ui::get(ui::Icons::BADGES),
	    [this](bool value) {
		    badgesTab->active = badgesTab->visible = value;
		    if (value) last_index = 4;
	    },
	    messages::Messages::get(&BADGES_TAB, "title").str()));

	layoutTabs();

	select(last_index);

	INSTANCE = this;
}

void WndJournal::offset(int xOffset, int yOffset) {
	ui::Window::offset(xOffset, yOffset);
	if (guideTab) guideTab->relayout();
	if (alchemyTab) alchemyTab->relayout();
	if (notesTab) notesTab->relayout();
	if (catalogTab) catalogTab->relayout();
}

WndJournal::~WndJournal() {
	if (journalListener_) {
		watabou::input::KeyEvent::removeKeyListener(journalListener_);
		journalListener_ = nullptr;
	}
	if (INSTANCE == this) INSTANCE = nullptr;
}

void WndJournal::destroy() {
	if (journalListener_) {
		watabou::input::KeyEvent::removeKeyListener(journalListener_);
		journalListener_ = nullptr;
	}
	WndTabbed::destroy();
}

void WndJournal::hide() {
	WndTabbed::hide();
	if (INSTANCE == this) INSTANCE = nullptr;
}

namespace {

const bool kRegisteredWndJournal =
	SPD_REGISTER_WINDOW(WndJournal::JAVA_NAME, WndJournal);

}  // namespace

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
