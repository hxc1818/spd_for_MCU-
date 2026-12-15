// Tests for the SPD ui Tag port.
//
// WHAT THIS PINS
//  1. Construction hard-lights the TAG Chrome patch with the tag colour and
//     layout() stretches it over the tag rectangle.
//  2. setColor() updates both the stored channels and the patch tint.
//  3. flash() + update() lighten the patch for one frame (white at full
//     lightness) and drop back to the tag colour when lightness crosses 0.5.
//  4. flip() mirrors the patch and re-layouts it.
//  5. brightnessWithColor() cancels a flash and tints by brightness.
//  6. A click clears GameScene::tagDisappeared (the Java onClick).
//  7. SIZE is 24.

#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Tag.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/Scene.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Tag;
using spd::game::com::watabou::input::PointerEvent;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::NinePatch;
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

// Exposes the protected Java fields the assertions need.
class ProbeTag : public Tag {
public:
	explicit ProbeTag(int color) : Tag(color) {}

	NinePatch* patch() const { return bg.get(); }
	float lightness() const { return lightness_; }
	bool isFlipped() const { return flipped; }
};

spd::Ref<Scene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<Scene>();
	return g_scene;
}

void clickPointer(int x, int y, int button) {
	PointerEvent::addPointerEvent(spd::makeRef<PointerEvent>(
	    x, y, 0, PointerEvent::Type::DOWN, button));
	PointerEvent::addPointerEvent(spd::makeRef<PointerEvent>(
	    x, y, 0, PointerEvent::Type::UP, button));
	PointerEvent::processPointerEvents();
}

}  // namespace

int main() {
	Game game(sceneFactory, 480, 320);
	game.create();
	game.render();

	check(g_scene != nullptr, "scene factory ran");

	auto tag = spd::makeRef<ProbeTag>(0xFF0000);
	g_scene->add(tag);
	tag->init();
	tag->setRect(10.0f, 10.0f, 60.0f, 24.0f);

	NinePatch* patch = tag->patch();
	check(patch != nullptr, "the tag owns its NinePatch");
	if (patch == nullptr) {
		game.destroy();
		return 1;
	}

	// ---------------------------------------------- 1: construction/layout
	check(Tag::SIZE == 24, "SIZE is 24");
	checkNear(patch->rm, 1.0f, "red tag: red multiplier");
	checkNear(patch->gm, 0.0f, "red tag: green multiplier");
	checkNear(patch->bm, 0.0f, "red tag: blue multiplier");
	checkNear(patch->ra, 0.0f, "hardlight leaves the additive tint at 0");

	checkNear(patch->x, 10.0f, "layout() places the patch at x");
	checkNear(patch->y, 10.0f, "layout() places the patch at y");
	checkNear(patch->width, 60.0f, "layout() stretches the patch to width");
	checkNear(patch->height, 24.0f, "layout() stretches the patch to height");

	// ------------------------------------------------------ 2: setColor
	tag->setColor(0x00FF00);
	checkNear(patch->rm, 0.0f, "setColor updates red");
	checkNear(patch->gm, 1.0f, "setColor updates green");
	checkNear(patch->bm, 0.0f, "setColor updates blue");

	// -------------------------------------------------- 3: flash/update
	tag->flash();
	checkNear(tag->lightness(), 1.0f, "flash() starts at full lightness");

	Game::elapsed = 0.25f;
	tag->update();
	checkNear(tag->lightness(), 0.75f, "update() consumes elapsed time");
	checkNear(patch->ra, 0.5f, "flash adds alpha at lightness 0.75");
	checkNear(patch->ga, 0.5f, "flash adds green alpha at lightness 0.75");
	checkNear(patch->gm, 0.5f, "flash lerps the green multiplier");

	Game::elapsed = 0.5f;
	tag->update();
	checkNear(tag->lightness(), 0.25f, "lightness keeps falling");
	checkNear(patch->gm, 1.0f, "crossing 0.5 restores the tag colour");
	checkNear(patch->ga, 0.0f, "crossing 0.5 clears the additive tint");

	// A frame with lightness below 0.5 is a no-op.
	Game::elapsed = 0.5f;
	tag->update();
	checkNear(tag->lightness(), 0.25f, "no flash decay below 0.5");

	// ---------------------------------------------------------- 4: flip
	tag->flip(true);
	check(tag->isFlipped(), "flip(true) records the state");
	check(patch->flipHorizontal(), "flip(true) mirrors the patch");
	checkNear(patch->width, 60.0f, "flip re-layouts the patch width");
	tag->flip(false);
	check(!tag->isFlipped(), "flip(false) records the state");
	check(!patch->flipHorizontal(), "flip(false) unmirrors the patch");

	// ------------------------------------------- 5: brightnessWithColor
	tag->flash();
	tag->brightnessWithColor(0.5f);
	checkNear(tag->lightness(), 0.0f, "brightnessWithColor cancels a flash");
	checkNear(patch->gm, 0.5f, "brightnessWithColor scales the colour");

	// -------------------------------------------------------- 6: onClick
	GameScene::tagDisappeared = true;
	clickPointer(20, 20, PointerEvent::LEFT);
	check(!GameScene::tagDisappeared,
	      "clicking a tag clears GameScene::tagDisappeared");

	GameScene::tagDisappeared = true;
	clickPointer(200, 200, PointerEvent::LEFT);
	check(GameScene::tagDisappeared,
	      "clicking outside the tag leaves the flag alone");

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("tag: all %d checks passed\n", g_checks);
	return 0;
}
