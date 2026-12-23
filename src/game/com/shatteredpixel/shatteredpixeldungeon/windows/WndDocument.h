// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndDocument
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndDocument.java
//
// WHAT THIS IS: the journal document reader -- a scrolling list with the
// document title and one entry per page. Found pages show their title (and
// open a WndStory on click, marking the page read); missing pages are greyed
// out; unread pages are highlighted.
//
// PORT NOTES / SEAMS
//   * Document is a nested scoped enum in the port (Document::Type), not an
//     object; the parameter follows.
//   * Document::pageSprite() is not declared in the C++ Document (it is a UI
//     asset id, documented there as a UI-only skip). The .cpp reproduces its
//     Java body from the ported Icons / ItemSprite / ItemSpriteSheet /
//     ScrollOfIdentify: the list icon and the WndStory icon both use it.
//   * SEAM: ShatteredPixelDungeon.scene() is not ported; the WndStory is added
//     to the active GameScene when there is one.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollingListPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndDocument : public ui::Window {
public:
	// Java: public WndDocument(Document doc)
	explicit WndDocument(journal::Document::Type doc);

	// Port-only: Java's Document.pageSprite() / pageSprite(String)
	// (Document.java:169-215). The C++ Document does not declare them (they
	// return UI images), so the faithful body lives here; the list icon and
	// the WndStory icon both use it, and the tests pin the branches.
	static spd::Ref<watabou::noosa::Image> pageSprite(
	    journal::Document::Type doc, const spd::String& page);

private:
	// Java: private ScrollingListPane list;
	spd::Ref<ui::ScrollingListPane> list;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
