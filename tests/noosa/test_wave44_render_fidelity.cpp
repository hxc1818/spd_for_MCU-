// Wave 44 lane C tests: renderer fidelity (brightness, linear filtering,
// recycled effects, beam geometry).
//
// WHAT THIS PINS
//  1. Visual::lighting() applies NoosaScript::brightnessMulti to rm/gm/bm only
//     (never to the additive terms or the alphas), agrees with
//     NoosaScript::lighting(), and feeds both the quad (drawTexture) and the
//     triangle (drawTriangles) paths.
//  2. Bilinear sampling for Texture::Filter::LINEAR textures: an exact lerped
//     texel at a known fraction, CLAMP_TO_EDGE at the borders, alpha
//     interpolated channel-wise, and NEAREST (the default) unchanged.
//  3. Group::recycle<Wound>() reuses a dead Wound instead of allocating, skips
//     dead members of another type, and Wound::hit() goes through it.
//  4. Beam geometry: origin, placement, angle and x scale from start/end, and
//     the fade update.
//
// Headless: plain main, check() helpers, no Game, non-zero exit on failure.

#include <cmath>
#include <cstdint>
#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Beam.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Effects.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Wound.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/NoosaScript.h"
#include "game/com/watabou/noosa/Renderer.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/Transform2D.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/PointF.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::CharSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::Beam;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::Effects;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::Wound;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Camera;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Gizmo;
using spd::game::com::watabou::noosa::Group;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Lighting;
using spd::game::com::watabou::noosa::NoosaScript;
using spd::game::com::watabou::noosa::Renderer;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::Transform2D;
using spd::game::com::watabou::noosa::Visual;
using spd::game::com::watabou::utils::PointF;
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

void checkNear(float got, float want, const char* what, float eps = 1e-4f) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > eps) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d/0x%X, want %d/0x%X)\n", what, got,
		             static_cast<unsigned>(got), want,
		             static_cast<unsigned>(want));
		++g_failures;
	}
}

// The smallest concrete Char: only javaClassName() is pure.
class TestChar : public Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.render.TestChar";
	}
};

spd::Ref<Texture> solidTexture(uint32_t texel) {
	auto bmp = spd::makeRef<Bitmap>(1, 1);
	bmp->set(0, 0, texel);
	return spd::makeRef<Texture>(bmp);
}

// 4x1 ramp with distinct grey levels: 32, 100, 200, 255.
spd::Ref<Texture> rampTexture() {
	auto bmp = spd::makeRef<Bitmap>(4, 1);
	bmp->set(0, 0, 0xFF202020u);
	bmp->set(1, 0, 0xFF646464u);
	bmp->set(2, 0, 0xFFC8C8C8u);
	bmp->set(3, 0, 0xFFFFFFFFu);
	return spd::makeRef<Texture>(bmp);
}

// One triangle through the Renderer with constant UVs, identity model.
void drawTriangle(Renderer& r, const Texture& tex, const Camera& cam,
                  float u, float v, const Lighting& lighting) {
	const float verts[12] = {0, 0, u, v, 8, 0, u, v, 0, 8, u, v};
	const uint16_t idx[3] = {0, 1, 2};
	r.drawTriangles(tex, verts, 3, idx, 3, Transform2D::identity(), cam,
	                lighting);
}

}  // namespace

int main() {
	// ---------------------------------------------------------------- 1
	// Visual::lighting() carries the global brightness multiplier.
	{
		const float saved = NoosaScript::brightnessMulti;
		NoosaScript::brightness(0.5f);

		Visual v(0, 0, 1, 1);
		v.ra = 0.25f;  // an additive term must not be scaled
		const Lighting lit = v.lighting();
		checkNear(lit.rm, 0.5f, "brightness 0.5 scales rm");
		checkNear(lit.gm, 0.5f, "brightness 0.5 scales gm");
		checkNear(lit.bm, 0.5f, "brightness 0.5 scales bm");
		checkNear(lit.am, 1.0f, "brightness leaves am alone");
		checkNear(lit.ra, 0.25f, "brightness leaves the additive terms alone");

		// Same uniform values as the NoosaScript port of script.lighting().
		const Lighting script =
		    NoosaScript::get().lighting(v.rm, v.gm, v.bm, v.am, v.ra, v.ga, v.ba,
		                                v.aa);
		checkNear(script.rm, lit.rm, "Visual::lighting matches NoosaScript rm");
		checkNear(script.gm, lit.gm, "Visual::lighting matches NoosaScript gm");
		checkNear(script.bm, lit.bm, "Visual::lighting matches NoosaScript bm");
		checkNear(script.ra, lit.ra, "Visual::lighting matches NoosaScript ra");

		v.ra = 0;  // the draw checks below use the plain multiplier only

		// Quad path: white at half brightness -> 0x808080 -> 0x8410.
		auto white = solidTexture(0xFFFFFFFFu);
		Camera cam1(0, 0, 1, 1, 1);
		Renderer rq(1, 1);
		rq.clear(0);
		rq.drawTexture(*white, RectF(0, 0, 1, 1), 1, 1, Transform2D::identity(),
		               cam1, false, false, v.lighting());
		checkEq(rq.pixelAt(0, 0), 0x8410, "quad path applies the brightness");

		// Triangle path: the same Visual lighting on the fan primitive.
		Camera cam8(0, 0, 8, 8, 1);
		Renderer rt(8, 8);
		rt.clear(0);
		drawTriangle(rt, *white, cam8, 0.5f, 0.5f, v.lighting());
		checkEq(rt.pixelAt(1, 1), 0x8410,
		        "triangle path applies the brightness");

		// Baseline: no dimming at the default multiplier.
		NoosaScript::brightness(1.0f);
		Renderer rb(8, 8);
		rb.clear(0);
		drawTriangle(rb, *white, cam8, 0.5f, 0.5f, v.lighting());
		checkEq(rb.pixelAt(1, 1), 0xFFFF, "brightness 1 keeps the texel");

		// Full dimming is black.
		NoosaScript::brightness(0.0f);
		Renderer rz(8, 8);
		rz.clear(0xFFFF);
		drawTriangle(rz, *white, cam8, 0.5f, 0.5f, v.lighting());
		checkEq(rz.pixelAt(1, 1), 0x0000, "brightness 0 renders black");

		NoosaScript::brightness(saved);
	}

	// ---------------------------------------------------------------- 2
	// Bilinear sampling for LINEAR textures (nearest stays the default).
	{
		auto tex = rampTexture();
		check(tex->filter() == Texture::Filter::NEAREST,
		      "nearest is the default filter");

		Camera cam(0, 0, 8, 8, 1);
		Renderer r(8, 8);

		// Nearest, unchanged: pixel 3 centre -> u = 3.5/8 = 0.4375 ->
		// fx = 1.75 -> floor -> texel 1 (100) -> RGB565 0x632C.
		r.clear(0);
		r.drawTexture(*tex, RectF(0, 0, 1, 1), 8, 8, Transform2D::identity(),
		              cam, false, false, Lighting{});
		checkEq(r.pixelAt(3, 0), 0x632C, "nearest samples floor(fx)");

		tex->filter(Texture::Filter::LINEAR);

		// Bilinear: fx = 1.75 -> x = fx - 0.5 = 1.25 -> between texels 1 and
		// 2, 25% towards 200: 100 + (200-100)*0.25 = 125 -> 0x7D -> 0x7BEF.
		r.clear(0);
		r.drawTexture(*tex, RectF(0, 0, 1, 1), 8, 8, Transform2D::identity(),
		              cam, false, false, Lighting{});
		checkEq(r.pixelAt(3, 0), 0x7BEF,
		        "bilinear lerps 100 and 200 at fraction 0.25");

		// CLAMP_TO_EDGE on the left: x = -0.25 clamps both taps to texel 0
		// (32 -> 0x2104) instead of blending in transparent border.
		checkEq(r.pixelAt(0, 0), 0x2104, "bilinear clamps at the left edge");

		// CLAMP_TO_EDGE on the right: x = 3.25 clamps both taps to texel 3.
		checkEq(r.pixelAt(7, 0), 0xFFFF, "bilinear clamps at the right edge");

		// Vertical clamp: a triangle with v = 0 samples y = -0.5, which must
		// clamp to row 0 of a 1-row texture, not blend with a transparent row.
		auto oneRow = solidTexture(0xFF808080u);
		oneRow->filter(Texture::Filter::LINEAR);
		Renderer rv(8, 8);
		rv.clear(0);
		drawTriangle(rv, *oneRow, cam, 0.5f, 0.0f, Lighting{});
		checkEq(rv.pixelAt(1, 1), 0x8410,
		        "bilinear clamps vertically instead of fading to transparent");

		// Alpha interpolates channel-wise like GL_LINEAR: opaque red to
		// transparent red at u = 0.4375 -> alpha 159, red 255; source-over
		// black -> 0x9F red -> 0x9800.
		auto fade = spd::makeRef<Bitmap>(2, 1);
		fade->set(0, 0, 0xFFFF0000u);
		fade->set(1, 0, 0x00FF0000u);
		auto fadeTex = spd::makeRef<Texture>(fade);
		fadeTex->filter(Texture::Filter::LINEAR);
		Renderer ra(8, 8);
		ra.clear(0);
		ra.drawTexture(*fadeTex, RectF(0, 0, 1, 1), 8, 8,
		               Transform2D::identity(), cam, false, false, Lighting{});
		checkEq(ra.pixelAt(3, 0), 0x9800,
		        "bilinear interpolates alpha (159/255 of red)");

		// The triangle path uses the same filter flag: constant u = 0.5 ->
		// fx = 2.0 -> x = 1.5 -> halfway between 100 and 200 = 150 -> 0x94B2.
		Renderer rt(8, 8);
		rt.clear(0);
		drawTriangle(rt, *tex, cam, 0.5f, 0.5f, Lighting{});
		checkEq(rt.pixelAt(1, 1), 0x94B2,
		        "triangle path does the bilinear lerp too");
	}

	// ---------------------------------------------------------------- 3
	// Typed Group::recycle and Wound's use of it.
	{
		auto sheet =
		    spd::makeRef<Texture>(spd::makeRef<Bitmap>(64, 64, 0xFFFFFFFFu));
		Effects::setTexture(sheet);

		auto group = spd::makeRef<Group>();
		auto sprite = spd::makeRef<CharSprite>();
		group->add(sprite);

		// A dead member of another type must be skipped by the typed path.
		auto deadImage = spd::makeRef<Image>();
		group->add(deadImage);
		deadImage->kill();

		TestChar ch;
		ch.sprite = sprite.get();

		// First hit: nothing dead of type Wound -> a new Wound is created.
		Wound::hit(ch);
		checkEq(group->length, 3, "first hit adds one Wound to the group");
		spd::Ref<Gizmo> woundMember =
		    group->get(group->length - 1);  // bringToFront put it last

		// Kill it: the group keeps the dead member (Java's recycle contract).
		woundMember->kill();
		checkEq(group->length, 3, "a dead Wound stays in the group");

		// Second hit reuses the same instance: no new member, same address.
		Wound::hit(ch);
		checkEq(group->length, 3, "second hit reuses instead of adding");
		check(group->get(group->length - 1) == woundMember,
		      "the same Wound instance is recycled");

		// Typed recycle skips the dead Image (different type token).
		woundMember->kill();
		auto recycled = group->recycle<Wound>();
		check(static_cast<void*>(recycled.get()) ==
		          static_cast<void*>(woundMember.get()),
		      "typed recycle returns the dead Wound, not the dead Image");

		// Untyped recycle keeps Java's recycle(null): first dead of any type.
		check(group->recycle() == deadImage,
		      "untyped recycle still reuses any dead member");

		Effects::setTexture(nullptr);
	}

	// ---------------------------------------------------------------- 4
	// Beam geometry (death ray: 16x8 frame from the effects sheet).
	{
		auto sheet =
		    spd::makeRef<Texture>(spd::makeRef<Bitmap>(64, 64, 0xFFFFFFFFu));
		Effects::setTexture(sheet);

		const PointF s(10, 20);
		const PointF e(40, 60);  // dx = 30, dy = 40, distance 50
		Beam::DeathRay ray(s, e);

		checkNear(ray.width, 16.0f, "death ray width is the 16px frame");
		checkNear(ray.height, 8.0f, "death ray height is the 8px frame");
		checkNear(ray.origin.x, 0.0f, "beam origin x is 0");
		checkNear(ray.origin.y, 4.0f, "beam origin y is height/2");
		checkNear(ray.x, 10.0f, "beam x is start minus origin");
		checkNear(ray.y, 16.0f, "beam y is start minus origin");

		const double pi = 3.14159265358979323846;
		const float wantAngle =
		    static_cast<float>(std::atan2(40.0, 30.0) * 180.0 / pi);
		checkNear(ray.angle, wantAngle, "beam angle is atan2(dy, dx) degrees", 1e-3f);
		checkNear(ray.scale.x, 50.0f / 16.0f, "beam x scale is distance/width");

		// update(): fade by the fraction of time left, then die at zero.
		const float savedElapsed = Game::elapsed;
		Game::elapsed = 0.25f;
		ray.update();  // p = 1.0, timeLeft 0.25
		checkNear(ray.am, 1.0f, "beam starts fully opaque");
		ray.update();  // p = 0.5, timeLeft 0 -> kill
		checkNear(ray.am, 0.5f, "beam alpha follows the remaining time");
		checkNear(ray.scale.y, 0.5f, "beam shrinks vertically as it fades");
		check(!ray.alive, "beam dies when the time runs out");
		Game::elapsed = savedElapsed;

		Effects::setTexture(nullptr);
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave44 render fidelity: all %d checks passed\n", g_checks);
	return 0;
}
