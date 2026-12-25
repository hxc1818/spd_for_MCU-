// Tests for the wave-37 UI unification: the ui/ and services/ seams plus the
// windows that were finished in this batch.
//
// WHAT THIS PINS
//  1. GLog is the real message bus: GameLog registers on GLog::update, receives
//     dispatched lines, strips Java's colour prefixes, honours NEW_LINE, and a
//     second GameLog replaces the first listener (Signal.replace semantics).
//  2. The GameLog listener is removed when the log is destroyed, so the static
//     signal never holds a dangling log.
//  3. News::parseArticleIcon decodes the "ICON: <name>" and "ITEM: <int>"
//     formats, and falls back to the news icon for an unknown icon name, a
//     malformed item id and the filename-based format (which the port has no
//     asset lookup for).
//  4. ExitButton returns to TitleScene from a menu scene and from an in-game
//     scene instead of quitting, quits when no scene is active, and its hover
//     text is the ported "back" binding.
//  5. WndBag: no hero means no bag tabs; with a hero the backpack and each bag
//     become tabs and one is selected. hide() clears INSTANCE.
//  6. WndHero keeps its 120x120 frame and three icon tabs.
//  7. WndSettings keeps six tabs and the landscape width.
//  8. WndBlacksmith and its WndReforge child build at their Java sizes.
//
// Headless: a plain Game + PixelScene factory, no HAL init. The item sprite
// sheet is initialised with solid textures exactly like test_item_sprite.cpp.

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Blacksmith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/VelvetPouch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/services/news/News.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/services/news/NewsArticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ExitButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/GameLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBlacksmith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndHero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndSettings.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::mobs::npcs::Blacksmith;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::bags::Bag;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::bags::VelvetPouch;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::services::news::News;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::services::news::NewsArticle;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::ExitButton;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::GameLog;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Icons;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::RenderedTextBlock;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::utils::GLog;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndBag;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndBlacksmith;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndHero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndSettings;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Image;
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

spd::Ref<PixelScene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<PixelScene>();
	return g_scene;
}

// Exposes ExitButton's protected click/hover hooks.
class ProbeExitButton : public ExitButton {
public:
	using ExitButton::hoverText;
	using ExitButton::onClick;
};

// Exposes WndTabbed's protected tab list.
class ProbeBag : public WndBag {
public:
	ProbeBag(Bag* bag, spd::Ref<ItemSelector> selector)
	    : WndBag(bag, std::move(selector)) {}

	int tabCount() const { return static_cast<int>(tabs.size()); }
	WndTabbed::Tab* selectedTab() const { return selected; }
};

class ProbeHero : public WndHero {
public:
	int tabCount() const { return static_cast<int>(tabs.size()); }
};

class ProbeSettings : public WndSettings {
public:
	int tabCount() const { return static_cast<int>(tabs.size()); }
};

}  // namespace

int main() {
	// ------------------------------------------------- 1: GLog constants
	{
		// Java GLog (:38-42) -- the exact strings the log parses.
		checkStr(GLog::POSITIVE, "++ ", "GLog.POSITIVE");
		checkStr(GLog::NEGATIVE, "-- ", "GLog.NEGATIVE");
		checkStr(GLog::WARNING, "** ", "GLog.WARNING");
		checkStr(GLog::HIGHLIGHT, "@@ ", "GLog.HIGHLIGHT");
		checkStr(GLog::NEW_LINE, "\n", "GLog.NEW_LINE");
	}

	// --------------------------------- 2: GameLog listens on GLog::update
	{
		GLog::update.removeAll();
		GameLog::wipe();

		auto log = spd::makeRef<GameLog>();
		checkEq(GLog::update.numListeners(), 1,
		        "the GameLog constructor registers on GLog.update");

		// GLog.p dispatches through the static signal into the log.
		GLog::p("hello");
		checkEq(static_cast<int>(log->length), 0,
		        "the line is buffered until update()");
		log->update();
		checkEq(static_cast<int>(log->length), 1,
		        "update() materialises the buffered line");
		auto line = std::static_pointer_cast<RenderedTextBlock>(log->get(0));
		checkStr(line->text(), "hello",
		         "the POSITIVE prefix is stripped before rendering");

		// GLog.h is the HIGHLIGHT prefix; GLog.n the negative one. A different
		// colour opens a new line instead of merging.
		GLog::h("world");
		log->update();
		checkEq(static_cast<int>(log->length), 2,
		        "a different colour starts a new line");
		auto line2 = std::static_pointer_cast<RenderedTextBlock>(log->get(1));
		checkStr(line2->text(), "world",
		         "the HIGHLIGHT prefix is stripped before rendering");

		// NEW_LINE resets the merge target: the next same-colour line is new.
		GLog::newLine();
		GLog::p("again");
		log->update();
		checkEq(static_cast<int>(log->length), 3,
		        "GLog.newLine() forces the next line to be separate");

		// onSignal is the Listener entry point and always returns false
		// (Java never consumes the message).
		check(!log->onSignal(spd::String("direct")),
		      "onSignal returns false like Java");
		log->update();
		checkEq(static_cast<int>(log->length), 4,
		        "direct onSignal text is materialised by update()");

		// A second log replaces the first: Signal.replace keeps one listener.
		{
			auto log2 = spd::makeRef<GameLog>();
			checkEq(GLog::update.numListeners(), 1,
			        "a new GameLog replaces the previous listener");
			// recreateLines() replays the static entries into the new log,
			// so count the lines it starts with.
			const int before = static_cast<int>(log2->length);
			GLog::p("second");
			log2->update();
			checkEq(static_cast<int>(log2->length), before + 1,
			        "the replacement log receives the line");
		}
		checkEq(GLog::update.numListeners(), 0,
		        "destroying the log removes its listener");

		GameLog::wipe();
		GLog::update.removeAll();
	}

	// ------------------------------------- 3: News::parseArticleIcon
	{
		// The item sheet is normally initialised by the platform assets.
		spd::Ref<spd::game::com::watabou::noosa::Texture> itemsTex =
		    spd::makeRef<spd::game::com::watabou::noosa::Texture>(
		        spd::makeRef<Bitmap>(256, 128, 0u));
		spd::Ref<spd::game::com::watabou::noosa::Texture> iconsTex =
		    spd::makeRef<spd::game::com::watabou::noosa::Texture>(
		        spd::makeRef<Bitmap>(128, 64, 0u));
		ItemSpriteSheet::init(itemsTex, iconsTex);

		NewsArticle iconArticle("t", "ICON: NEWS", 0);
		spd::Ref<Image> icon = News::parseArticleIcon(iconArticle);
		check(icon != nullptr, "ICON: NEWS returns an image");

		NewsArticle changesArticle("t", "ICON: CHANGES", 0);
		spd::Ref<Image> changes = News::parseArticleIcon(changesArticle);
		check(changes != nullptr, "ICON: CHANGES returns an image");

		NewsArticle unknownIcon("t", "ICON: NOT_A_REAL_ICON", 0);
		spd::Ref<Image> fallback = News::parseArticleIcon(unknownIcon);
		check(fallback != nullptr,
		      "an unknown ICON name falls back to the news icon");
		check(fallback->frame().left ==
		          News::parseArticleIcon(iconArticle)->frame().left,
		      "the unknown-name fallback is the NEWS frame");

		NewsArticle itemArticle("t", "ITEM: 42", 0);
		spd::Ref<Image> item = News::parseArticleIcon(itemArticle);
		check(item != nullptr, "ITEM: 42 returns an item sprite");

		NewsArticle badItem("t", "ITEM: not-a-number", 0);
		spd::Ref<Image> bad = News::parseArticleIcon(badItem);
		check(bad != nullptr, "a malformed ITEM id falls back to the news icon");

		NewsArticle fileName("t", "interfaces/news.png, 0, 0, 16, 16", 0);
		spd::Ref<Image> asset = News::parseArticleIcon(fileName);
		check(asset != nullptr,
		      "the filename format falls back (no asset lookup in the port)");
	}

	// ---------------------------------------------------- 4: ExitButton
	{
		PixelScene::inGameScene = false;
		{
			Game game(sceneFactory, 480, 320);
			game.create();
			game.render();  // create the first scene

			auto btn = spd::makeRef<ProbeExitButton>();
			checkStr(btn->hoverText(), "Back",
			         "the exit hover text is the back binding");

			// A menu scene (inGameScene false, but not TitleScene) must not
			// quit: it switches back to the title.
			btn->onClick();
			check(Game::switchingScene(),
			      "a menu scene requests the title scene");
			check(!game.finished(), "a menu scene does not quit");

			game.render();  // consume the switch (builds TitleScene)
			Game::switchScene(sceneFactory);
			game.render();
			PixelScene::inGameScene = true;
			btn->onClick();
			check(Game::switchingScene(),
			      "an in-game scene requests the title scene");
			check(!game.finished(), "an in-game scene does not quit");

			game.render();
			PixelScene::inGameScene = false;
			game.destroy();
		}
		{
			// With no active scene there is nothing to return to: quit.
			Game game(sceneFactory, 480, 320);
			game.create();
			auto btn = spd::makeRef<ProbeExitButton>();
			btn->onClick();
			check(game.finished(), "no active scene means quit");
			game.destroy();
		}
	}

	// ------------------------------------------------------- 5: WndBag
	{
		Dungeon::hero = nullptr;
		{
			ProbeBag bag(nullptr, nullptr);
			checkEq(bag.tabCount(), 0,
			        "no hero means no bag tabs");
			check(bag.width() > 0 && bag.height() > 0,
			      "the empty bag window still has a size");
			bag.hide();
			check(WndBag::INSTANCE == nullptr,
			      "hiding the bag clears INSTANCE");
		}
		{
			Dungeon::hero = spd::makeRef<Hero>();
			{
				Dungeon::hero->belongings.backpack.items.add(
				    spd::makeRef<VelvetPouch>());

				ProbeBag bag(&Dungeon::hero->belongings.backpack, nullptr);
				check(bag.tabCount() >= 2,
				      "the backpack and the pouch become bag tabs");
				check(bag.selectedTab() != nullptr,
				      "the bag matching the open container is selected");
				bag.hide();
			}
			Dungeon::hero = nullptr;
		}
	}

	// ------------------------------------------------------ 6: WndHero
	{
		auto wnd = spd::makeRef<ProbeHero>();
		checkEq(wnd->width(), 120, "the hero window is WIDTH wide");
		checkEq(wnd->height(), 120, "the hero window is HEIGHT tall");
		checkEq(wnd->tabCount(), 3, "the hero window has three icon tabs");
		wnd->hide();
	}

	// -------------------------------------------------- 7: WndSettings
	{
		auto wnd = spd::makeRef<ProbeSettings>();
		checkEq(wnd->width(), 223,
		        "the settings window uses the landscape width");
		checkEq(wnd->tabCount(), 6,
		        "display/ui/input/data/audio/languages tabs");
		check(wnd->height() > 0, "the settings window has a height");
		// No hide(): WndSettings::hide() resets the scene on purpose.
	}

	// ----------------------------------------------- 8: WndBlacksmith
	{
		auto smith = spd::makeRef<Blacksmith>();
		auto hero = spd::makeRef<Hero>();

		auto wnd = spd::makeRef<WndBlacksmith>(*smith, *hero);
		checkEq(wnd->width(), WndBlacksmith::WIDTH_L,
		        "the blacksmith window uses the landscape width");
		check(wnd->height() > 0, "the blacksmith window has a height");

		auto reforge = spd::makeRef<WndBlacksmith::WndReforge>(*smith, *wnd);
		checkEq(reforge->width(), 120, "WndReforge is WIDTH wide");
		check(reforge->height() > 0, "WndReforge has a height");
		reforge->hide();
		wnd->hide();
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d/%d checks failed\n", g_failures, g_checks);
		return 1;
	}
	std::printf("%d checks passed\n", g_checks);
	return 0;
}
