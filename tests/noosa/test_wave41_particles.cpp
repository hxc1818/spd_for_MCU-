// Wave 41 lane C tests: particle blend modes, emitter revive, effect lifetimes.
//
// WHAT THIS PINS
//  1. Renderer blend state: Normal by default, Light/Normal transitions are
//     explicit and sticky (the state is global, like the GL state it stands
//     in for).
//  2. The blend math: Normal is source-over, Light is additive
//     (GL_SRC_ALPHA/GL_ONE). Both fill() and drawTexture() go through it.
//  3. Emitter::draw(): a light-mode factory draws its children while the
//     Renderer is in Light mode and restores Normal afterwards; a non-light
//     emitter leaves whatever mode is current untouched (Java does not reset).
//  4. Emitter::revive() is a REAL override of Gizmo::revive(): calling it
//     through a Gizmo* resets the emitter state (visible/fillTarget/autoKill
//     and the private `started` flag), not just exists/alive.
//  5. An effect's particle count and lifetime: Identification spawns two
//     Specks per dot (20) and every Speck dies after its 2s lifespan, after
//     which the effect kills itself.

#include <cstdio>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Identification.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Renderer.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/Transform2D.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Rect.h"
#include "game/com/watabou/utils/RectF.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::Identification;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Camera;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Gizmo;
using spd::game::com::watabou::noosa::Lighting;
using spd::game::com::watabou::noosa::Renderer;
using spd::game::com::watabou::noosa::Scene;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::Transform2D;
using spd::game::com::watabou::noosa::Visual;
using spd::game::com::watabou::noosa::particles::Emitter;
using spd::game::com::watabou::utils::PointF;
using spd::game::com::watabou::utils::Random;
using spd::game::com::watabou::utils::Rect;
using spd::game::com::watabou::utils::RectF;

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

spd::Ref<Scene> emptyScene() { return nullptr; }

// Exposes Emitter's protected state without changing it.
class ProbeEmitter : public Emitter {
public:
	float timeForTest() const { return time; }
	int countForTest() const { return count; }
	bool lightModeForTest() const { return lightMode; }
};

// A factory that records spawns and optionally reports light mode.
class RecordingFactory : public Emitter::Factory {
public:
	int emitted = 0;
	bool light = false;

	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)emitter;
		(void)index;
		(void)x;
		(void)y;
		emitted++;
	}

	bool lightMode() const override { return light; }
};

// Records the Renderer blend mode at the moment its draw() runs.
class BlendProbe : public Gizmo {
public:
	std::vector<Renderer::BlendMode> seen;

	void draw() override {
		Renderer* renderer = Game::renderer();
		seen.push_back(renderer != nullptr ? renderer->blendMode()
		                                  : Renderer::BlendMode::Normal);
	}
};

}  // namespace

int main() {
	// ---------------------------------------------------------------- 1
	// Blend-mode state transitions.
	{
		Renderer r(4, 4);
		check(r.blendMode() == Renderer::BlendMode::Normal,
		      "Renderer defaults to normal blending");

		r.setLightMode();
		check(r.blendMode() == Renderer::BlendMode::Light,
		      "setLightMode switches to additive");
		r.setNormalMode();
		check(r.blendMode() == Renderer::BlendMode::Normal,
		      "setNormalMode switches back");

		r.setBlendMode(Renderer::BlendMode::Light);
		r.setBlendMode(Renderer::BlendMode::Normal);
		check(r.blendMode() == Renderer::BlendMode::Normal,
		      "setBlendMode round-trips");
	}

	// ---------------------------------------------------------------- 2
	// The blend math: source-over versus additive.
	{
		const Rect all(0, 0, 4, 4);

		Renderer normal(4, 4);
		normal.clear(0);
		normal.fill(all, 0xFFFF0000u);  // opaque red
		checkEq(normal.pixelAt(0, 0), 0xF800, "opaque red fill");
		normal.fill(all, 0x800000FFu);  // 50% blue, source-over
		checkEq(normal.pixelAt(0, 0), 0x7810,
		        "normal mode averages red and blue");

		Renderer light(4, 4);
		light.clear(0);
		light.fill(all, 0xFFFF0000u);
		light.setLightMode();
		light.fill(all, 0x800000FFu);  // 50% blue, additive
		checkEq(light.pixelAt(0, 0), 0xF810,
		        "light mode adds blue to red without darkening red");
		check(light.blendMode() == Renderer::BlendMode::Light,
		      "blend mode is sticky across draws");
	}

	// drawTexture goes through the same blend path.
	{
		auto bmp = spd::makeRef<Bitmap>(1, 1);
		bmp->set(0, 0, 0x800000FFu);
		auto tex = spd::makeRef<Texture>(bmp);
		Camera cam(0, 0, 4, 4, 1);

		Renderer r(4, 4);
		r.clear(0);
		r.fill(Rect(0, 0, 4, 4), 0xFFFF0000u);
		r.setLightMode();
		r.drawTexture(*tex, RectF(0, 0, 1, 1), 1, 1, Transform2D::identity(), cam,
		              false, false, Lighting{});
		checkEq(r.pixelAt(0, 0), 0xF810, "drawTexture honours light mode");
	}

	// ---------------------------------------------------------------- 3
	// Emitter::draw blend transitions (needs a Renderer, i.e. a Game).
	{
		Game game(emptyScene, 64, 64);
		game.create();
		Renderer* renderer = Game::renderer();
		check(renderer != nullptr, "Game creates a Renderer");

		RecordingFactory lightFactory;
		lightFactory.light = true;
		ProbeEmitter lightEmitter;
		auto lightProbe = spd::makeRef<BlendProbe>();
		lightEmitter.add(lightProbe);
		lightEmitter.startDelayed(&lightFactory, 1.0f, 0, 0.0f);
		check(lightEmitter.lightModeForTest(), "light factory captured");

		renderer->setNormalMode();
		lightEmitter.draw();
		check(lightProbe->seen.size() == 1 &&
		          lightProbe->seen[0] == Renderer::BlendMode::Light,
		      "light emitter draws its children in light mode");
		check(renderer->blendMode() == Renderer::BlendMode::Normal,
		      "light emitter restores normal mode after drawing");

		RecordingFactory normalFactory;
		ProbeEmitter normalEmitter;
		auto normalProbe = spd::makeRef<BlendProbe>();
		normalEmitter.add(normalProbe);
		normalEmitter.startDelayed(&normalFactory, 1.0f, 0, 0.0f);
		check(!normalEmitter.lightModeForTest(), "normal factory captured");

		renderer->setLightMode();
		normalEmitter.draw();
		check(normalProbe->seen.size() == 1 &&
		          normalProbe->seen[0] == Renderer::BlendMode::Light,
		      "non-light emitter leaves the current mode alone");
		check(renderer->blendMode() == Renderer::BlendMode::Light,
		      "non-light emitter does not reset the mode (Java does not)");
		renderer->setNormalMode();

		game.destroy();
	}

	// ---------------------------------------------------------------- 4
	// Emitter::revive is a real virtual override of Gizmo::revive.
	{
		Game::elapsed = 0.1f;

		RecordingFactory f;
		ProbeEmitter e;
		e.burst(&f, 1);
		e.update();
		check(!e.on, "burst finished before the revive");

		e.kill();
		check(!e.exists && !e.alive, "kill retires the emitter");

		e.visible = false;
		e.fillTarget = false;
		e.autoKill = false;

		Gizmo* asGizmo = &e;
		asGizmo->revive();

		check(e.exists && e.alive, "revive through Gizmo* restores exists/alive");
		check(e.visible, "revive through Gizmo* dispatches to Emitter::revive");
		check(e.fillTarget, "Emitter::revive resets fillTarget");
		check(e.autoKill, "Emitter::revive resets autoKill");

		// If `started` had not been reset, this update would auto-kill the
		// empty emitter.
		e.update();
		check(e.exists, "Emitter::revive resets started");

		Gizmo plain;
		plain.kill();
		plain.revive();
		check(plain.exists && plain.alive, "plain Gizmo::revive still works");
	}

	// ---------------------------------------------------------------- 5
	// An effect's particle count and lifetime: Identification.
	{
		Game::elapsed = 1.0f;

		Random::pushGenerator(1234);
		Identification ident(PointF(50, 50));
		Random::popGenerator();

		checkEq(ident.countLiving(), 20,
		        "Identification spawns two Specks per dot (10 dots)");

		ident.update();
		checkEq(ident.countLiving(), 20, "particles live at half lifespan");
		check(ident.exists, "the effect stays while particles live");

		ident.update();
		checkEq(ident.countLiving(), 0,
		        "all particles die at the end of their 2s lifespan");
		check(!ident.exists, "the effect kills itself when empty");
	}

	// Clean up the statics touched above.
	Game::elapsed = 0.0f;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave41 particles: all %d checks passed\n", g_checks);
	return 0;
}
