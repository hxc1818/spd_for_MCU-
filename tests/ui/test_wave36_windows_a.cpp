// Tests for the wave-36A windows A ports.
//
// WHAT THIS PINS
//  1. IconTitle: the label sits right of the minimum 16 px icon column, the
//     component is at least 16 px tall, and reqWidth() is icon + label + GAP.
//  2. WndInfoItem: only one instance exists at a time, hide() detaches and
//     clears it, and the info block sits 2 px under the title bar.
//  3. WndUseItem: the title reserves 16 px for the journal button, and
//     layoutButtons() packs rows, grows the shortest button(s) and reports the
//     final cursor.
//  4. WndChallenges: a mask maps to the checkbox states and back, and closing
//     an editable window writes the mask through SPDSettings.
//  5. WndGame: 20 px buttons stacked with a 2 px gap.
//  6. WndDailies: the UTC yyyy-MM-dd date helper.
//  7. WndAndroidLocalBackupRestore: the folder URI trimming.
//  8. WndTradeItem / WndEnergizeItem build on WndInfoItem and report their
//     selling state.
//  9. WndInfoCell::cellName delegates to Level::tileName for plain tiles.

#include <cstdio>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/SewerLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CheckBox.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndAndroidLocalBackupRestore.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndChallenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndDailies.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndEnergizeItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndError.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndGame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoCell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTradeItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUseItem.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Challenges;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDSettings;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::items::Item;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::SewerLevel;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::CheckBox;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::RedButton;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::RenderedTextBlock;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::IconTitle;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndAndroidLocalBackupRestore;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndChallenges;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndDailies;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndEnergizeItem;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndError;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndGame;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndInfoCell;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndInfoItem;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndTradeItem;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndUseItem;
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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-3f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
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

	check(g_scene != nullptr, "scene created on the first frame");

	// ------------------------------------------------------ 1: IconTitle
	{
		auto title = spd::makeRef<IconTitle>();
		auto icon = spd::makeRef<Image>();
		title->icon(icon);
		title->label("Hello");
		title->setRect(0.0f, 0.0f, 100.0f, 0.0f);

		// x = 0 + max(0, 8 - 0) = 8 (a zero-width image centres on 8).
		checkNear(title->imIcon->x, 8.0f, "icon centred in the 16px column");
		check(title->height() >= 16.0f, "the title is at least 16px tall");

		// Java's icon() removes imIcon and re-adds it, so the child order
		// after the constructor is [tfLabel, health, imIcon].
		auto* label = static_cast<RenderedTextBlock*>(title->get(0).get());
		check(label != nullptr, "the label is the first child");
		if (label != nullptr) {
			checkStr(label->text(), "Hello", "the label keeps its text");
			checkNear(title->reqWidth(),
			          label->width() + 2.0f,
			          "reqWidth is icon + label + GAP");
		}
	}

	// --------------------------------------------------- 2: WndInfoItem
	spd::Ref<Item> item = spd::makeRef<Item>();
	{
		auto wnd1 = spd::makeRef<WndInfoItem>(item);
		g_scene->add(wnd1);

		checkEq(wnd1->width(), 120, "WndInfoItem is WIDTH_MIN wide");
		auto* title = static_cast<IconTitle*>(wnd1->get(3).get());
		auto* info = static_cast<RenderedTextBlock*>(wnd1->get(4).get());
		check(title != nullptr, "the title bar is the first content child");
		check(info != nullptr, "the info block follows the title bar");
		if (title != nullptr && info != nullptr) {
			checkNear(info->top(), title->bottom() + 2.0f,
			          "info starts 2px under the title bar");
			checkEq(wnd1->height(),
			        static_cast<int>(info->bottom() + 2.0f),
			        "height is info bottom + 2");
		}

		auto wnd2 = spd::makeRef<WndInfoItem>(item);
		check(!wnd1->exists, "a new WndInfoItem hides the previous one");
		wnd2->hide();
		check(!wnd2->exists, "hide() clears exists");
	}

	// ---------------------------------------------- 3: WndUseItem layout
	{
		auto useItem = spd::makeRef<WndUseItem>(nullptr, item);
		checkEq(useItem->width(), 120, "WndUseItem keeps the base width");

		auto* title = static_cast<IconTitle*>(useItem->get(3).get());
		check(title != nullptr, "WndUseItem has a title bar");
		if (title != nullptr) {
			checkNear(title->width(), 104.0f,
			          "the title reserves 16px for the journal button");
		}

		// Two 50px buttons in a 120px row: the 19px left over is split
		// evenly (9.5px each), then the row advances by 17.
		auto b1 = RedButton::create("A");
		auto b2 = RedButton::create("B");
		b1->setRect(0.0f, 0.0f, 50.0f, 16.0f);
		b2->setRect(0.0f, 0.0f, 50.0f, 16.0f);
		std::vector<spd::Ref<RedButton>> row{b1, b2};
		const float y = WndUseItem::layoutButtons(row, 120.0f, 10.0f);
		check(row.empty(), "layoutButtons consumes every button");
		checkNear(y, 26.0f, "the row cursor advances by BUTTON_HEIGHT+1");
		checkNear(b1->width(), 59.5f, "the shortest buttons share the slack");
		checkNear(b2->width(), 59.5f, "both equal buttons grow the same");
		checkNear(b1->left(), 0.0f, "the first button is at x=0");
		checkNear(b2->left(), 60.5f, "the second button follows the first");

		// Three 40px buttons: two share the first row, the third gets a
		// row of its own and grows to the full 120.
		auto c1 = RedButton::create("C");
		auto c2 = RedButton::create("D");
		auto c3 = RedButton::create("E");
		c1->setRect(0.0f, 0.0f, 40.0f, 16.0f);
		c2->setRect(0.0f, 0.0f, 40.0f, 16.0f);
		c3->setRect(0.0f, 0.0f, 40.0f, 16.0f);
		std::vector<spd::Ref<RedButton>> three{c1, c2, c3};
		WndUseItem::layoutButtons(three, 120.0f, 0.0f);
		checkNear(c3->width(), 120.0f, "a single button fills the row");
	}

	// -------------------------------------------------- 4: WndChallenges
	{
		const int mask = Challenges::NO_FOOD | Challenges::DARKNESS;
		auto wnd = spd::makeRef<WndChallenges>(mask, false);

		checkEq(static_cast<int>(wnd->boxes.size()),
		        static_cast<int>(Challenges::NAME_IDS.size()),
		        "one checkbox per challenge");
		// Boxes follow Challenges.NAME_IDS / MASKS order (Java's UI order,
		// not ascending bit order).
		int noFood = -1, darkness = -1;
		for (int i = 0; i < static_cast<int>(Challenges::NAME_IDS.size());
		     ++i) {
			const std::string name = Challenges::NAME_IDS[i];
			if (name == "no_food") noFood = i;
			if (name == "darkness") darkness = i;
		}
		check(noFood >= 0 && darkness >= 0, "the challenge ids are known");
		if (noFood >= 0 && darkness >= 0) {
			check(wnd->boxes[noFood]->checked(), "NO_FOOD checks its box");
			check(wnd->boxes[darkness]->checked(),
			      "DARKNESS checks its box");
		}
		check(!wnd->boxes[0]->checked(),
		      "an unset challenge stays unchecked");
		checkEq(wnd->selectedChallenges(), mask,
		        "the checked boxes spell the mask back");
		checkEq(wnd->width(), 120, "WndChallenges is WIDTH wide");
		checkNear(wnd->boxes[0]->top(), 16.0f, "the first box starts at TTL_HEIGHT");
		checkNear(wnd->boxes[1]->top(), 33.0f, "boxes stack by BTN_HEIGHT + GAP");
		checkEq(wnd->height(), 168,
		        "height is the last box bottom (16 + 9*16 + 8)");

		// Editable: closing writes the mask.
		SPDSettings::challenges(0);
		auto editable = spd::makeRef<WndChallenges>(0, true);
		editable->boxes[noFood]->checked(true);
		editable->boxes[darkness]->checked(true);
		editable->onBackPressed();
		checkEq(SPDSettings::challenges(),
		        Challenges::NO_FOOD | Challenges::DARKNESS,
		        "onBackPressed writes the mask when editable");

		// Not editable: closing writes nothing.
		SPDSettings::challenges(0);
		wnd->onBackPressed();
		checkEq(SPDSettings::challenges(), 0,
		        "onBackPressed writes nothing when not editable");
	}

	// --------------------------------------------------------- 5: WndGame
	{
		auto wnd = spd::makeRef<WndGame>();
		checkEq(wnd->width(), 120, "WndGame is 120 wide");
		// settings + start + rankings + menu (no challenges, no hero).
		checkEq(wnd->height(), 4 * 20 + 3 * 2,
		        "four 20px buttons with three 2px gaps");

		auto* settings = static_cast<RedButton*>(wnd->get(3).get());
		auto* start = static_cast<RedButton*>(wnd->get(4).get());
		auto* rankings = static_cast<RedButton*>(wnd->get(5).get());
		auto* menu = static_cast<RedButton*>(wnd->get(6).get());
		check(settings != nullptr && start != nullptr &&
		          rankings != nullptr && menu != nullptr,
		      "every menu button is a window child");
		if (settings != nullptr && start != nullptr &&
		    rankings != nullptr && menu != nullptr) {
			checkNear(settings->top(), 0.0f, "the first button is at y=0");
			checkNear(start->top(), 22.0f, "the second starts after GAP");
			checkNear(rankings->top(), 44.0f, "the third stacks");
			checkNear(menu->top(), 66.0f, "the fourth stacks");
		}
	}

	// ------------------------------------------------------ 6: WndDailies
	checkStr(WndDailies::formatUtcDate(0), "1970-01-01",
	         "the epoch formats as 1970-01-01 in UTC");
	checkStr(WndDailies::formatUtcDate(1700000000000LL), "2023-11-14",
	         "a known timestamp formats in UTC");

	// ------------------------------------ 7: WndAndroidLocalBackupRestore
	checkStr(WndAndroidLocalBackupRestore::normalizeFolderName(
	             "content://com.android.externalstorage.documents/tree/"
	             "primary%3AShattered%20Backups"),
	         "Shattered Backups", "the folder URI is trimmed and unescaped");
	checkStr(WndAndroidLocalBackupRestore::normalizeFolderName("abc"), "c",
	         "without %3A Java's indexOf(-1)+3 keeps the substring(2) quirk");

	// ------------------------------ 8: WndTradeItem / WndEnergizeItem
	{
		auto trade = spd::makeRef<WndTradeItem>(item, nullptr);
		check(trade->isSelling(), "the item constructor is the selling mode");
		checkEq(trade->width(), 120, "WndTradeItem keeps the base width");
		auto* sellBtn = static_cast<RedButton*>(trade->get(5).get());
		auto* tradeInfo = static_cast<RenderedTextBlock*>(trade->get(4).get());
		check(sellBtn != nullptr, "the sell button follows title and info");
		if (sellBtn != nullptr && tradeInfo != nullptr) {
			// Java starts at `height`, which is already info.bottom()+2,
			// and then adds GAP before placing the button.
			checkNear(sellBtn->top(), tradeInfo->bottom() + 4.0f,
			          "the sell button sits GAP under the window height");
		}

		// WndInfoItem::INSTANCE hides the previous window when a new one is
		// built; hiding a selling WndTradeItem calls the unported
		// Shopkeeper.sell(), so release it first.
		trade = nullptr;
		auto energize = spd::makeRef<WndEnergizeItem>(item, nullptr);
		checkEq(energize->width(), 120, "WndEnergizeItem keeps the base width");
		auto* energizeBtn = static_cast<RedButton*>(energize->get(5).get());
		check(energizeBtn != nullptr, "the energize button is added");
	}

	// ---------------------------------------------------- 9: WndInfoCell
	{
		auto level = spd::makeRef<SewerLevel>();
		level->setSize(5, 5);
		Dungeon::level = level;

		level->map[0] = Terrain::EMPTY;
		level->map[1] = Terrain::WALL;

		checkStr(WndInfoCell::cellName(0),
		         level->tileName(Terrain::EMPTY).str(),
		         "cellName reads the tile at the cell");
		checkStr(WndInfoCell::cellName(1),
		         level->tileName(Terrain::WALL).str(),
		         "cellName follows map[cell]");

		Dungeon::level = nullptr;
	}

	// A WndError is a WndTitledMessage with the WARNING icon.
	{
		auto error = spd::makeRef<WndError>("boom");
		checkEq(error->width(), 120, "WndError keeps WIDTH_MIN");
		auto* body = static_cast<spd::game::com::watabou::noosa::BitmapText*>(
		    error->get(4).get());
		check(body != nullptr, "WndError has a message block");
		if (body != nullptr) {
			checkStr(body->text(), "boom", "WndError keeps the message");
		}
	}

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave36_windows_a: all %d checks passed\n", g_checks);
	return 0;
}
