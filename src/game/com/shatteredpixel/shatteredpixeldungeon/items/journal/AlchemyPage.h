// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.journal.
// AlchemyPage (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/journal/
//   AlchemyPage.java (43 lines):
//
//   * the instance initialiser (:30-32) -- image only, an unported asset id;
//   * document() (:34-37) returns Document.ALCHEMY_GUIDE;
//   * desc() (:39-42) formats the alchemy page title into the "desc" message.
//
// LOUD STUBS: journal.Document is not ported (see DocumentPage.h), so
// document() aborts instead of fabricating an identity, and desc() cannot call
// Document::pageTitle().
//
// ASSETS: image = ItemSpriteSheet.ALCH_PAGE is not reproducible; image_ keeps
// Item's default 0 (the Dagger policy).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/DocumentPage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace journal {

class AlchemyPage : public DocumentPage {
public:
	AlchemyPage();

	// Java (:34-37). LOUD STUB: journal.Document is unported.
	Document* document() const override;

	// Java (:39-42). LOUD STUB: needs Document::pageTitle().
	spd::String desc() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace journal
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
