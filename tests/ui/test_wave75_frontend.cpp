// Tests for the wave 75 frontend closures.
//
// WHAT THIS PINS
//  1. WndChangesTabbed really extends WndTabbed now (the adoption).
//  2. Mob::messageClass() is the chain WndJournal/WndInfoMob use: the runtime
//     class name, then Mob's Java ancestor tail, and Messages resolves the
//     mob's own keys plus a key defined only on the Mob superclass through it.
//  3. WndDocument::pageSprite reproduces Document.pageSprite(): the
//     per-document icon table, the guidebook's special page visuals once a
//     page is found, and the not-found fallback to the document icon.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdio>
#include <cstring>
#include <type_traits>

#include "compat/java_string.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/WndChangesTabbed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndDocument.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTabbed.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/RectF.h"

namespace spdn =
    spd::game::com::shatteredpixel::shatteredpixeldungeon;
using spdn::journal::Document;
using spdn::messages::Messages;
using spdn::sprites::ItemSpriteSheet;
using spdn::windows::WndDocument;
using spdn::windows::WndTabbed;
using spdn::ui::changelist::WndChangesTabbed;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::utils::RectF;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkStr(const spd::String& got, const char* want, const char* what) {
	++g_checks;
	if (!got.equals(want)) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

void checkSameFrame(const Image& got, const Image& want, const char* what) {
	++g_checks;
	const RectF g = got.frame();
	const RectF w = want.frame();
	if (g.left != w.left || g.top != w.top || g.right != w.right ||
	    g.bottom != w.bottom) {
		std::fprintf(stderr,
		             "FAIL: %s (got %f,%f,%f,%f want %f,%f,%f,%f)\n", what,
		             static_cast<double>(g.left), static_cast<double>(g.top),
		             static_cast<double>(g.right),
		             static_cast<double>(g.bottom),
		             static_cast<double>(w.left), static_cast<double>(w.top),
		             static_cast<double>(w.right),
		             static_cast<double>(w.bottom));
		++g_failures;
	}
}

void checkItemFrame(const Image& got, int imageId, const char* what) {
	++g_checks;
	const RectF* want = ItemSpriteSheet::film.get(imageId);
	if (want == nullptr) {
		std::fprintf(stderr, "FAIL: %s (no film entry for %d)\n", what,
		             imageId);
		++g_failures;
		return;
	}
	const RectF g = got.frame();
	if (g.left != want->left || g.top != want->top ||
	    g.right != want->right || g.bottom != want->bottom) {
		std::fprintf(stderr, "FAIL: %s (frame differs from image %d)\n", what,
		             imageId);
		++g_failures;
	}
}

}  // namespace

int main() {
	// ------------------------------- 1: WndChangesTabbed is a WndTabbed
	{
		static_assert(
		    std::is_base_of<WndTabbed, WndChangesTabbed>::value,
		    "WndChangesTabbed must adopt WndTabbed");
		check(std::is_base_of<WndTabbed, WndChangesTabbed>::value,
		      "WndChangesTabbed adopts WndTabbed");
		checkStr(WndChangesTabbed::numToNumeral(3), "III",
		          "numToNumeral still maps the tab labels");
	}

	// ------------------------- 2: the Mob message chain
	{
		const spd::Ref<spdn::actors::mobs::Rat> rat =
		    spd::makeRef<spdn::actors::mobs::Rat>();
		const spdn::messages::MessageClass* const mc = rat->messageClass();
		check(mc != nullptr, "the rat has a message class");
		if (mc != nullptr) {
			check(std::strcmp(
			          mc->name,
			          "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat") ==
			          0,
			      "the chain starts at the runtime class");
			check(mc->superclass != nullptr,
			      "the chain links to the Mob ancestor tail");
			if (mc->superclass != nullptr) {
				check(std::strcmp(
				          mc->superclass->name,
				          "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
				          "Mob") == 0,
				      "the tail starts at Mob");
			}
			checkStr(Messages::get(mc, "name"), "marsupial rat",
			         "the mob's own name resolves");
			check(!Messages::get(mc, "desc")
			           .equals(Messages::NO_TEXT_FOUND),
			      "the mob's own desc resolves");
			check(!Messages::get(mc, "died")
			           .equals(Messages::NO_TEXT_FOUND),
			      "a Mob-only key resolves through the superclass fallback");
		}
	}

	// ------------------------- 3: WndDocument::pageSprite
	{
		const spd::Ref<Texture> itemsTex = spd::makeRef<Texture>(
		    spd::makeRef<spd::game::com::watabou::noosa::Bitmap>(256, 512, 0u));
		const spd::Ref<Texture> iconsTex = spd::makeRef<Texture>(
		    spd::makeRef<spd::game::com::watabou::noosa::Bitmap>(128, 64, 0u));
		ItemSpriteSheet::init(itemsTex, iconsTex);

		const spd::String none("");

		// The enum constructor's icon table.
		checkItemFrame(*WndDocument::pageSprite(Document::ADVENTURERS_GUIDE, none),
		               ItemSpriteSheet::GUIDE_PAGE,
		               "the guidebook uses GUIDE_PAGE");
		checkItemFrame(*WndDocument::pageSprite(Document::ALCHEMY_GUIDE, none),
		               ItemSpriteSheet::ALCH_PAGE,
		               "the alchemy guide uses ALCH_PAGE");
		checkItemFrame(*WndDocument::pageSprite(Document::SEWERS_GUARD, none),
		               ItemSpriteSheet::SEWER_PAGE,
		               "the sewers guard uses SEWER_PAGE");
		checkSameFrame(*WndDocument::pageSprite(Document::INTROS, none),
		               *spdn::ui::get(spdn::ui::Icons::STAIRS),
		               "intros uses the Icons.STAIRS icon");

		// A not-found page keeps the document icon.
		checkItemFrame(
		    *WndDocument::pageSprite(Document::ADVENTURERS_GUIDE,
		                             spd::String("Examining")),
		    ItemSpriteSheet::GUIDE_PAGE,
		    "a not-found guide page falls back to the document icon");

		// Once found, the guidebook's per-page visuals take over.
		check(Document::findPage(Document::ADVENTURERS_GUIDE,
		                         spd::String("Examining")),
		      "Examining is found");
		checkSameFrame(
		    *WndDocument::pageSprite(Document::ADVENTURERS_GUIDE,
		                             spd::String("Examining")),
		    *spdn::ui::get(spdn::ui::Icons::MAGNIFY),
		    "Examining uses Icons.MAGNIFY");

		check(Document::findPage(Document::ADVENTURERS_GUIDE,
		                         spd::String("Surprise_Attacks")),
		      "Surprise_Attacks is found");
		checkSameFrame(
		    *WndDocument::pageSprite(Document::ADVENTURERS_GUIDE,
		                             spd::String("Surprise_Attacks")),
		    *spdn::ui::get(spdn::ui::Icons::SNAKE),
		    "Surprise_Attacks uses Icons.SNAKE");

		check(Document::findPage(Document::ADVENTURERS_GUIDE,
		                         spd::String("Identifying")),
		      "Identifying is found");
		const spd::Ref<spdn::items::scrolls::ScrollOfIdentify> scroll =
		    spd::makeRef<spdn::items::scrolls::ScrollOfIdentify>();
		checkItemFrame(
		    *WndDocument::pageSprite(Document::ADVENTURERS_GUIDE,
		                             spd::String("Identifying")),
		    scroll->image(), "Identifying uses the ScrollOfIdentify image");

		check(Document::findPage(Document::ADVENTURERS_GUIDE,
		                         spd::String("Food")),
		      "Food is found");
		checkItemFrame(
		    *WndDocument::pageSprite(Document::ADVENTURERS_GUIDE,
		                             spd::String("Food")),
		    ItemSpriteSheet::PASTY, "Food uses PASTY");

		check(Document::findPage(Document::ADVENTURERS_GUIDE,
		                         spd::String("Levelling")),
		      "Levelling is found");
		checkSameFrame(
		    *WndDocument::pageSprite(Document::ADVENTURERS_GUIDE,
		                             spd::String("Levelling")),
		    *spdn::ui::get(spdn::ui::Icons::TALENT),
		    "Levelling uses Icons.TALENT");

		// GUIDE_INTRO and unknown pages fall to MASTERY.
		check(Document::findPage(Document::ADVENTURERS_GUIDE,
		                         spd::String("Intro")),
		      "Intro is found");
		checkItemFrame(
		    *WndDocument::pageSprite(Document::ADVENTURERS_GUIDE,
		                             spd::String("Intro")),
		    ItemSpriteSheet::MASTERY, "Intro uses MASTERY");

		// A non-guidebook document ignores the page-level switch.
		checkItemFrame(*WndDocument::pageSprite(Document::SEWERS_GUARD,
		                                        spd::String("journal")),
		               ItemSpriteSheet::SEWER_PAGE,
		               "lore documents ignore the guidebook page switch");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d/%d checks failed\n", g_failures, g_checks);
		return 1;
	}
	std::printf("test_wave75_frontend: %d checks passed\n", g_checks);
	return 0;
}
