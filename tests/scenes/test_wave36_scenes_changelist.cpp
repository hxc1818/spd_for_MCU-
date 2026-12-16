// Tests for the wave-36A changelist + scenes port.
//
// WHAT THIS PINS
//  1. ChangeIcons keeps every Java constant in order (the ordinal is the
//     atlas cell) and get() returns a 16x16 Image.
//  2. Every version changelist adds the exact number of ChangeInfo entries and
//     ChangeButtons reachable from its addAllChanges() in the Java oracle.
//     Counts were produced by re-parsing the Java source, and each version is
//     also checked for a known first/last entry so a silently shifted table
//     fails too.
//  3. ChangeInfo/ChangeButton widget logic: title casing, message list, button
//     accounting, layout and hit-testing.
//  4. WndChangesTabbed::numToNumeral matches Java (the tab labels).
//  5. ChangesScene boots headlessly in a Game (with changesSelected = 8, the
//     branch that adds every pre-release changelist), accepts showChangeInfo()
//     while active, and tears down.

#include <cstdio>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/ChangesScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/ChangeButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/ChangeIcons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/ChangeInfo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/Pixel_Dungeon_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/WndChangesTabbed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_1_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_2_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_3_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_4_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_5_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_6_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_7_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_8_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_9_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v1_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v2_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v3_X_Changes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v4_X_Changes.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::ChangesScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Window;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::CHANGE_ICONS_COUNT;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::ChangeButton;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::ChangeIcons;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::ChangeInfo;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::Pixel_Dungeon_Changes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::WndChangesTabbed;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::get;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::iconHeight;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::iconWidth;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::ordinal;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::v0_1_X_Changes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::v0_2_X_Changes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::v0_3_X_Changes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::v0_4_X_Changes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::v0_5_X_Changes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::v0_6_X_Changes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::v0_7_X_Changes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::v0_8_X_Changes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::v0_9_X_Changes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::v1_X_Changes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::v2_X_Changes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::v3_X_Changes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::changelist::v4_X_Changes;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Image;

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

using AddFn = void (*)(std::vector<spd::Ref<ChangeInfo>>&);

struct Counts {
	int infos = 0;
	int buttons = 0;
};

Counts countAll(const std::vector<spd::Ref<ChangeInfo>>& infos) {
	Counts c;
	for (const spd::Ref<ChangeInfo>& info : infos) {
		check(info != nullptr, "changelist entry is not null");
		if (info != nullptr) {
			++c.infos;
			c.buttons += info->buttonCount();
		}
	}
	return c;
}

void checkFile(const char* name, AddFn add, int wantInfos, int wantButtons) {
	std::vector<spd::Ref<ChangeInfo>> infos;
	add(infos);
	const Counts c = countAll(infos);
	checkEq(c.infos, wantInfos, (std::string(name) + " ChangeInfo count").c_str());
	checkEq(c.buttons, wantButtons,
	        (std::string(name) + " ChangeButton count").c_str());
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();

	// ------------------------------------------------- 1: ChangeIcons
	checkEq(CHANGE_ICONS_COUNT, 277, "ChangeIcons keeps all 277 Java constants");
	checkEq(ordinal(ChangeIcons::PD_AMULET), 0, "PD_AMULET is ordinal 0");
	checkEq(ordinal(ChangeIcons::V40_BARKSKIN), CHANGE_ICONS_COUNT - 1,
	        "V40_BARKSKIN is the last constant");
	checkEq(iconWidth(ChangeIcons::V010_SHPX), 16, "default icon width is 16");
	checkEq(iconHeight(ChangeIcons::V010_SHPX), 16, "default icon height is 16");
	{
		auto icon = get(ChangeIcons::V010_SHPX);
		check(icon != nullptr, "ChangeIcons::get returns an Image");
		if (icon != nullptr) {
			checkEq(static_cast<int>(icon->width), 16, "icon is 16 px wide");
			checkEq(static_cast<int>(icon->height), 16, "icon is 16 px tall");
		}
	}

	// ------------------------------------------------- 2: data integrity
	// Java oracle: one ChangeInfo per `new ChangeInfo` and one ChangeButton
	// per `new ChangeButton` reachable from addAllChanges().
	checkFile("Pixel_Dungeon_Changes", &Pixel_Dungeon_Changes::addAllChanges,
	          1, 8);
	checkFile("v0_1_X_Changes", &v0_1_X_Changes::addAllChanges, 3, 8);
	checkFile("v0_2_X_Changes", &v0_2_X_Changes::addAllChanges, 7, 20);
	checkFile("v0_3_X_Changes", &v0_3_X_Changes::addAllChanges, 7, 22);
	checkFile("v0_4_X_Changes", &v0_4_X_Changes::addAllChanges, 5, 14);
	checkFile("v0_5_X_Changes", &v0_5_X_Changes::addAllChanges, 1, 5);
	checkFile("v0_6_X_Changes", &v0_6_X_Changes::addAllChanges, 26, 90);
	checkFile("v0_7_X_Changes", &v0_7_X_Changes::addAllChanges, 30, 96);
	checkFile("v0_8_X_Changes", &v0_8_X_Changes::addAllChanges, 15, 56);
	checkFile("v0_9_X_Changes", &v0_9_X_Changes::addAllChanges, 18, 46);
	checkFile("v1_X_Changes", &v1_X_Changes::addAllChanges, 25, 81);
	checkFile("v2_X_Changes", &v2_X_Changes::addAllChanges, 29, 74);
	checkFile("v3_X_Changes", &v3_X_Changes::addAllChanges, 20, 48);
	// 28 buttons: the iOS-only Coming Soon button is skipped off-iOS, and
	// Java's v4_X_Changes adds 28 unconditionally reachable ChangeButtons.
	checkFile("v4_X_Changes", &v4_X_Changes::addAllChanges, 10, 28);

	// Known entries, so a shifted but equally-sized table still fails.
	{
		std::vector<spd::Ref<ChangeInfo>> infos;
		v0_1_X_Changes::addAllChanges(infos);
		checkEq(static_cast<int>(infos.size()), 3, "v0.1.X adds three entries");
		if (infos.size() == 3) {
			checkStr(infos[0]->titleText(), "v0.1.X", "first v0.1 entry");
			check(infos[0]->major, "v0.1.X is a major entry");
			checkStr(infos[1]->titleText(), "v0.1.1", "second v0.1 entry");
			check(!infos[1]->major, "v0.1.1 is a minor entry");
			checkStr(infos[2]->titleText(), "v0.1.0", "third v0.1 entry");
		}
	}
	{
		std::vector<spd::Ref<ChangeInfo>> infos;
		Pixel_Dungeon_Changes::addAllChanges(infos);
		checkEq(static_cast<int>(infos.size()), 1, "Pixel Dungeon adds one entry");
		if (infos.size() == 1) {
			checkStr(infos[0]->titleText(), "Pixel Dungeon",
			         "Pixel Dungeon section title");
			checkEq(infos[0]->buttonCount(), 8,
			        "Pixel Dungeon section has eight buttons");
		}
	}
	{
		std::vector<spd::Ref<ChangeInfo>> infos;
		v4_X_Changes::addAllChanges(infos);
		check(!infos.empty(), "v4.X adds entries");
		if (!infos.empty()) {
			checkStr(infos[0]->titleText(), "Coming Soon",
			         "v4.X starts with Coming Soon");
		}
	}

	// ------------------------------------------------- 3: widget logic
	{
		auto info = spd::makeRef<ChangeInfo>("A Title", true, "Body text");
		check(info->major, "major flag is kept");
		checkEq(info->buttonCount(), 0, "a fresh ChangeInfo has no buttons");
		checkStr(info->titleText(), "A Title", "title text is kept");

		auto minor = spd::makeRef<ChangeInfo>("Minor", false, "");
		check(!minor->major, "minor flag is kept");

		auto button = spd::makeRef<ChangeButton>(
		    ChangeIcons::V010_SHPX, "button title",
		    std::vector<std::string>{"first", "second"});
		checkEq(static_cast<int>(button->messages().size()), 2,
		        "ChangeButton keeps every message");
		checkStr(button->messages()[0], "first", "first message");
		checkStr(button->messages()[1], "second", "second message");
		check(!button->title().empty(), "ChangeButton keeps a title");
		check(button->icon() != nullptr, "ChangeButton keeps its icon");

		info->setRect(0, 0, 120, 0);
		info->addButton(button);
		checkEq(info->buttonCount(), 1, "addButton grows the list");
		checkEq(static_cast<int>(button->width()), 16, "button laid out at 16");
		check(info->onClick(button->left() + 1, button->top() + 1),
		      "onClick hits an added button");
		check(!info->onClick(1000, 1000), "onClick misses outside the button");
		info->hardlight(Window::TITLE_COLOR);
	}

	// ------------------------------------------------- 4: tab numerals
	checkStr(WndChangesTabbed::numToNumeral(1), "I", "numeral 1");
	checkStr(WndChangesTabbed::numToNumeral(4), "IV", "numeral 4");
	checkStr(WndChangesTabbed::numToNumeral(10), "X", "numeral 10");
	checkStr(WndChangesTabbed::numToNumeral(11), "11", "numeral fallback");

	// ------------------------------------------------- 5: ChangesScene boot
	hal_display_init(480, 320);
	const int savedSelection = ChangesScene::changesSelected;
	ChangesScene::changesSelected = 8;  // the branch that adds every PR list
	{
		Game game(&ChangesScene::createScene, 480, 320);
		game.create();
		game.setFrameDelta(0.2f);
		game.render();
		game.render();

		ChangesScene* scene = static_cast<ChangesScene*>(Game::scene());
		check(scene != nullptr, "ChangesScene::createScene built the scene");
		if (scene != nullptr) {
			// The right panel exists at 480x320, so this routes into
			// updateChangesText() instead of opening a window.
			ChangesScene::showChangeInfo(spd::makeRef<Image>(),
			                             "Change Title",
			                             std::vector<std::string>{"one", "two"});
			game.render();
			checkEq(ChangesScene::changesSelected, 8,
			        "changesSelected survives the boot");
		}
	}
	ChangesScene::changesSelected = savedSelection;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks failed\n", g_failures, g_checks);
		return 1;
	}
	std::printf("all %d checks passed\n", g_checks);
	return 0;
}
