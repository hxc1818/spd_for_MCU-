// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.journal.
// GuidePage (SPN v4.0.3), implementation. GuidePage.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/GuidePage.h"

#include <cstring>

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
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.GuidePage";

}  // namespace

// Java's instance initialiser (:30-32): image = ItemSpriteSheet.GUIDE_PAGE, an
// unported asset id (see the header).
GuidePage::GuidePage() {}

// Java (:34-37): return Document.ADVENTURERS_GUIDE;
DocumentPage::Document* GuidePage::document() const {
	unportedMethod("GuidePage::document",
	               "journal.Document (its enum constants and registry are not "
	               "ported)");
}

// Java (:39-42): Messages.get(this, "desc", document().pageTitle(page())).
spd::String GuidePage::desc() {
	unportedMethod("GuidePage::desc",
	               "journal.Document::pageTitle (journal.Document is not "
	               "ported)");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* GuidePage::javaClassName() const {
	return kName;
}

const messages::MessageClass* GuidePage::staticMessageClass() {
	static const messages::MessageClass kGuidePageClass{
		kName, DocumentPage::staticMessageClass()};
	return &kGuidePageClass;
}

const messages::MessageClass* GuidePage::messageClass() const {
	return staticMessageClass();
}

bool GuidePage::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       DocumentPage::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredGuidePage = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.GuidePage",
	GuidePage);

}  // namespace

}  // namespace journal
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
