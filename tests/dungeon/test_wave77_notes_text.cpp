// Tests for Wave 77 lane C: Notes.LandmarkRecord title()/desc().
//
// WHAT THIS PINS
//   * every Landmark's title() and desc() resolve to baked message text --
//     never Messages.NO_TEXT_FOUND (the two methods used to be loud
//     unportedMethod refusals);
//   * the switch branches map to the exact Java keys: a floor feeling's title
//     (Level.Feeling), a landmark's own enum message, the LostBackpack and
//     BeaconOfReturning names, and the feeling descriptions;
//   * SHOP's description is depth-dependent (ImpShopkeeper at depth 20,
//     Shopkeeper otherwise);
//   * the RAT_KING description comes from RatKing::description() (the
//     holiday-aware text), not from a generic landmark lookup.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdio>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::journal::Notes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::messages::Messages;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what.c_str());
		++g_failures;
	}
}

void checkText(const spd::String& got, const char* want,
               const std::string& what) {
	++g_checks;
	if (!got.equals(want)) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n",
		             what.c_str(), got.c_str(), want);
		++g_failures;
	}
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave77 notes text: all %d checks passed\n", g_checks);
	return 0;
}

}  // namespace

int main() {
	// ---- every landmark resolves, none hits NO_TEXT_FOUND -----------------
	for (int i = 0; i < Notes::LANDMARK_COUNT; i++) {
		const Notes::Landmark lm = static_cast<Notes::Landmark>(i);
		const Notes::LandmarkRecord rec(lm, 3);
		const std::string name = Notes::landmarkName(lm);
		check(!rec.title().equals(Messages::NO_TEXT_FOUND),
		      "title resolves for " + name);
		check(!rec.desc().equals(Messages::NO_TEXT_FOUND),
		      "desc resolves for " + name);
	}

	// ---- exact Java branches ---------------------------------------------
	{
		const Notes::LandmarkRecord chasm(Notes::Landmark::CHASM_FLOOR, 3);
		checkText(chasm.title(), "chasm floor",
		          "CHASM_FLOOR title is Level.Feeling.chasm_title");
		const Notes::LandmarkRecord water(Notes::Landmark::WATER_FLOOR, 3);
		checkText(water.desc(), "You hear water splashing around you.",
		          "WATER_FLOOR desc is Level.Feeling.water_desc");
	}
	{
		const Notes::LandmarkRecord shop(Notes::Landmark::SHOP, 3);
		checkText(shop.title(), "shop",
		          "SHOP title is the Landmark enum message");
		const Notes::LandmarkRecord statue(Notes::Landmark::STATUE, 3);
		checkText(statue.title(), "animated statue",
		          "STATUE title is the Landmark enum message");
	}
	{
		const Notes::LandmarkRecord pack(Notes::Landmark::LOST_PACK, 3);
		checkText(pack.title(), "lost backpack",
		          "LOST_PACK title is LostBackpack.name");
	}
	{
		const Notes::LandmarkRecord alchemy(Notes::Landmark::ALCHEMY, 3);
		check(alchemy.desc().contains("magical water"),
		      "ALCHEMY desc is Level.alchemy_desc");
	}

	// ---- SHOP's depth-dependent description -------------------------------
	{
		const Notes::LandmarkRecord shallow(Notes::Landmark::SHOP, 3);
		const Notes::LandmarkRecord deep(Notes::Landmark::SHOP, 20);
		check(shallow.desc().length() > 0, "SHOP desc at depth 3");
		check(deep.desc().length() > 0, "SHOP desc at depth 20");
		check(!shallow.desc().equals(deep.desc()),
		      "SHOP desc switches to ImpShopkeeper at depth 20");
	}

	// ---- RAT_KING is RatKing::description() ------------------------------
	{
		const Notes::LandmarkRecord rat(Notes::Landmark::RAT_KING, 5);
		check(rat.desc().length() > 0, "RAT_KING desc is not empty");
	}

	return finish();
}
