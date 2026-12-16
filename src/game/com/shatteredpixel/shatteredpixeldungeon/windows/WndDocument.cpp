// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndDocument.
// See WndDocument.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndDocument.h"

#include <algorithm>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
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

// Java's anonymous ScrollingListPane.ListItem subclass.
class DocumentListItem : public ui::ScrollingListPane::ListItem {
public:
	DocumentListItem(journal::Document::Type doc, spd::String page,
	                 bool found, const std::string& text)
	    : ListItem(nullptr, std::string(), text),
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
			// SEAM: pageSprite() is not ported (null icon), and the scene
			// seam is the active GameScene.
			if (scenes::GameScene::scene != nullptr) {
				scenes::GameScene::scene->addToFront(spd::makeRef<WndStory>(
				    nullptr, journal::Document::pageTitle(doc_, page_).str(),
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

		spd::Ref<DocumentListItem> item =
		    spd::makeRef<DocumentListItem>(doc, page, found, text);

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
