// Tests for the SPD ui Tooltip port.
//
// WHAT THIS PINS
//  1. Construction builds the TOAST_TR_HEAVY NinePatch and the text block,
//     sizes the tooltip from text + chrome margins, and starts fully
//     transparent (the static tooltipAlpha starts at -5).
//  2. setPos re-lays the patch and the text out (text inset by the margins).
//  3. The fade: alpha rises by 10 * Game.elapsed per frame, clamps at 1, and
//     restarts when a new tooltip appears >= 0.25 s after the last one.
//  4. A long message wraps at maxWidth (the tooltip never exceeds it).
//  5. Moving, hiding, killing or removing the target kills and erases the
//     tooltip; an untouched target keeps it alive.

#include <cstdio>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Tooltip.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/ui/Component.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Tooltip;
using spd::game::com::watabou::noosa::BitmapText;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::NinePatch;
using spd::game::com::watabou::noosa::Scene;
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
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

spd::Ref<PixelScene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<PixelScene>();
	return g_scene;
}

// Exposes the protected children so the test can observe the layout.
class ProbeTooltip : public Tooltip {
public:
	ProbeTooltip(Component* target, const std::string& msg, int maxWidth)
	    : Tooltip(target, msg, maxWidth) {}

	NinePatch* patch() const { return bg.get(); }
	BitmapText* label() const { return text.get(); }
};

void step(Game& game, float dt) {
	game.setFrameDelta(dt);
	game.render();
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	const int rc = hal_display_init(480, 320);
	check(rc == HAL_OK, "display init");
	if (rc != HAL_OK) return 1;

	Game game(sceneFactory, 480, 320);
	game.create();
	game.render();  // first frame creates the scene
	check(g_scene != nullptr, "scene created on the first frame");
	if (!g_scene) {
		game.destroy();
		return 1;
	}

	// ------------------------------------------- 1: construction / layout
	Tooltip::resetLastUsedTime();

	auto target = spd::makeRef<Component>();
	target->setRect(40.0f, 30.0f, 50.0f, 20.0f);
	g_scene->add(target);

	auto tip = spd::makeRef<ProbeTooltip>(target.get(), "Tooltip text", 100);
	g_scene->add(tip);

	NinePatch* patch = tip->patch();
	BitmapText* label = tip->label();
	check(patch != nullptr, "the NinePatch background exists");
	check(label != nullptr, "the text block exists");
	if (patch == nullptr || label == nullptr) {
		game.destroy();
		return 1;
	}

	checkEq(patch->marginLeft(), 4, "TOAST_TR_HEAVY marginLeft");
	checkEq(patch->marginTop(), 4, "TOAST_TR_HEAVY marginTop");
	checkEq(patch->marginRight(), 4, "TOAST_TR_HEAVY marginRight");
	checkEq(patch->marginBottom(), 4, "TOAST_TR_HEAVY marginBottom");

	checkNear(tip->width(), label->widthScaled() + 8.0f,
	          "width is the text plus the horizontal margins");
	checkNear(tip->height(), label->heightScaled() + 8.0f,
	          "height is the text plus the vertical margins");
	checkNear(patch->x, 0.0f, "the patch starts at x = 0");
	checkNear(patch->y, 0.0f, "the patch starts at y = 0");
	checkNear(label->x, 4.0f, "the text is inset by marginLeft");
	checkNear(label->y, 4.0f, "the text is inset by marginTop");

	checkNear(patch->alpha(), 0.0f, "a fresh tooltip is transparent");
	checkNear(label->alpha(), 0.0f, "the text starts transparent too");

	tip->setPos(20.0f, 25.0f);
	checkNear(patch->x, 20.0f, "setPos moves the patch on x");
	checkNear(patch->y, 25.0f, "setPos moves the patch on y");
	checkNear(label->x, 24.0f, "setPos keeps the left text inset");
	checkNear(label->y, 29.0f, "setPos keeps the top text inset");

	// ------------------------------------------------------------ 2: fade
	step(game, 0.1f);  // tooltipAlpha: -5 -> -4, still gated to 0
	checkNear(patch->alpha(), 0.0f, "one frame is not enough to show");
	for (int i = 0; i < 5; ++i) step(game, 0.1f);
	checkNear(patch->alpha(), 1.0f, "six 0.1s frames fade fully in");
	checkNear(label->alpha(), 1.0f, "the text fades with the patch");

	step(game, 0.1f);
	checkNear(patch->alpha(), 1.0f, "alpha is clamped at one");

	// A tooltip used again within 0.25 s keeps the faded-in alpha.
	auto tip2 = spd::makeRef<ProbeTooltip>(target.get(), "Second", 100);
	checkNear(tip2->patch()->alpha(), 1.0f,
	          "a tooltip within 0.25s keeps the alpha");

	// Drop the live tooltip so it stops refreshing lastUsedTime, then let
	// 0.25 s pass: the next one restarts the fade.
	tip->killAndErase();
	checkNear(patch->alpha(), 1.0f, "killAndErase leaves the visual alpha");
	for (int i = 0; i < 3; ++i) step(game, 0.1f);
	auto tip3 = spd::makeRef<ProbeTooltip>(target.get(), "Third", 100);
	checkNear(tip3->patch()->alpha(), 0.0f,
	          "a tooltip after 0.25s restarts the fade");

	// ------------------------------------------------------- 3: maxWidth
	Tooltip::resetLastUsedTime();
	auto wide = spd::makeRef<ProbeTooltip>(
	    target.get(),
	    "alpha bravo charlie delta echo foxtrot golf hotel india juliet",
	    60);
	check(wide->width() <= 60.0f + 8.0f,
	      "a long message wraps inside maxWidth plus margins");
	check(wide->label()->lineCount() > 1, "the wrapped message is multiline");

	// ------------------------------------------- 4: target lifecycle kills
	auto target2 = spd::makeRef<Component>();
	target2->setRect(10.0f, 10.0f, 40.0f, 10.0f);
	g_scene->add(target2);
	auto tip4 = spd::makeRef<ProbeTooltip>(target2.get(), "Moving", 100);
	g_scene->add(tip4);
	check(tip4->exists, "the tooltip starts alive");
	step(game, 0.1f);
	check(tip4->exists, "an untouched target keeps the tooltip alive");

	target2->setPos(11.0f, 10.0f);
	step(game, 0.1f);
	check(!tip4->exists, "moving the target kills the tooltip");
	checkEq(g_scene->indexOf(tip4.get()), -1, "the dead tooltip is erased");
	check(tip4->parent == nullptr, "the dead tooltip is detached");

	auto target3 = spd::makeRef<Component>();
	target3->setRect(10.0f, 40.0f, 40.0f, 10.0f);
	target3->visible = false;
	g_scene->add(target3);
	auto tip5 = spd::makeRef<ProbeTooltip>(target3.get(), "Hidden", 100);
	g_scene->add(tip5);
	step(game, 0.1f);
	check(!tip5->exists, "hiding the target kills the tooltip");

	auto target4 = spd::makeRef<Component>();
	target4->setRect(10.0f, 70.0f, 40.0f, 10.0f);
	g_scene->add(target4);
	auto tip6 = spd::makeRef<ProbeTooltip>(target4.get(), "Killed", 100);
	g_scene->add(tip6);
	target4->kill();
	step(game, 0.1f);
	check(!tip6->exists, "killing the target kills the tooltip");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("tooltip: all %d checks passed\n", g_checks);
	return 0;
}
