// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.journal.Document
// (SPN v4.0.3). See Document.h for the scope and the representation
// decisions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Journal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace journal {

namespace {

const char* const kDocumentMessageClass =
	"com.shatteredpixel.shatteredpixeldungeon.journal.Document";
const messages::MessageClass kMessageClass = {kDocumentMessageClass, nullptr};

const char* const DOCUMENTS = "documents";

}  // namespace

const std::array<Document::Type, Document::COUNT>& Document::values() {
	static const std::array<Type, COUNT> kValues = {
		Type::ADVENTURERS_GUIDE, Type::ALCHEMY_GUIDE,

		Type::INTROS,           Type::SEWERS_GUARD,
		Type::PRISON_WARDEN,    Type::CAVES_EXPLORER,
		Type::CITY_WARLOCK,     Type::HALLS_KING,
	};
	return kValues;
}

const char* Document::typeName(Type doc) {
	static const char* const kNames[COUNT] = {
		"ADVENTURERS_GUIDE", "ALCHEMY_GUIDE", "INTROS",    "SEWERS_GUARD",
		"PRISON_WARDEN",     "CAVES_EXPLORER", "CITY_WARLOCK", "HALLS_KING",
	};
	return kNames[static_cast<int32_t>(doc)];
}

Document::Type Document::typeValueOf(const char* name) {
	for (Type doc : values()) {
		if (std::strcmp(typeName(doc), name) == 0) return doc;
	}
	spd::throwJavaException("IllegalArgumentException",
	                        "Document.valueOf(%s): no such constant",
	                        name != nullptr ? name : "null");
}

// ---------------------------------------------------------------------------
// Per-document state, including the page tables of the static initialiser
// (:259-332). Built on first use, so no cross-TU static-init dependency.
//
// DeviceCompat.isDebug() is false in a release build; the port has no debug
// build flag, so the documented default is Java's release value.
// ---------------------------------------------------------------------------

Document::State& Document::state(Type doc) {
	static std::array<State, COUNT> table = [] {
		std::array<State, COUNT> t;

		auto add = [&t](Type d, const char* page, int32_t value) {
			t[static_cast<int32_t>(d)].pagesStates.put(std::string(page),
			                                           value);
		};
		auto lore = [&t](Type d) {
			t[static_cast<int32_t>(d)].loreDocument = true;
		};

		// hero gets these when guidebook is collected
		add(Type::ADVENTURERS_GUIDE, GUIDE_INTRO, NOT_FOUND);
		add(Type::ADVENTURERS_GUIDE, GUIDE_EXAMINING, NOT_FOUND);
		add(Type::ADVENTURERS_GUIDE, GUIDE_SURPRISE_ATKS, NOT_FOUND);
		add(Type::ADVENTURERS_GUIDE, GUIDE_IDING, NOT_FOUND);
		add(Type::ADVENTURERS_GUIDE, GUIDE_FOOD, NOT_FOUND);
		add(Type::ADVENTURERS_GUIDE, GUIDE_ALCHEMY, NOT_FOUND);
		add(Type::ADVENTURERS_GUIDE, GUIDE_DIEING, NOT_FOUND);
		// given in sewers
		add(Type::ADVENTURERS_GUIDE, GUIDE_SEARCHING, NOT_FOUND);
		add(Type::ADVENTURERS_GUIDE, "Strength", NOT_FOUND);
		add(Type::ADVENTURERS_GUIDE, "Upgrades", NOT_FOUND);
		add(Type::ADVENTURERS_GUIDE, "Looting", NOT_FOUND);
		add(Type::ADVENTURERS_GUIDE, "Levelling", NOT_FOUND);
		add(Type::ADVENTURERS_GUIDE, "Positioning", NOT_FOUND);
		add(Type::ADVENTURERS_GUIDE, "Magic", NOT_FOUND);

		// given in sewers
		add(Type::ALCHEMY_GUIDE, "Potions", NOT_FOUND);
		add(Type::ALCHEMY_GUIDE, "Stones", NOT_FOUND);
		add(Type::ALCHEMY_GUIDE, "Energy_Food", NOT_FOUND);
		add(Type::ALCHEMY_GUIDE, "Exotic_Potions", NOT_FOUND);
		add(Type::ALCHEMY_GUIDE, "Exotic_Scrolls", NOT_FOUND);
		// given in prison
		add(Type::ALCHEMY_GUIDE, "Bombs", NOT_FOUND);
		add(Type::ALCHEMY_GUIDE, "Weapons", NOT_FOUND);
		add(Type::ALCHEMY_GUIDE, "Brews_Elixirs", NOT_FOUND);
		add(Type::ALCHEMY_GUIDE, "Spells", NOT_FOUND);

		lore(Type::INTROS);
		add(Type::INTROS, "Dungeon", READ);
		add(Type::INTROS, "Sewers", NOT_FOUND);
		add(Type::INTROS, "Prison", NOT_FOUND);
		add(Type::INTROS, "Caves", NOT_FOUND);
		add(Type::INTROS, "City", NOT_FOUND);
		add(Type::INTROS, "Halls", NOT_FOUND);

		lore(Type::SEWERS_GUARD);
		add(Type::SEWERS_GUARD, "new_position", NOT_FOUND);
		add(Type::SEWERS_GUARD, "dangerous", NOT_FOUND);
		add(Type::SEWERS_GUARD, "crabs", NOT_FOUND);
		add(Type::SEWERS_GUARD, "guild", NOT_FOUND);
		add(Type::SEWERS_GUARD, "lost", NOT_FOUND);
		add(Type::SEWERS_GUARD, "not_worth", NOT_FOUND);

		lore(Type::PRISON_WARDEN);
		add(Type::PRISON_WARDEN, "journal", NOT_FOUND);
		add(Type::PRISON_WARDEN, "recruits", NOT_FOUND);
		add(Type::PRISON_WARDEN, "mines", NOT_FOUND);
		add(Type::PRISON_WARDEN, "rotberry", NOT_FOUND);
		add(Type::PRISON_WARDEN, "no_support", NOT_FOUND);
		add(Type::PRISON_WARDEN, "letter", NOT_FOUND);

		lore(Type::CAVES_EXPLORER);
		add(Type::CAVES_EXPLORER, "expedition", NOT_FOUND);
		add(Type::CAVES_EXPLORER, "gold", NOT_FOUND);
		add(Type::CAVES_EXPLORER, "troll", NOT_FOUND);
		add(Type::CAVES_EXPLORER, "city", NOT_FOUND);
		add(Type::CAVES_EXPLORER, "alive", NOT_FOUND);
		add(Type::CAVES_EXPLORER, "report", NOT_FOUND);

		lore(Type::CITY_WARLOCK);
		add(Type::CITY_WARLOCK, "old_king", NOT_FOUND);
		add(Type::CITY_WARLOCK, "resistance", NOT_FOUND);
		add(Type::CITY_WARLOCK, "failure", NOT_FOUND);
		add(Type::CITY_WARLOCK, "more_powerful", NOT_FOUND);
		add(Type::CITY_WARLOCK, "new_power", NOT_FOUND);
		add(Type::CITY_WARLOCK, "seen_it", NOT_FOUND);

		lore(Type::HALLS_KING);
		add(Type::HALLS_KING, "Rejection", NOT_FOUND);
		add(Type::HALLS_KING, "amulet", NOT_FOUND);
		add(Type::HALLS_KING, "ritual", NOT_FOUND);
		add(Type::HALLS_KING, "new_king", NOT_FOUND);
		add(Type::HALLS_KING, "thing", NOT_FOUND);
		add(Type::HALLS_KING, KING_ATTRITION, NOT_FOUND);

		return t;
	}();
	return table[static_cast<int32_t>(doc)];
}

const std::string& Document::pageNameAt(Type doc, int pageIdx) {
	const std::vector<spd::HashMap<std::string, int32_t>::Entry>& entries =
		state(doc).pagesStates.entries();
	if (pageIdx < 0 || static_cast<size_t>(pageIdx) >= entries.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Document::pageNameAt(%s, %d): %d pages", typeName(doc), pageIdx,
			static_cast<int>(entries.size()));
	}
	return entries[static_cast<size_t>(pageIdx)].key;
}

// ---------------------------------------------------------------------------
// Page states (:66-167)
// ---------------------------------------------------------------------------

bool Document::findPage(Type doc, const spd::String& page) {
	State& s = state(doc);
	if (s.pagesStates.containsKey(page.str()) && s.pagesStates.get(page.str()) == NOT_FOUND) {
		s.pagesStates.put(page.str(), FOUND);
		Journal::saveNeeded = true;
		Badges::validateCatalogBadges();
		return true;
	}
	return false;
}

bool Document::findPage(Type doc, int pageIdx) {
	return findPage(doc, pageNameAt(doc, pageIdx));
}

bool Document::deletePage(Type doc, const spd::String& page) {
	State& s = state(doc);
	if (s.pagesStates.containsKey(page.str()) && s.pagesStates.get(page.str()) != NOT_FOUND) {
		s.pagesStates.put(page.str(), NOT_FOUND);
		Journal::saveNeeded = true;
		return true;
	}
	return false;
}

bool Document::deletePage(Type doc, int pageIdx) {
	return deletePage(doc, pageNameAt(doc, pageIdx));
}

bool Document::unreadPage(Type doc, const spd::String& page) {
	State& s = state(doc);
	if (s.pagesStates.containsKey(page.str()) && s.pagesStates.get(page.str()) == READ) {
		s.pagesStates.put(page.str(), FOUND);
		Journal::saveNeeded = true;
		return true;
	}
	return false;
}

bool Document::unreadPage(Type doc, int pageIdx) {
	// Java's own bug (:102-104): the int overload calls deletePage.
	return deletePage(doc, pageNameAt(doc, pageIdx));
}

bool Document::isPageFound(Type doc, const spd::String& page) {
	const State& s = state(doc);
	return s.pagesStates.containsKey(page.str()) && s.pagesStates.get(page.str()) > NOT_FOUND;
}

bool Document::isPageFound(Type doc, int pageIdx) {
	return isPageFound(doc, pageNameAt(doc, pageIdx));
}

bool Document::anyPagesFound(Type doc) {
	for (const int32_t val : state(doc).pagesStates.values()) {
		if (val != NOT_FOUND) return true;
	}
	return false;
}

bool Document::allPagesFound(Type doc) {
	for (const int32_t val : state(doc).pagesStates.values()) {
		if (val == NOT_FOUND) return false;
	}
	return true;
}

bool Document::readPage(Type doc, const spd::String& page) {
	State& s = state(doc);
	if (s.pagesStates.containsKey(page.str())) {
		s.pagesStates.put(page.str(), READ);
		Journal::saveNeeded = true;
		Badges::validateCatalogBadges();
		return true;
	}
	return false;
}

bool Document::readPage(Type doc, int pageIdx) {
	return readPage(doc, pageNameAt(doc, pageIdx));
}

bool Document::isPageRead(Type doc, const spd::String& page) {
	const State& s = state(doc);
	return s.pagesStates.containsKey(page.str()) && s.pagesStates.get(page.str()) == READ;
}

bool Document::isPageRead(Type doc, int pageIdx) {
	return isPageRead(doc, pageNameAt(doc, pageIdx));
}

spd::ArrayList<spd::String> Document::pageNames(Type doc) {
	spd::ArrayList<spd::String> out;
	for (const std::string& page : state(doc).pagesStates.keySet()) {
		out.add(spd::String(page));
	}
	return out;
}

int Document::pageIdx(Type doc, const spd::String& name) {
	int i = 0;
	for (const std::string& page : state(doc).pagesStates.keySet()) {
		if (page == name.str()) return i;
		i++;
	}
	return -1;
}

bool Document::isLoreDoc(Type doc) {
	return state(doc).loreDocument;
}

// ---------------------------------------------------------------------------
// Text (:222-244), through the Messages seam.
// ---------------------------------------------------------------------------

spd::String Document::title(Type doc) {
	return messages::Messages::get(&kMessageClass,
	                               spd::String(typeName(doc)) + ".title");
}

spd::String Document::discoverHint(Type doc) {
	return messages::Messages::get(
		&kMessageClass, spd::String(typeName(doc)) + ".discover_hint");
}

spd::String Document::pageTitle(Type doc, const spd::String& page) {
	return messages::Messages::get(
		&kMessageClass,
		spd::String(typeName(doc)) + "." + page + ".title");
}

spd::String Document::pageTitle(Type doc, int pageIdx) {
	return pageTitle(doc, pageNameAt(doc, pageIdx));
}

spd::String Document::pageBody(Type doc, const spd::String& page) {
	return messages::Messages::get(
		&kMessageClass,
		spd::String(typeName(doc)) + "." + page + ".body");
}

spd::String Document::pageBody(Type doc, int pageIdx) {
	return pageBody(doc, pageNameAt(doc, pageIdx));
}

// ---------------------------------------------------------------------------
// Save/load (:334-385)
// ---------------------------------------------------------------------------

void Document::store(spd::Bundle& bundle) {
	spd::Bundle docsBundle;
	for (Type doc : values()) {
		spd::Bundle pagesBundle;
		bool empty = true;
		const State& s = state(doc);
		for (const std::string& page : s.pagesStates.keySet()) {
			if (s.pagesStates.get(page) != NOT_FOUND) {
				pagesBundle.putInt(page.c_str(), s.pagesStates.get(page));
				empty = false;
			}
		}
		if (!empty) {
			docsBundle.putBundle(typeName(doc), pagesBundle);
		}
	}
	bundle.putBundle(DOCUMENTS, docsBundle);
}

void Document::restore(spd::Bundle& bundle) {
	if (!bundle.contains(DOCUMENTS)) {
		return;
	}
	const spd::Bundle docsBundle = bundle.getBundle(DOCUMENTS);
	for (Type doc : values()) {
		if (docsBundle.contains(typeName(doc))) {
			const spd::Bundle pagesBundle =
				docsBundle.getBundle(typeName(doc));
			State& s = state(doc);
			for (const std::string& page : s.pagesStates.keySet()) {
				if (pagesBundle.contains(page.c_str())) {
					s.pagesStates.put(page,
					                  pagesBundle.getInt(page.c_str()));
				}
			}
		}
	}
}

void Document::unload() {
	for (Type doc : values()) {
		State& s = state(doc);
		for (const std::string& page : s.pagesStates.keySet()) {
			s.pagesStates.put(page, NOT_FOUND);
		}
	}
}

}  // namespace journal
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
