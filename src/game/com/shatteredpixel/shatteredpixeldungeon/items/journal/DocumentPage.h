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
// LOUD STUB: doPickUp(Hero, int) (:52-69). Its very first call,
// GameScene.pickUpJournal(this, pos), is unported; the rest needs
// GameScene.flashForDocument, WndJournal's tab state, Document's page registry
// and Sample. It aborts naming them.
//
// journal.Document IS NOT PORTED in this tree (the journal package has no C++
// port yet). Java's document() returns an enum constant; the port carries it
// as a pointer to a forward-declared opaque type, aliased as Document inside
// this class. Every consumer of it (document(), desc() in the subclasses,
// doPickUp, RegionLorePage::pageForDoc) is a loud stub until Document lands --
// there is no honest value to return without it, and returning null would
// silently change the item's identity.
//
// ASSETS: image = ItemSpriteSheet.MASTERY is not reproducible; image_ keeps
// Item's default 0 (the Dagger policy).
#pragma once

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

// The real Java package: com.shatteredpixel.shatteredpixeldungeon.journal.
// Forward-declared only; its owner will port the enum.
namespace journal {
class Document;
}  // namespace journal

namespace items {
namespace journal {

class DocumentPage : public Item {
public:
	// Java's enum reference, carried opaquely until journal.Document lands.
	using Document = ::spd::game::com::shatteredpixel::shatteredpixeldungeon::
		journal::Document;

	// Java's instance initialiser (:36-38).
	DocumentPage();

	// Java (:40): public abstract Document document();
	virtual Document* document() const = 0;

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
