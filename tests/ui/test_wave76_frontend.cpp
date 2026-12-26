// Wave 76 lane D: frontend seams.
//
// WHAT THIS PINS
//  1. QuickRecipe::getRecipes(6): the ArcaneResin row is real -- one input
//     slot, an ArcaneResin output, Java's 16 px height and 62 px width -- and
//     every other page is still empty because its nested recipe classes live
//     in items/ and are not ported (each is documented at its case). Those
//     checks flip when the items-side recipes land.
//  2. Badges::badgeImage(MASTERY_COMBO) is the index BadgeBanner's highlight
//     seed uses now that Badges is ported, and BadgeBanner::image() frames
//     that 16x16 cell of an injected atlas.
//  3. ItemButton (the base of the reward slots in WndSadGhost, WndWandmaker
//     and WndResurrect since Wave 76): item()/slot()/clear() round-trip, the
//     child slot forwards a pointer click to the onClick() hook, and
//     onLongClick() is virtual.
//
// No gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <initializer_list>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BadgeBanner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/ArcaneResin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ExitButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickRecipe.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Badges;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::BadgeBanner;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::ArcaneResin;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::TitleScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::ExitButton;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::ItemButton;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::QuickRecipe;
using spd::game::com::watabou::input::PointerEvent;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Scene;
using spd::game::com::watabou::noosa::Texture;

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

spd::Ref<Scene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<Scene>();
	return g_scene;
}

void sendPointer(int x, int y, int id, PointerEvent::Type type, int button) {
	PointerEvent::addPointerEvent(
	    spd::makeRef<PointerEvent>(x, y, id, type, button));
	PointerEvent::processPointerEvents();
}

void clickPointer(int x, int y) {
	sendPointer(x, y, 0, PointerEvent::Type::DOWN, PointerEvent::LEFT);
	sendPointer(x, y, 0, PointerEvent::Type::UP, PointerEvent::LEFT);
}

// Concrete ItemButton: exposes the protected hooks.
class ProbeItemButton : public ItemButton {
public:
	int clicks = 0;
	int longs = 0;

	bool fireLongClick() { return onLongClick(); }

protected:
	void onClick() override {
		++clicks;
		ItemButton::onClick();
	}

	bool onLongClick() override {
		++longs;
		ItemButton::onLongClick();
		return true;
	}
};

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave76 frontend: all %d checks passed\n", g_checks);
	return 0;
}

}  // namespace

int main() {
	// ------------------------------------------------- 1: QuickRecipe rows
	{
		const auto rows = QuickRecipe::getRecipes(6);
		checkEq(rows.size(), 2,
		        "page 6 builds LiquidMetal and ArcaneResin rows");
		for (int i = 0; i < rows.size(); ++i) {
			const spd::Ref<QuickRecipe>& row = rows.get(i);
			check(row != nullptr, "page 6 row is a real object");
			if (row != nullptr) {
				checkEq(static_cast<int>(row->height()), 16,
				        "a QuickRecipe row is 16 px tall");
				checkEq(static_cast<int>(row->width()), 62,
				        "one padded input + arrow + output is 62 px");
			}
		}

		// All 9 Alchemy Guide pages (0..8) are populated with real recipes.
		checkEq(QuickRecipe::getRecipes(0).size(), 1,
		        "page 0 builds the SeedToPotion row");
		checkEq(QuickRecipe::getRecipes(1).size(), 12,
		        "page 1 builds 12 ScrollToStone rows");
		checkEq(QuickRecipe::getRecipes(2).size(), 7,
		        "page 2 builds 5 food rows + 2 separators");
		checkEq(QuickRecipe::getRecipes(3).size(), 12,
		        "page 3 builds 12 PotionToExotic rows");
		checkEq(QuickRecipe::getRecipes(4).size(), 12,
		        "page 4 builds 12 ScrollToExotic rows");
		checkEq(QuickRecipe::getRecipes(5).size(), 14,
		        "page 5 builds 10 EnhanceBomb rows + 4 separators");
		checkEq(QuickRecipe::getRecipes(7).size(), 16,
		        "page 7 builds 14 brew/elixir rows + 2 separators");
		const auto spellRows = QuickRecipe::getRecipes(8);
		check(spellRows.size() >= 13,
		      "page 8 builds 11 spell rows + layout separators");
		for (int page : {0, 1, 2, 3, 4, 5, 7, 8, 99}) {
			const auto pageRows = QuickRecipe::getRecipes(page);
			for (int i = 0; i < pageRows.size(); ++i) {
				const spd::Ref<QuickRecipe>& r = pageRows.get(i);
				if (r != nullptr) {
					checkEq(static_cast<int>(r->height()), 16,
					        "every non-null QuickRecipe row is 16 px tall");
				}
			}
		}
		// Java's `case 0: default:` falls through to the seed page.
		checkEq(QuickRecipe::getRecipes(99).size(), 1,
		        "an unknown page takes Java's default (seed) branch");
	}

	// -------------------------------------- 2: BadgeBanner's master seed
	{
		// 160 badge cells in one row: every Badge.image index fits.
		BadgeBanner::setTexture(spd::makeRef<Texture>(
		    spd::makeRef<Bitmap>(16 * 160, 16, 0xFF336699u)));

		const int masteryIndex =
		    Badges::badgeImage(Badges::Badge::MASTERY_COMBO);
		check(masteryIndex >= 0 && masteryIndex < 160,
		      "MASTERY_COMBO has an atlas cell");

		const spd::Ref<Image> badge = BadgeBanner::image(masteryIndex);
		check(badge != nullptr, "BadgeBanner::image returns an image");
		if (badge != nullptr) {
			checkEq(static_cast<int>(std::lround(badge->width)), 16,
			        "the badge cell is 16 px wide");
			checkEq(static_cast<int>(std::lround(badge->height)), 16,
			        "the badge cell is 16 px tall");
		}
	}

	// ---------------------------------------------------- 3: ItemButton
	{
		hal_stub_reset_display();
		hal_stub_reset_input();
		const int rc = hal_display_init(HAL_DISPLAY_W, HAL_DISPLAY_H);
		check(rc == HAL_OK, "display init");
		if (rc != HAL_OK) return finish();

		Game game(sceneFactory, HAL_DISPLAY_W, HAL_DISPLAY_H);
		game.create();
		game.render();
		check(g_scene != nullptr, "scene created on the first frame");
		if (g_scene == nullptr) {
			game.destroy();
			return finish();
		}

		auto btn = spd::makeRef<ProbeItemButton>();
		btn->init();
		btn->setRect(10.0f, 10.0f, 32.0f, 32.0f);
		g_scene->add(btn);

		check(btn->slot() != nullptr, "init builds the child slot");
		check(btn->item() == nullptr, "the slot starts empty");

		btn->item(spd::makeRef<ArcaneResin>());
		check(btn->item() != nullptr, "item() round-trips through the slot");

		clickPointer(20, 20);
		checkEq(btn->clicks, 1,
		        "the child slot forwards a pointer click to onClick()");

		check(btn->fireLongClick(), "onLongClick() is the virtual hook");
		checkEq(btn->longs, 1, "the subclass override runs once");

		btn->clear();
		check(btn->item() == nullptr, "clear() empties the slot");

		// ------------------------------------------- 4: ExitButton routing
		// On a non-title scene the button requests a switch to the title.
		auto exitBtn = spd::makeRef<ExitButton>();
		exitBtn->setPos(100.0f, 100.0f);
		g_scene->add(exitBtn);
		clickPointer(110, 110);
		check(!game.finished(),
		      "exit from a non-title scene does not quit");
		check(Game::switchingScene(),
		      "exit from a non-title scene requests the title");

		// The title scene itself: currentSceneFactory() is the -fno-rtti tag
		// for `Game.scene() instanceof TitleScene`, and exit quits there.
		game.render();  // builds the requested TitleScene
		game.render();
		game.render();
		auto* const title = static_cast<TitleScene*>(Game::scene());
		check(title != nullptr, "the exit request built the TitleScene");
		check(Game::currentSceneFactory() == &TitleScene::createScene,
		      "the scene-kind tag identifies the TitleScene");
		if (title != nullptr) {
			const spd::Ref<ExitButton> exitOnTitle = title->exitButton();
			check(exitOnTitle != nullptr,
			      "the desktop title scene has an exit button");
			if (exitOnTitle != nullptr) {
				clickPointer(static_cast<int>(exitOnTitle->centerX()),
				             static_cast<int>(exitOnTitle->centerY()));
				check(game.finished(),
				      "exit on the title quits instead of recreating it");
			}
		}

		game.destroy();
	}

	return finish();
}
