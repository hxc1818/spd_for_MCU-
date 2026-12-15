// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.journal.
// DocumentPage (SPN v4.0.3), implementation. DocumentPage.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/DocumentPage.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace journal {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.DocumentPage";

// Java (:81): private static final String PAGE = "page";
const char* const PAGE = "page";

}  // namespace

// Java's instance initialiser (:36-38): image = ItemSpriteSheet.MASTERY, an
// unported asset id (see the header).
DocumentPage::DocumentPage() {}

// Java (:44-46).
void DocumentPage::page(const spd::String& pageValue) {
	page_ = pageValue;
}

// Java (:48-50).
spd::String DocumentPage::page() const {
	return page_;
}

// Java (:52-69).
bool DocumentPage::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	(void)hero;
	(void)pos;
	// Java (:54): GameScene.pickUpJournal(this, pos) -- the first unported
	// call. Everything after it needs more UI: flashForDocument, WndJournal's
	// tab state, Document's page registry, Sample and hero.spendAndNext.
	unportedMethod("DocumentPage::doPickUp",
	               "GameScene.pickUpJournal/flashForDocument, WndJournal, "
	               "journal.Document and Sample");
}

// Java (:71-74).
bool DocumentPage::isUpgradable() {
	return false;
}

// Java (:76-79).
bool DocumentPage::isIdentified() {
	return true;
}

// Java (:83-87): Item's keys first, then "page".
void DocumentPage::storeInBundle(spd::Bundle& bundle) const {
	Item::storeInBundle(bundle);
	bundle.putString(PAGE, page().c_str());
}

// Java (:89-93).
void DocumentPage::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);
	page_ = bundle.getString(PAGE);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* DocumentPage::javaClassName() const {
	return kName;
}

const messages::MessageClass* DocumentPage::staticMessageClass() {
	static const messages::MessageClass kDocumentPageClass{
		kName, Item::staticMessageClass()};
	return &kDocumentPageClass;
}

const messages::MessageClass* DocumentPage::messageClass() const {
	return staticMessageClass();
}

bool DocumentPage::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// DocumentPage is abstract in Java, so it is deliberately not registered.

}  // namespace journal
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
