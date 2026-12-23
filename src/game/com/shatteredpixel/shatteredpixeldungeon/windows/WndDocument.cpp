// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndDocument.
// See WndDocument.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndDocument.h"

#include <algorithm>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndStory.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Messages.get(this, ...) chain: WndDocument -> Window -> Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndDocumentClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndDocument",
    &kWindowClass};

// Java: Document.pageSprite() / pageSprite( String page ) (:169-215).
// Document does not carry the UI asset ids in the port (its header lists them
// as a UI-only skip), so the enum constructor's pageIcon/pageSprite table and
// the guidebook's per-page visuals are reproduced here with the ported Icons /
// ItemSprite / ItemSpriteSheet / ScrollOfIdentify.
spd::Ref<watabou::noosa::Image> documentPageSprite(
    journal::Document::Type doc, const spd::String& page) {
	using journal::Document;

	// Java: if (page.isEmpty() || !isPageFound(page)
	//           || this != ADVENTURERS_GUIDE) { ... }
	if (page.empty() || !Document::isPageFound(doc, page) ||
	    doc != Document::ADVENTURERS_GUIDE) {
		switch (doc) {
		case Document::Type::INTROS:
			// Document( Icons.STAIRS, true )
			return ui::get(ui::Icons::STAIRS);
		case Document::Type::ALCHEMY_GUIDE:
			return spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::ALCH_PAGE);
		case Document::Type::SEWERS_GUARD:
			return spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::SEWER_PAGE);
		case Document::Type::PRISON_WARDEN:
			return spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::PRISON_PAGE);
		case Document::Type::CAVES_EXPLORER:
			return spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::CAVES_PAGE);
		case Document::Type::CITY_WARLOCK:
			return spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::CITY_PAGE);
		case Document::Type::HALLS_KING:
			return spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::HALLS_PAGE);
		case Document::Type::ADVENTURERS_GUIDE:
		default:
			return spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::GUIDE_PAGE);
		}
	}

	// Java: the special per-page visuals for guidebook pages.
	const std::string name = page.str();
	if (name == Document::GUIDE_EXAMINING || name == Document::GUIDE_SEARCHING) {
		return ui::get(ui::Icons::MAGNIFY);
	}
	if (name == Document::GUIDE_SURPRISE_ATKS) {
		return ui::get(ui::Icons::SNAKE);
	}
	if (name == Document::GUIDE_IDING) {
		// Java: new ItemSprite( new ScrollOfIdentify() ). The item supplies
		// its image; the local item ends when this function returns (the
		// sprite keeps only the int image and the scroll has no glow).
		const spd::Ref<items::scrolls::ScrollOfIdentify> scroll =
		    spd::makeRef<items::scrolls::ScrollOfIdentify>();
		return spd::makeRef<sprites::ItemSprite>(scroll->image());
	}
	if (name == Document::GUIDE_FOOD) {
		return spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::PASTY);
	}
	if (name == Document::GUIDE_ALCHEMY) {
		return spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::TRINKET_CATA);
	}
	if (name == Document::GUIDE_DIEING) {
		return spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::TOMB);
	}
	if (name == "Strength") {
		return spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::GREATAXE);
	}
	if (name == "Upgrades") {
		return spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::RING_EMERALD);
	}
	if (name == "Looting") {
		return spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::CRYSTAL_KEY);
	}
	if (name == "Levelling") {
		return ui::get(ui::Icons::TALENT);
	}
	if (name == "Positioning") {
		return spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::SPIRIT_BOW);
	}
	if (name == "Magic") {
		return spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::WAND_FIREBOLT);
	}
	// case Document.GUIDE_INTRO: default:
	return spd::makeRef<sprites::ItemSprite>(
	    sprites::ItemSpriteSheet::MASTERY);
}

// Java's anonymous ScrollingListPane.ListItem subclass.
class DocumentListItem : public ui::ScrollingListPane::ListItem {
public:
	DocumentListItem(spd::Ref<watabou::noosa::Image> icon,
	                 journal::Document::Type doc, spd::String page,
	                 bool found, const std::string& text)
	    : ListItem(std::move(icon), std::string(), text),
	      doc_(doc),
	      page_(std::move(page)),
	      found_(found) {
		init();
	}

	bool onClick(float x, float y) override {
		// Java: if (inside( x, y ) && found) { ... } else return false;
		if (inside(x, y) && found_) {
			// Java: ShatteredPixelDungeon.scene().addToFront(
			//           new WndStory(doc.pageSprite(page),
			//                         doc.pageTitle(page),
			//                         doc.pageBody(page)));
			// The scene seam is the active GameScene.
			if (scenes::GameScene::scene != nullptr) {
				scenes::GameScene::scene->addToFront(spd::makeRef<WndStory>(
				    documentPageSprite(doc_, page_),
				    journal::Document::pageTitle(doc_, page_).str(),
				    journal::Document::pageBody(doc_, page_).str()));
			}
			// Java: doc.readPage(page);
			journal::Document::readPage(doc_, page_);
			// Java: hardlight(Window.WHITE);
			hardlight(ui::Window::WHITE);
			return true;
		}
		return false;
	}

private:
	journal::Document::Type doc_;
	spd::String page_;
	bool found_;
};

}  // namespace

// Java: Document.pageSprite()/pageSprite(String), declared here because the
// C++ Document does not carry the UI asset ids (see the header).
spd::Ref<watabou::noosa::Image> WndDocument::pageSprite(
    journal::Document::Type doc, const spd::String& page) {
	return documentPageSprite(doc, page);
}

// Java: public WndDocument(Document doc)
WndDocument::WndDocument(journal::Document::Type doc) : Window() {
	// Java: list = new ScrollingListPane(); add( list );
	list = ui::ScrollingListPane::create();
	add(list);

	// Java: list.addTitle(Messages.titleCase(doc.title()));
	list->addTitle(
	    messages::Messages::titleCase(journal::Document::title(doc)).str());

	// Java: for (String page : doc.pageNames())
	for (const spd::String& page : journal::Document::pageNames(doc)) {
		// Java: boolean found = doc.isPageFound(page);
		const bool found = journal::Document::isPageFound(doc, page);

		// Java: ScrollingListPane.ListItem item =
		//           new ScrollingListPane.ListItem(
		//               doc.pageSprite(),
		//               null,
		//               found ? Messages.titleCase(doc.pageTitle(page))
		//                     : Messages.titleCase(
		//                           Messages.get( this, "missing" ))) {
		//               onClick(...) {...} };
		const std::string text =
		    found ? messages::Messages::titleCase(
		                journal::Document::pageTitle(doc, page))
		                .str()
		          : messages::Messages::titleCase(
		                messages::Messages::get(&kWndDocumentClass, "missing"))
		                .str();

		// Java: doc.pageSprite() -- the no-argument overload, i.e. the
		// document-level icon (pageSprite("")).
		spd::Ref<watabou::noosa::Image> icon =
		    documentPageSprite(doc, spd::String(""));

		spd::Ref<DocumentListItem> item = spd::makeRef<DocumentListItem>(
		    std::move(icon), doc, page, found, text);

		// Java: if (!found) { item.hardlight(0x999999);
		//                      item.hardlightIcon(0x999999); }
		//       else if (!doc.isPageRead(page))
		//           item.hardlight(Window.TITLE_COLOR);
		if (!found) {
			item->hardlight(0x999999);
			item->hardlightIcon(0x999999);
		} else if (!journal::Document::isPageRead(doc, page)) {
			item->hardlight(ui::Window::TITLE_COLOR);
		}

		// Java: list.addItem(item);
		list->addItem(item);
	}

	// Java: resize(120, Math.min(144, (int)list.content().height()));
	resize(120, std::min(144, static_cast<int>(list->content()->height())));
	// Java: list.setRect(0, 0, width, height);
	list->setRect(0.0f, 0.0f, static_cast<float>(width()),
	              static_cast<float>(height()));
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
