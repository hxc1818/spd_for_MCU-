// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.journal.Document
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/journal/
//   Document.java (387 lines)
//
// PORTED
//   * the eight documents in declaration order, each with its lore flag and
//     its ordered page table, including Java's exact default states (the
//     debug-only READ defaults are the release NOT_FOUND ones; INTROS
//     "Dungeon" is always READ);
//   * every page-state operation: findPage, deletePage, unreadPage,
//     isPageFound, anyPagesFound, allPagesFound, readPage, isPageRead,
//     pageNames, pageIdx -- including Java's own quirk that unreadPage(int)
//     calls deletePage(int);
//   * the Messages-backed title/discoverHint/pageTitle/pageBody;
//   * store/restore/unload with Java's exact "documents" key and the
//     per-document / per-page nesting, skipping NOT_FOUND pages exactly as
//     Java does.
//
// REPRESENTATION DECISIONS
//   * Java's enum becomes a nested scoped enum Type with static functions
//     and `Document::ADVENTURERS_GUIDE`-style aliases (the HeroClass rule:
//     a C++ enum has no methods and no per-constant state). Each constant's
//     mutable page table lives in a per-ordinal state array.
//   * pageIcon/pageSprite (Icons / ItemSpriteSheet) are UI asset ids and are
//     not represented; pageSprite() is therefore not declared.
//
// SKIPPED (documented, UI only, no ported caller)
//   * pageSprite()/pageSprite(String): needs Icons, ItemSprite, ScrollOfIdentify
//     and the item sprite sheet.
#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "compat/Bundle.h"
#include "compat/java_map.h"
#include "compat/java_string.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace journal {

class Document {
public:
	// Java: public enum Document (:37-47), declaration order.
	enum class Type : int32_t {
		ADVENTURERS_GUIDE,
		ALCHEMY_GUIDE,

		INTROS,
		SEWERS_GUARD,
		PRISON_WARDEN,
		CAVES_EXPLORER,
		CITY_WARLOCK,
		HALLS_KING,
	};
	static constexpr int32_t COUNT = 8;

	// Java spelling `Document.INTROS` (the enum constants of Type).
	static constexpr Type ADVENTURERS_GUIDE = Type::ADVENTURERS_GUIDE;
	static constexpr Type ALCHEMY_GUIDE = Type::ALCHEMY_GUIDE;
	static constexpr Type INTROS = Type::INTROS;
	static constexpr Type SEWERS_GUARD = Type::SEWERS_GUARD;
	static constexpr Type PRISON_WARDEN = Type::PRISON_WARDEN;
	static constexpr Type CAVES_EXPLORER = Type::CAVES_EXPLORER;
	static constexpr Type CITY_WARLOCK = Type::CITY_WARLOCK;
	static constexpr Type HALLS_KING = Type::HALLS_KING;

	// Java: values(), declaration order.
	static const std::array<Type, COUNT>& values();
	// Java: name() / valueOf().
	static const char* typeName(Type doc);
	static Type typeValueOf(const char* name);

	// Java: public static final int NOT_FOUND/FOUND/READ (:61-63).
	static constexpr int32_t NOT_FOUND = 0;
	static constexpr int32_t FOUND = 1;
	static constexpr int32_t READ = 2;

	// Java: public boolean findPage(String)/(int) (:66-78)
	static bool findPage(Type doc, const spd::String& page);
	static bool findPage(Type doc, int pageIdx);
	// Java: public boolean deletePage(String)/(int) (:80-91)
	static bool deletePage(Type doc, const spd::String& page);
	static bool deletePage(Type doc, int pageIdx);
	// Java: public boolean unreadPage(String)/(int) (:93-104). The int
	// overload calls deletePage in Java, and the port keeps that.
	static bool unreadPage(Type doc, const spd::String& page);
	static bool unreadPage(Type doc, int pageIdx);
	// Java: public boolean isPageFound(String)/(int) (:106-112)
	static bool isPageFound(Type doc, const spd::String& page);
	static bool isPageFound(Type doc, int pageIdx);
	// Java: public boolean anyPagesFound()/allPagesFound() (:114-130)
	static bool anyPagesFound(Type doc);
	static bool allPagesFound(Type doc);
	// Java: public boolean readPage(String)/(int) (:132-144)
	static bool readPage(Type doc, const spd::String& page);
	static bool readPage(Type doc, int pageIdx);
	// Java: public boolean isPageRead(String)/(int) (:146-152)
	static bool isPageRead(Type doc, const spd::String& page);
	static bool isPageRead(Type doc, int pageIdx);
	// Java: public Collection<String> pageNames() (:154-156)
	static spd::ArrayList<spd::String> pageNames(Type doc);
	// Java: public int pageIdx(String name) (:158-167)
	static int pageIdx(Type doc, const spd::String& name);

	// Java: public boolean isLoreDoc() (:217-220)
	static bool isLoreDoc(Type doc);

	// Java: title() (:222-224), discoverHint() (:226-228),
	// pageTitle(String)/(int) (:230-236), pageBody(String)/(int) (:238-244).
	static spd::String title(Type doc);
	static spd::String discoverHint(Type doc);
	static spd::String pageTitle(Type doc, const spd::String& page);
	static spd::String pageTitle(Type doc, int pageIdx);
	static spd::String pageBody(Type doc, const spd::String& page);
	static spd::String pageBody(Type doc, int pageIdx);

	// Java: store (:336-356) / restore (:358-377) / unload (:379-385).
	static void store(spd::Bundle& bundle);
	static void restore(spd::Bundle& bundle);
	static void unload();

	// Java's guide page-name constants (:246-256).
	static constexpr const char* GUIDE_INTRO = "Intro";
	static constexpr const char* GUIDE_EXAMINING = "Examining";
	static constexpr const char* GUIDE_SURPRISE_ATKS = "Surprise_Attacks";
	static constexpr const char* GUIDE_IDING = "Identifying";
	static constexpr const char* GUIDE_FOOD = "Food";
	static constexpr const char* GUIDE_ALCHEMY = "Alchemy";
	static constexpr const char* GUIDE_DIEING = "Dieing";
	static constexpr const char* GUIDE_SEARCHING = "Searching";
	static constexpr const char* KING_ATTRITION = "attrition";

private:
	// Java's per-constant fields: the ordered page table and the lore flag.
	struct State {
		bool loreDocument = false;
		spd::LinkedHashMap<std::string, int32_t> pagesStates;
	};

	// The per-document state, built on first use (see the .cpp).
	static State& state(Type doc);
	// Java's `pagesStates.keySet().toArray(new String[0])[pageIdx]`.
	static const std::string& pageNameAt(Type doc, int pageIdx);
};

}  // namespace journal
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
