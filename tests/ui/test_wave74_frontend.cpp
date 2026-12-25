// Tests for the wave 74 frontend closures.
//
// WHAT THIS PINS
//  1. Visual::isBitmapText is the no-RTTI tag ActionIndicator's baseline fix
//     uses: true for BitmapText (baseLine 6), false for Image, and virtual
//     through a Visual&.
//  2. ScrollPane::scrollY reports the content camera's offset after scrollTo
//     (including the clamped value).
//  3. PixelScene::landscape honours SPDSettings.interfaceSize() > 0 exactly
//     like Java, not just the window aspect.
//  4. ComboMove's message chain (Combo$ComboMove -> Enum -> Object) resolves
//     the title/desc keys WndCombo now renders, with Java formatting.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdio>

#include "compat/java_string.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollPane.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/noosa/ui/Component.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDSettings;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::messages::MessageClass;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::messages::Messages;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::ScrollPane;
using spd::game::com::watabou::noosa::BitmapText;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Visual;
using spd::game::com::watabou::noosa::ui::Component;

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

void checkStr(const spd::String& got, const char* want, const char* what) {
	++g_checks;
	if (!got.equals(want)) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

}  // namespace

int main() {
	Game::width = 480;
	Game::height = 320;

	// ------------------------------- 1: the BitmapText no-RTTI tag
	{
		auto text = spd::makeRef<BitmapText>("12");
		check(text->isBitmapText(), "BitmapText is tagged");
		checkNear(text->baseLine(), 6.0f, "the pixel font baseline is 6");
		Visual& asVisual = *text;
		check(asVisual.isBitmapText(),
		      "the tag dispatches through a Visual reference");

		auto image = spd::makeRef<Image>();
		check(!image->isBitmapText(), "a plain Image is not tagged");
		Visual& imageVisual = *image;
		check(!imageVisual.isBitmapText(), "the generic Visual stays untagged");
	}

	// ------------------------------------- 2: ScrollPane::scrollY
	{
		auto content = spd::makeRef<Component>();
		auto pane = spd::makeRef<ScrollPane>(content);
		pane->init();
		content->setSize(250, 300);

		checkNear(pane->scrollY(), 0, "a fresh pane starts at 0");
		pane->scrollTo(0, 40);
		checkNear(pane->scrollY(), 40, "scrollTo moves the content camera");
		pane->scrollTo(0, 999);
		checkNear(pane->scrollY(), 300, "scrollY reports the clamped offset");
	}

	// ---------------------------- 3: landscape honours interfaceSize
	{
		const int oldInterface = SPDSettings::interfaceSize();
		const int oldW = Game::width;
		const int oldH = Game::height;

		Game::width = 100;
		Game::height = 200;  // portrait window
		SPDSettings::interfaceSize(0);
		check(!PixelScene::landscape(), "portrait window, auto interface");
		// A small window cannot take the full UI even when forced
		// (Java's interfaceSize space clamp).
		SPDSettings::interfaceSize(2);
		check(!PixelScene::landscape(),
		      "a forced large interface is clamped on a small window");

		// Big enough for the full UI: the forced size wins over the aspect.
		Game::width = 900;
		Game::height = 1000;
		check(PixelScene::landscape(),
		      "a forced large interface wins on a large portrait window");

		Game::width = 480;
		Game::height = 320;
		SPDSettings::interfaceSize(0);
		check(PixelScene::landscape(), "landscape window, auto interface");

		SPDSettings::interfaceSize(oldInterface);
		Game::width = oldW;
		Game::height = oldH;
	}

	// --------------------------- 4: ComboMove's message chain
	{
		const MessageClass object{"java.lang.Object", nullptr};
		const MessageClass enumClass{"java.lang.Enum", &object};
		const MessageClass comboMove{
		    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
		    "Combo$ComboMove",
		    &enumClass};

		checkStr(Messages::get(&comboMove, "CLOBBER.name"), "clobber",
		         "CLOBBER.name resolves through the enum chain");
		checkStr(
		    Messages::get(&comboMove, "SLAM.desc", 40),
		    "Deals 40% (combo*20%) of your damage blocking power as bonus "
		    "damage. Resets combo when used.",
		    "SLAM.desc formats count*20 like Java");
		checkStr(
		    Messages::get(&comboMove, "PARRY.desc"),
		    "Blocks the next attack within 1 turn when activated, and "
		    "instantly retaliates to it. Resets combo if nothing is parried.",
		    "PARRY.desc resolves");

		// The base Record key has no text: the chain must report the miss
		// marker, not crash on the way to Object.
		checkStr(Messages::get(&comboMove, "no_such_key"),
		         Messages::NO_TEXT_FOUND, "a miss walks to Object and reports");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave74_frontend: all %d checks passed\n", g_checks);
	return 0;
}
