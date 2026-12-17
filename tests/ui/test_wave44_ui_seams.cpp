// Tests for wave-44 lane D: UI/windows seam closures.
//
// WHAT THIS PINS
//  1. Assets::Splashes keeps every Java relative path (the staged payloads are
//     PNG bytes under the .jpg names - tools/stage_assets.py - so the names,
//     not the byte format, are the contract), with no duplicates.
//  2. Button's hover API is virtual: a subclass override dispatches through a
//     Button*, the defaults are Java's (empty text, no secondary action), and
//     killTooltip() is safe with no tooltip.
//  3. WndKeyBindings::staticMessageClass() is the class record the Toolbar and
//     the HUD tags use, and its wait/examine/inventory messages resolve.
//  4. WndHardNotification(icon, ...) builds the real IconTitle (the icon is
//     kept) instead of the text-only stand-in.
//  5. WndInfoSubclass appends the real tier-3 TalentsPane::TalentTierPane.
//  6. WndInfoArmorAbility appends the real tier-4 pane and sets
//     Ratmogrify::useRatroicEnergy from the exact binary class name.
//  7. The lore documents the WndJournal catalog tab now renders: exactly six
//     lore documents, each with pages, and INTROS' "Dungeon" page is found.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_banner.cpp.

#include <cstdio>
#include <set>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/Ratmogrify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/warrior/HeroicLeap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentsPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndHardNotification.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoSubclass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndKeyBindings.h"
#include "game/com/watabou/input/GameAction.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::GamesInProgress;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDAction;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::
    HeroClass;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::
    HeroSubClass;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::
    abilities::warrior::HeroicLeap;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::
    abilities::Ratmogrify;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::journal::Document;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::messages::Messages;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::
    ItemSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::
    ItemSpriteSheet;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Button;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::TalentsPane;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::
    IconTitle;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::
    WndHardNotification;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::
    WndInfoArmorAbility;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::
    WndInfoSubclass;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::
    WndKeyBindings;
using spd::game::com::watabou::input::GameAction;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Scene;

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

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkStr(const std::string& got, const std::string& want,
              const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want.c_str());
		++g_failures;
	}
}

spd::Ref<Scene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<Scene>();
	return g_scene;
}

// Exposes Button's protected hover API; the `override` specifiers prove the
// base declarations are virtual.
class ProbeButton : public Button {
public:
	ProbeButton() { init(); }

	std::string hoverThroughBase() { return hoverText(); }
	GameAction secondaryThroughBase() { return secondaryTooltipAction(); }

protected:
	std::string hoverText() override { return "Tip"; }
	GameAction secondaryTooltipAction() override {
		return SPDAction::INVENTORY_SELECTOR();
	}
	GameAction keyAction() override { return SPDAction::INVENTORY(); }
};

// The unmodified Button defaults.
class PlainButton : public Button {
public:
	PlainButton() { init(); }

	std::string publicHoverText() { return hoverText(); }
	GameAction publicSecondary() { return secondaryTooltipAction(); }
};

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	Game game(sceneFactory, 480, 320);
	game.create();
	game.render();

	// The talent panes resolve HEROIC_ENERGY's icon through Dungeon.hero or,
	// when there is none, GamesInProgress::selectedClass (the hero-select
	// flow); install the latter for this headless run, as HeroSelectScene
	// does before it builds talent UI.
	GamesInProgress::selectedClass = HeroClass::WARRIOR;

	// ------------------------------------------------ 1: splash names
	{
		const char* const splashes[] = {
		    Assets::Splashes::WARRIOR,      Assets::Splashes::MAGE,
		    Assets::Splashes::ROGUE,        Assets::Splashes::HUNTRESS,
		    Assets::Splashes::DUELIST,      Assets::Splashes::CLERIC,
		    Assets::Splashes::SEWERS,       Assets::Splashes::PRISON,
		    Assets::Splashes::CAVES,        Assets::Splashes::CITY,
		    Assets::Splashes::HALLS,        Assets::Splashes::Title::ARCHS,
		    Assets::Splashes::Title::BACK_CLUSTERS,
		    Assets::Splashes::Title::MID_MIXED,
		    Assets::Splashes::Title::FRONT_SMALL};

		// Exact Java paths: the .jpg splashes stay .jpg even though staging
		// writes PNG bytes under that name (see the header comment).
		checkStr(Assets::Splashes::WARRIOR, "splashes/warrior.jpg",
		         "warrior splash path");
		checkStr(Assets::Splashes::CLERIC, "splashes/cleric.jpg",
		         "cleric splash path");
		checkStr(Assets::Splashes::HALLS, "splashes/halls.jpg",
		         "halls splash path");
		checkStr(Assets::Splashes::Title::FRONT_SMALL,
		         "splashes/title/front_small.png",
		         "front_small title splash path");

		std::set<std::string> unique;
		for (const char* splash : splashes) {
			check(splash != nullptr && splash[0] != '\0',
			      "every splash name is non-empty");
			if (splash != nullptr) {
				unique.insert(std::string(splash));
				check(std::string(splash).rfind("splashes/", 0) == 0,
				      "every splash name is under splashes/");
			}
		}
		checkEq(static_cast<int>(unique.size()), 15,
		        "the 15 splash names are unique");
	}

	// ------------------------------------------------ 2: Button hover API
	{
		auto probe = spd::makeRef<ProbeButton>();
		checkStr(probe->hoverThroughBase(), "Tip",
		         "hoverText dispatches through Button*");
		check(probe->secondaryThroughBase() ==
		          SPDAction::INVENTORY_SELECTOR(),
		      "secondaryTooltipAction dispatches through Button*");

		auto plain = spd::makeRef<PlainButton>();
		checkStr(plain->publicHoverText(), "",
		         "Button's default hover text is empty (Java's null)");
		check(plain->publicSecondary() == GameAction::none(),
		      "Button's default secondary action is NONE");

		plain->killTooltip();
		check(true, "killTooltip is safe with no tooltip");
	}

	// ------------------------------------- 3: WndKeyBindings messages
	{
		const auto* cls = WndKeyBindings::staticMessageClass();
		check(cls != nullptr, "WndKeyBindings exposes its class record");
		if (cls != nullptr) {
			checkStr(cls->name,
			         "com.shatteredpixel.shatteredpixeldungeon.windows."
			         "WndKeyBindings",
			         "the class record keeps the binary name");
		}

		const char* const keys[] = {"wait", "examine", "inventory"};
		for (const char* key : keys) {
			const std::string text = Messages::get(cls, key).str();
			check(!text.empty(), "the key-binding message resolves");
			check(text != Messages::NO_TEXT_FOUND,
			      "the key-binding message is not a miss marker");
			check(!Messages::titleCase(text).str().empty(),
			      "the key-binding message has a title case");
		}
	}

	// -------------------------------- 4: WndHardNotification IconTitle
	{
		auto wnd = spd::makeRef<WndHardNotification>(
		    spd::makeRef<ItemSprite>(ItemSpriteSheet::GOLD, nullptr),
		    "Notice", "Read me", "OK", 1);
		g_scene->add(wnd);

		auto title = std::static_pointer_cast<IconTitle>(wnd->get(3));
		check(title != nullptr,
		      "the icon constructor builds the real IconTitle");
		if (title != nullptr) {
			check(title->imIcon != nullptr,
			      "the IconTitle keeps the supplied icon");
		}
		check(wnd->height() > 0, "the notification has a height");
		wnd->hide();
	}

	// -------------------------------- 5: WndInfoSubclass talent pane
	{
		auto wnd = spd::makeRef<WndInfoSubclass>(HeroClass::WARRIOR,
		                                        HeroSubClass::BERSERKER);
		g_scene->add(wnd);

		auto pane =
		    std::static_pointer_cast<TalentsPane::TalentTierPane>(wnd->get(5));
		check(pane != nullptr,
		      "the subclass window appends the tier-3 TalentTierPane");
		if (pane != nullptr) {
			check(pane->height() > 0, "the tier-3 pane has a height");
			check(!pane->buttons.isEmpty(),
			      "the tier-3 pane holds the warrior T3 talents");
		}
		check(wnd->height() > 0, "the subclass window has a height");
		wnd->hide();
	}

	// ------------------------------ 6: WndInfoArmorAbility talent pane
	{
		Ratmogrify::useRatroicEnergy = false;
		HeroicLeap leap;
		auto wnd = spd::makeRef<WndInfoArmorAbility>(HeroClass::WARRIOR,
		                                            leap);
		g_scene->add(wnd);

		auto pane =
		    std::static_pointer_cast<TalentsPane::TalentTierPane>(wnd->get(5));
		check(pane != nullptr,
		      "the armor-ability window appends the tier-4 TalentTierPane");
		if (pane != nullptr) {
			check(pane->height() > 0, "the tier-4 pane has a height");
			checkEq(static_cast<int>(pane->buttons.size()), 4,
			        "the tier-4 pane holds HeroicLeap's four talents");
		}
		check(!Ratmogrify::useRatroicEnergy,
		      "a non-Ratmogrify ability clears useRatroicEnergy");
		wnd->hide();

		Ratmogrify rat;
		auto wnd2 = spd::makeRef<WndInfoArmorAbility>(HeroClass::WARRIOR,
		                                             rat);
		g_scene->add(wnd2);
		check(Ratmogrify::useRatroicEnergy,
		      "Ratmogrify sets useRatroicEnergy by exact class name");
		wnd2->hide();
		Ratmogrify::useRatroicEnergy = false;
	}

	// ------------------------------------- 7: WndJournal lore data
	{
		// Do NOT call Document::unload() here: it deliberately resets every
		// page to NOT_FOUND (Java's unload), while the catalog in the real
		// game reads the restored/default journal state. The page table is
		// built once with Java's release defaults.
		int loreCount = 0;
		for (const Document::Type doc : Document::values()) {
			if (!Document::isLoreDoc(doc)) continue;
			++loreCount;
			check(!Document::pageNames(doc).isEmpty(),
			      "every lore document has pages");
			check(!Document::title(doc).str().empty(),
			      "every lore document has a title");
		}
		checkEq(loreCount, 6, "exactly six documents are lore documents");
		check(Document::isPageFound(Document::INTROS, "Dungeon"),
		      "INTROS' Dungeon page is found by default");
		check(Document::isPageRead(Document::INTROS, "Dungeon"),
		      "INTROS' Dungeon page starts read");
		check(!Document::isPageFound(Document::INTROS, "Sewers"),
		      "the other INTROS pages start unfound");
	}

	// Do not leak the hero-select class into anything else in this process.
	GamesInProgress::selectedClass.reset();

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave44_ui_seams: all %d checks passed\n", g_checks);
	return 0;
}
