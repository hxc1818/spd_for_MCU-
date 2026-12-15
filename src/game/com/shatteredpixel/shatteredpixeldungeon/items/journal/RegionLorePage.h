// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.journal.
// RegionLorePage (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/journal/
//   RegionLorePage.java (94 lines):
//
//   * the outer factory pageForDoc(Document) (:29-37), which maps each lore
//     document to its page class;
//   * the five nested static page classes (:39-92): Sewers, Prison, Caves,
//     City and Halls. Each one only sets an image (an unported asset id) and
//     overrides document(). All five are concrete DocumentPages and are
//     registered with their JVM binary names, e.g.
//     "...journal.RegionLorePage$Sewers".
//
// LOUD STUB: pageForDoc and every nested document() need journal.Document,
// which is not ported (see DocumentPage.h). The classes themselves, their save
// round trip (document's "page" key) and their identity seams are complete.
//
// ASSETS: the five `image = ItemSpriteSheet.*_PAGE` assignments are unported
// asset ids; image_ keeps Item's default 0 (the Dagger policy).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/DocumentPage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace journal {

class RegionLorePage {
public:
	// Java's enum reference, carried opaquely until journal.Document lands.
	using Document = ::spd::game::com::shatteredpixel::shatteredpixeldungeon::
		journal::Document;

	// Java (:29-37). LOUD STUB: the switch needs Document's enum constants.
	static spd::Ref<DocumentPage> pageForDoc(Document* doc);

	// Java (:39-48).
	class Sewers : public DocumentPage {
	public:
		Sewers();
		Document* document() const override;
		const char* javaClassName() const override;
		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};

	// Java (:50-59).
	class Prison : public DocumentPage {
	public:
		Prison();
		Document* document() const override;
		const char* javaClassName() const override;
		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};

	// Java (:61-70).
	class Caves : public DocumentPage {
	public:
		Caves();
		Document* document() const override;
		const char* javaClassName() const override;
		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};

	// Java (:72-81).
	class City : public DocumentPage {
	public:
		City();
		Document* document() const override;
		const char* javaClassName() const override;
		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};

	// Java (:83-92).
	class Halls : public DocumentPage {
	public:
		Halls();
		Document* document() const override;
		const char* javaClassName() const override;
		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};
};

}  // namespace journal
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
