// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.journal.
// AlchemyPage (SPN v4.0.3), implementation. AlchemyPage.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/AlchemyPage.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.AlchemyPage";

}  // namespace

// Java's instance initialiser (:30-32): image = ItemSpriteSheet.ALCH_PAGE, an
// unported asset id (see the header).
AlchemyPage::AlchemyPage() {}

// Java (:34-37): return Document.ALCHEMY_GUIDE;
DocumentPage::Document* AlchemyPage::document() const {
	unportedMethod("AlchemyPage::document",
	               "journal.Document (its enum constants and registry are not "
	               "ported)");
}

// Java (:39-42): Messages.get(this, "desc", document().pageTitle(page())).
spd::String AlchemyPage::desc() {
	unportedMethod("AlchemyPage::desc",
	               "journal.Document::pageTitle (journal.Document is not "
	               "ported)");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* AlchemyPage::javaClassName() const {
	return kName;
}

const messages::MessageClass* AlchemyPage::staticMessageClass() {
	static const messages::MessageClass kAlchemyPageClass{
		kName, DocumentPage::staticMessageClass()};
	return &kAlchemyPageClass;
}

const messages::MessageClass* AlchemyPage::messageClass() const {
	return staticMessageClass();
}

bool AlchemyPage::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       DocumentPage::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredAlchemyPage = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.journal.AlchemyPage",
	AlchemyPage);

}  // namespace

}  // namespace journal
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
