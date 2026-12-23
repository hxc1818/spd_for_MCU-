// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.journal.
// DocumentPage (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/journal/
//   DocumentPage.java (94 lines):
//
//   * the instance initialiser (:36-38) -- image only, an unported asset id;
//   * the page accessor pair (:42-50), the only real state this class adds;
//   * isUpgradable() (:71-74) = false and isIdentified() (:76-79) = true;
//   * Bundlable (:81-93) with Java's exact key "page" and key order
//     (Item's keys first, then page).
//
// LOUD STUB: doPickUp(Hero, int) (:52-69). GameScene.pickUpJournal/
// flashForDocument, WndJournal's tab state, journal.Document and Sample are
// ported except WndJournal.AlchemyTab.currentPageIdx, which has no public
// accessor outside WndJournal.cpp; the alchemy-guide branch aborts naming it.
//
// journal.Document IS PORTED (journal/Document.h): its enum becomes a scoped
// enum Type with static functions, so document() returns Document::Type by
// value exactly like Java's enum constant.
//
// ASSETS: image = ItemSpriteSheet.MASTERY is not reproducible; image_ keeps
// Item's default 0 (the Dagger policy).
#pragma once

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace journal {

class DocumentPage : public Item {
public:
	// Java's enum reference: Document::Type, the port of the enum.
	using Document = ::spd::game::com::shatteredpixel::shatteredpixeldungeon::
		journal::Document;

	// Java's instance initialiser (:36-38).
	DocumentPage();

	// Java (:40): public abstract Document document();
	virtual Document::Type document() const = 0;

	// Java (:44-50). The field is page_ (Java field `page`, method `page()`);
	// the parameter is pageValue so it does not shadow the method.
	void page(const spd::String& pageValue);
	spd::String page() const;

	// Java (:52-69): final in Java.
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override final;
	// C++ hides the one-argument base overload; Java keeps both.
	using Item::doPickUp;

	// Java (:71-74).
	bool isUpgradable() override;

	// Java (:76-79).
	bool isIdentified() override;

	// Java (:81-93).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:42): private String page; -- renamed page_, see above.
	spd::String page_;
};

}  // namespace journal
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
