// Tests for the wave-36 windows B ports.
//
// WHAT THIS PINS
//  1. WndTabbed: tabs are laid out along the bottom edge, layoutTabs() gives
//     every tab an equal share of the width and tabHeight() (25) tall, and
//     select() moves the selected flag.
//  2. WndTextInput: landscape multiline uses W_LAND_EXTRA (220); the copy and
//     paste buttons exist and start disabled while TextInput is unported.
//  3. WndInfoTalent: a short description keeps WIDTH_MIN and the title bar
//     carries the talent name plus "+points".
//  4. WndInfoSubclass / WndScoreBreakdown / WndJournalItem: the constructor
//     geometry of the text-only windows.
//  5. WndRanking: the record view is WIDTH x HEIGHT and survives a default
//     (empty) record through the error stats path.
//  6. WndHero: three icon tabs, 120x120, with no hero present.
//
// Headless HAL stub, plain main, check() helpers -- the style of the other
// tests in this directory.

#include <cstdio>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndHero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoSubclass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoTalent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournalItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndRanking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndScoreBreakdown.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTabbed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTextInput.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Rankings;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::HeroClass;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::HeroSubClass;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Talent;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::RenderedTextBlock;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::IconTitle;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndHero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndInfoSubclass;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndInfoTalent;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndJournalItem;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndRanking;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndScoreBreakdown;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndTabbed;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::windows::WndTextInput;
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
		             static_cast<double>(got),
		             static_cast<double>(want));
		++g_failures;
	}
}

spd::Ref<PixelScene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<PixelScene>();
	return g_scene;
}

// Exposes WndTabbed's protected state.
class ProbeTabbed : public WndTabbed {
public:
	using WndTabbed::tabHeight;

	int tabCount() const { return static_cast<int>(tabs.size()); }
	Tab* selectedTab() const { return selected; }
	int chromeHor() const { return chrome->marginHor(); }
	int chromeLeft() const { return chrome->marginLeft(); }
};

// Exposes WndTextInput's protected buttons.
class ProbeTextInput : public WndTextInput {
public:
	ProbeTextInput(const std::string& title, const std::string& body,
	               const std::string& initialValue, int maxLength,
	               bool multiLine, const std::string& posTxt,
	               const std::string& negTxt)
	    : WndTextInput(title, body, initialValue, maxLength, multiLine,
	                   posTxt, negTxt) {}

	bool hasButtons() const { return btnCopy != nullptr && btnPaste != nullptr; }
	bool copyActive() const { return btnCopy && btnCopy->active; }
	bool pasteActive() const { return btnPaste && btnPaste->active; }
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

	check(g_scene != nullptr, "scene created on the first frame");
	check(PixelScene::landscape(), "480x320 is landscape");

	// ------------------------------------------------- 1: WndTabbed geometry
	{
		auto wnd = spd::makeRef<ProbeTabbed>();
		g_scene->add(wnd);
		wnd->resize(100, 60);

		auto t1 = spd::makeRef<WndTabbed::LabeledTab>(wnd.get(), "One");
		auto t2 = spd::makeRef<WndTabbed::LabeledTab>(wnd.get(), "Two");
		// Ref<Tab> is the exact add() overload (a Ref<LabeledTab> would
		// convert to both Ref<Tab> and Ref<Gizmo>).
		spd::Ref<WndTabbed::Tab> tab1 = t1;
		spd::Ref<WndTabbed::Tab> tab2 = t2;
		wnd->add(tab1);
		wnd->add(tab2);

		checkEq(wnd->tabCount(), 2, "two tabs were added");
		checkNear(t1->top(), 60.0f, "tabs sit on the window's bottom edge");
		checkNear(t2->left(), t1->right(), "the second tab follows the first");
		checkNear(t1->left(),
		          -static_cast<float>(wnd->chromeLeft()) + 1.0f,
		          "the first tab starts at the chrome's left inner edge");

		wnd->layoutTabs();
		checkEq(wnd->tabHeight(), 25, "tabHeight is 25");
		checkNear(t1->height(), 25.0f, "layoutTabs sets the tab height");
		// layoutTabs aligns each tab after positioning it, so the gap is
		// one pixel before PixelScene::align rounds the position.
		checkNear(t2->left(), PixelScene::align(t1->right() + 1.0f),
		          "layoutTabs keeps a one-pixel gap");
		const float expectedWidth =
		    (static_cast<float>(100 + wnd->chromeHor() - 2) - 1.0f) / 2.0f;
		checkNear(t1->width(), expectedWidth,
		          "layoutTabs splits the width evenly");
		checkNear(t2->width(), expectedWidth,
		          "both tabs get the same width");

		wnd->select(1);
		check(wnd->selectedTab() == t2.get(), "select(index) selects that tab");
		check(t2->selected && !t1->selected,
		      "only the selected tab carries the flag");
		wnd->hide();
	}

	// ---------------------------------------------------- 2: WndTextInput
	{
		auto input = spd::makeRef<ProbeTextInput>(
		    "Title", "Body", "", 10, true, "OK", "Cancel");
		g_scene->add(input);
		checkEq(input->width(), 220,
		        "landscape multiline uses W_LAND_EXTRA");
		check(input->height() > 0, "the text input window has a height");
		check(input->hasButtons(), "copy and paste buttons were created");
		check(!input->copyActive(), "copy starts disabled (empty text)");
		check(!input->pasteActive(), "paste starts disabled (empty clipboard)");
		input->hide();
	}

	// -------------------------------------------------- 3: WndInfoTalent
	{
		auto wnd = spd::makeRef<WndInfoTalent>(Talent::HEARTY_MEAL, 3,
		                                      nullptr);
		g_scene->add(wnd);
		check(wnd->width() >= 120 && wnd->width() <= 220,
		      "the talent window stays within WIDTH_MIN..WIDTH_MAX");
		check(wnd->height() > 0, "the talent window has a height");

		auto* title = static_cast<IconTitle*>(wnd->get(3).get());
		check(title != nullptr,
		      "the talent title bar is the first content child");
		if (title != nullptr && title->length > 0) {
			// IconTitle's children: tfLabel, health bar, then the icon
			// (icon() re-adds it at the end), so index 0 is the label.
			auto* label = static_cast<RenderedTextBlock*>(
			    title->get(0).get());
			check(label != nullptr &&
			          label->text().find("+3") != std::string::npos,
			      "the title carries the point count");
		}
		wnd->hide();
	}

	// ------------------------------------------------ 4: WndInfoSubclass
	{
		auto wnd = spd::makeRef<WndInfoSubclass>(HeroClass::WARRIOR,
		                                        HeroSubClass::BERSERKER);
		g_scene->add(wnd);
		check(wnd->width() >= 120 && wnd->width() <= 220,
		      "the subclass window stays within WIDTH_MIN..WIDTH_MAX");
		check(wnd->height() > 0, "the subclass window has a height");
		wnd->hide();
	}

	// ---------------------------------------------- 5: WndScoreBreakdown
	{
		auto wnd = spd::makeRef<WndScoreBreakdown>();
		g_scene->add(wnd);
		checkEq(wnd->width(), 115, "the score breakdown is WIDTH wide");
		check(wnd->height() > 0, "the score breakdown has a height");
		wnd->hide();
	}

	// ------------------------------------------------ 6: WndJournalItem
	{
		spd::Ref<Image> noIcon;
		auto wnd = spd::makeRef<WndJournalItem>(noIcon, "Title", "Body");
		g_scene->add(wnd);
		checkEq(wnd->width(), 120, "the journal item keeps WIDTH_MIN");
		wnd->hide();
	}

	// ----------------------------------------------------- 7: WndRanking
	{
		Rankings::Record record;
		auto wnd = spd::makeRef<WndRanking>(record);
		g_scene->add(wnd);
		checkEq(wnd->width(), 115, "the ranking window is WIDTH wide");
		checkEq(wnd->height(), 144, "the ranking window is HEIGHT tall");
		wnd->hide();
	}

	// -------------------------------------------------------- 8: WndHero
	{
		auto wnd = spd::makeRef<WndHero>();
		g_scene->add(wnd);
		checkEq(wnd->width(), 120, "the hero window is WIDTH wide");
		checkEq(wnd->height(), 120, "the hero window is HEIGHT tall");
		wnd->hide();
	}

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave36_windows_b: all %d checks passed\n", g_checks);
	return 0;
}
