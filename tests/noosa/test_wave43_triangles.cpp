// Wave 43 lane D tests: the triangle primitive path.
//
// WHAT THIS PINS
//  1. Rasterisation of a simple triangle: the exact pixel set (a 10x10 right
//     triangle covers 55 pixels), the top-left fill rule on the hypotenuse,
//     and winding independence (the area sign is normalised, so both index
//     orders paint the identical set).
//  2. Two triangles forming a square paint every pixel exactly once: a seam
//     pixel claimed twice would blend twice and change value.
//  3. The triangle path blends exactly like the quad path: same Normal/Light
//     math and the same RGB565 rounding for a set of texel colours, plus the
//     lighting equation applied per texel.
//  4. Bounds clipping: the scissor bounds the triangle, huge coordinates are
//     guard-banded instead of overflowing, non-finite vertices are skipped,
//     and degenerate / out-of-range / incomplete triangles are ignored.
//  5. A triangle fan: every additional triangle in the index list paints its
//     own sector (the fan's triangle count), and the total area matches the
//     inscribed polygon.
//  6. Flare::draw() and CircleArc::draw() submit non-zero geometry through
//     the Renderer, honour their sweep, and restore the blend mode exactly
//     like Java (light mode restores Normal, non-light leaves it alone).

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CircleArc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Flare.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Renderer.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/Transform2D.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/Rect.h"
#include "game/com/watabou/utils/RectF.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::CircleArc;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::Flare;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Camera;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Lighting;
using spd::game::com::watabou::noosa::Renderer;
using spd::game::com::watabou::noosa::Scene;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::Transform2D;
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
		std::fprintf(stderr, "FAIL: %s (got 0x%04X, want 0x%04X)\n",
		             what, static_cast<unsigned>(got),
		             static_cast<unsigned>(want));
		++g_failures;
	}
}

spd::Ref<Texture> whiteTexture() {
	auto bmp = spd::makeRef<Bitmap>(1, 1);
	bmp->set(0, 0, 0xFFFFFFFFu);
	return spd::makeRef<Texture>(bmp);
}

spd::Ref<Texture> solidTexture(uint32_t texel) {
	auto bmp = spd::makeRef<Bitmap>(1, 1);
	bmp->set(0, 0, texel);
	return spd::makeRef<Texture>(bmp);
}

int countPainted(const Renderer& r) {
	int n = 0;
	for (int y = 0; y < r.height(); y++) {
		for (int x = 0; x < r.width(); x++) {
			if (r.pixelAt(x, y) != 0) n++;
		}
	}
	return n;
}

// One triangle through the Renderer, UVs pointing at the middle of the
// (usually 1x1) texture, identity model, no lighting tweaks.
void drawTriangle(Renderer& r, const Texture& tex, const Camera& cam,
                  float x0, float y0, float x1, float y1, float x2, float y2,
                  const Lighting& lighting = Lighting{}) {
	const float verts[12] = {x0, y0, 0.5f, 0.5f,
	                        x1, y1, 0.5f, 0.5f,
	                        x2, y2, 0.5f, 0.5f};
	const uint16_t idx[3] = {0, 1, 2};
	r.drawTriangles(tex, verts, 3, idx, 3, Transform2D::identity(), cam,
	                lighting);
}

// The RGB565 a single texel produces through drawTexture (the quad path).
uint16_t quadPixel(uint32_t texel, uint16_t background, bool light) {
	auto tex = solidTexture(texel);
	Camera cam(0, 0, 1, 1, 1);
	Renderer r(1, 1);
	r.clear(background);
	if (light) r.setLightMode();
	r.drawTexture(*tex, RectF(0, 0, 1, 1), 1, 1, Transform2D::identity(), cam,
	              false, false, Lighting{});
	return r.pixelAt(0, 0);
}

// The same texel through the triangle path.
uint16_t trianglePixel(uint32_t texel, uint16_t background, bool light) {
	auto tex = solidTexture(texel);
	Camera cam(0, 0, 1, 1, 1);
	Renderer r(1, 1);
	r.clear(background);
	if (light) r.setLightMode();
	drawTriangle(r, *tex, cam, 0, 0, 1, 0, 0, 1);
	return r.pixelAt(0, 0);
}

// A fan exactly like Flare/CircleArc build: centre vertex 0, two rim vertices
// per triangle, indices {0, 1+2i, 2+2i}.
struct Fan {
	std::vector<float> verts;
	std::vector<uint16_t> idx;
	int triangles = 0;

	int vertexCount() const { return static_cast<int>(verts.size() / 4); }
};

Fan makeFan(float cx, float cy, float radius, int n) {
	const float twoPi = 6.2831853f;
	Fan fan;
	fan.triangles = n;
	fan.verts.push_back(cx);
	fan.verts.push_back(cy);
	fan.verts.push_back(0.25f);
	fan.verts.push_back(0.0f);
	for (int i = 0; i < n; i++) {
		float a = static_cast<float>(i) * twoPi / static_cast<float>(n);
		fan.verts.push_back(cx + std::cos(a) * radius);
		fan.verts.push_back(cy + std::sin(a) * radius);
		fan.verts.push_back(0.75f);
		fan.verts.push_back(0.0f);
		a += 3.1415926f / static_cast<float>(n);
		fan.verts.push_back(cx + std::cos(a) * radius);
		fan.verts.push_back(cy + std::sin(a) * radius);
		fan.verts.push_back(0.75f);
		fan.verts.push_back(0.0f);
		fan.idx.push_back(0);
		fan.idx.push_back(static_cast<uint16_t>(1 + i * 2));
		fan.idx.push_back(static_cast<uint16_t>(2 + i * 2));
	}
	return fan;
}

// A pixel well inside the i-th ray of an n-triangle fan: the triangles span
// [i*2pi/n, (i+0.5)*2pi/n], so the probe sits at a quarter step.
void sectorProbe(int cx, int cy, float radius, int sector, int n,
                 int& px, int& py) {
	const float angle = (static_cast<float>(sector) + 0.25f) * 6.2831853f /
	                    static_cast<float>(n);
	px = static_cast<int>(std::lround(static_cast<float>(cx) +
	                                 std::cos(angle) * radius * 0.5f));
	py = static_cast<int>(std::lround(static_cast<float>(cy) +
	                                 std::sin(angle) * radius * 0.5f));
}

// Furthest painted pixel centre from (cx, cy): pins how far the gradient
// reaches without depending on one exact probe pixel.
float maxPaintedRadius(const Renderer& r, float cx, float cy) {
	float best = 0;
	for (int y = 0; y < r.height(); y++) {
		for (int x = 0; x < r.width(); x++) {
			if (r.pixelAt(x, y) == 0) continue;
			const float dx = static_cast<float>(x) + 0.5f - cx;
			const float dy = static_cast<float>(y) + 0.5f - cy;
			const float d = std::sqrt(dx * dx + dy * dy);
			if (d > best) best = d;
		}
	}
	return best;
}

spd::Ref<Scene> emptyScene() { return nullptr; }

}  // namespace

int main() {
	// ---------------------------------------------------------------- 1
	// A simple triangle: exact pixel set + top-left rule + winding.
	{
		Renderer r(16, 16);
		Camera cam(0, 0, 16, 16, 1);
		auto tex = whiteTexture();

		r.clear(0);
		drawTriangle(r, *tex, cam, 0, 0, 10, 0, 0, 10);
		// Pixel centres with x >= 0, y >= 0 and x + y <= 10: 1+2+...+10.
		checkEq(countPainted(r), 55, "10x10 right triangle covers 55 pixels");
		checkEq(r.pixelAt(0, 0), 0xFFFF, "interior pixel is painted");
		checkEq(r.pixelAt(5, 4), 0xFFFF, "interior pixel near the hypotenuse");
		checkEq(r.pixelAt(9, 0), 0xFFFF, "hypotenuse pixel owned by the triangle");
		checkEq(r.pixelAt(0, 9), 0xFFFF, "hypotenuse pixel at the other end");
		checkEq(r.pixelAt(5, 5), 0, "pixel just outside the hypotenuse");
		checkEq(r.pixelAt(10, 0), 0, "pixel past the base");

		// Reversed index order: same triangle, opposite winding. The
		// rasteriser normalises the winding, so the painted set is identical.
		Renderer rr(16, 16);
		rr.clear(0);
		drawTriangle(rr, *tex, cam, 0, 10, 10, 0, 0, 0);
		checkEq(countPainted(rr), 55, "reversed winding covers the same count");
		bool sameMask = true;
		for (int y = 0; y < 16; y++) {
			for (int x = 0; x < 16; x++) {
				sameMask = sameMask &&
				           ((r.pixelAt(x, y) != 0) == (rr.pixelAt(x, y) != 0));
			}
		}
		check(sameMask, "reversed winding paints the identical pixel set");
	}

	// ---------------------------------------------------------------- 2
	// Two triangles forming a square: no seam pixel is blended twice.
	{
		Renderer r(16, 16);
		Camera cam(0, 0, 16, 16, 1);
		auto tex = solidTexture(0x80FFFFFFu);  // 50% white
		const float verts[16] = {0, 0, 0.5f, 0.5f,
		                        10, 0, 0.5f, 0.5f,
		                        10, 10, 0.5f, 0.5f,
		                        0, 10, 0.5f, 0.5f};
		const uint16_t idx[6] = {0, 1, 2, 0, 2, 3};
		r.clear(0);
		r.drawTriangles(*tex, verts, 4, idx, 6, Transform2D::identity(), cam,
		                Lighting{});

		// 50% white over black, source-over: 0x808080 -> 0x8410. A pixel
		// painted twice would be ~0xC0C0C0 -> 0xC186 instead.
		int wrong = 0;
		for (int y = 0; y < 10; y++) {
			for (int x = 0; x < 10; x++) {
				if (r.pixelAt(x, y) != 0x8410) wrong++;
			}
		}
		checkEq(wrong, 0, "square interior painted exactly once (no seam)");
		checkEq(countPainted(r), 100, "square covers exactly 10x10 pixels");
	}

	// ---------------------------------------------------------------- 3
	// Same blend math and RGB565 rounding as the quad path.
	{
		const uint32_t texels[] = {0xFFFF0000u, 0x800000FFu, 0x7F00FF00u,
		                          0xFF123456u, 0x00FFFFFFu};
		const uint16_t backgrounds[] = {0x0000, 0xF800, 0x8410};
		for (uint32_t texel : texels) {
			for (uint16_t bg : backgrounds) {
				for (int light = 0; light < 2; light++) {
					checkEq(trianglePixel(texel, bg, light != 0),
					        quadPixel(texel, bg, light != 0),
					        "triangle blend/rounding matches the quad path");
				}
			}
		}

		// Explicit values for the 50% blue over red case the wave41 test
		// pins as well.
		checkEq(trianglePixel(0x800000FFu, 0xF800, false), 0x7810,
		        "normal mode averages red and blue");
		checkEq(trianglePixel(0x800000FFu, 0xF800, true), 0xF810,
		        "light mode adds blue to red");

		// The lighting equation is applied per texel: half the red
		// multiplier on a mid grey gives (64, 128, 128).
		Renderer r(8, 8);
		Camera cam(0, 0, 8, 8, 1);
		auto tex = solidTexture(0xFF808080u);
		Lighting lighting;
		lighting.rm = 0.5f;
		r.clear(0);
		drawTriangle(r, *tex, cam, 0, 0, 8, 0, 0, 8, lighting);
		checkEq(r.pixelAt(1, 1), 0x4410, "triangle path applies lighting");
	}

	// ---------------------------------------------------------------- 4
	// Bounds clipping and robustness.
	{
		Renderer r(16, 16);
		Camera cam(0, 0, 16, 16, 1);
		auto tex = whiteTexture();

		r.clear(0);
		r.setClip(Rect(2, 2, 6, 6));
		drawTriangle(r, *tex, cam, -100, -100, 100, -100, 0, 100);
		checkEq(countPainted(r), 16, "clip bounds the triangle to 4x4");
		checkEq(r.pixelAt(2, 2), 0xFFFF, "first clipped pixel painted");
		checkEq(r.pixelAt(5, 5), 0xFFFF, "last clipped pixel painted");
		checkEq(r.pixelAt(1, 1), 0, "outside the clip untouched (left/top)");
		checkEq(r.pixelAt(6, 6), 0, "outside the clip untouched (right/bottom)");

		// A triangle far outside the clip paints nothing.
		r.clear(0);
		drawTriangle(r, *tex, cam, 100, 100, 200, 100, 100, 200);
		checkEq(countPainted(r), 0, "off-screen triangle paints nothing");

		// Huge coordinates are guard-banded, not overflowed to NaN.
		r.clear(0);
		r.resetClip();
		r.setClip(Rect(2, 2, 6, 6));
		drawTriangle(r, *tex, cam, -1e30f, -1e30f, 1e30f, -1e30f, 0, 1e30f);
		checkEq(countPainted(r), 16, "huge triangle still fills the clip");

		// Non-finite vertices are skipped.
		r.clear(0);
		r.resetClip();
		const float nan = std::numeric_limits<float>::quiet_NaN();
		drawTriangle(r, *tex, cam, nan, 0, 10, 0, 0, 10);
		checkEq(countPainted(r), 0, "NaN vertex skips the triangle");
		drawTriangle(r, *tex, cam, 0, 0,
		             std::numeric_limits<float>::infinity(), 0, 0, 10);
		checkEq(countPainted(r), 0, "infinite vertex skips the triangle");

		// Degenerate, out-of-range and incomplete index lists.
		const float verts[12] = {0, 0, 0.5f, 0.5f,
		                        4, 0, 0.5f, 0.5f,
		                        0, 4, 0.5f, 0.5f};
		r.clear(0);
		const uint16_t bad[3] = {0, 1, 3};
		r.drawTriangles(*tex, verts, 3, bad, 3, Transform2D::identity(), cam,
		                Lighting{});
		checkEq(countPainted(r), 0, "out-of-range index is skipped");

		const uint16_t degenerate[3] = {0, 1, 1};
		r.drawTriangles(*tex, verts, 3, degenerate, 3, Transform2D::identity(),
		                cam, Lighting{});
		checkEq(countPainted(r), 0, "degenerate triangle is skipped");

		const uint16_t incomplete[4] = {0, 1, 2, 0};
		r.drawTriangles(*tex, verts, 3, incomplete, 4,
		                Transform2D::identity(), cam, Lighting{});
		check(countPainted(r) > 0,
		      "trailing index of an incomplete triple is ignored");

		r.clear(0);
		r.drawTriangles(*tex, verts, 3, nullptr, 3, Transform2D::identity(),
		                cam, Lighting{});
		checkEq(countPainted(r), 0, "null index data is ignored");
		r.drawTriangles(*tex, nullptr, 3, incomplete, 3,
		                Transform2D::identity(), cam, Lighting{});
		checkEq(countPainted(r), 0, "null vertex data is ignored");
	}

	// ---------------------------------------------------------------- 5
	// A fan: every triangle in the list paints its own ray.
	{
		Renderer r(32, 32);
		Camera cam(0, 0, 32, 32, 1);
		auto tex = whiteTexture();
		const int n = 8;
		const float cx = 16.0f;
		const float cy = 16.0f;
		const float radius = 12.0f;
		const Fan fan = makeFan(cx, cy, radius, n);

		int prev = 0;
		for (int k = 1; k <= n; k++) {
			r.clear(0);
			r.drawTriangles(*tex, fan.verts.data(), fan.vertexCount(),
			                fan.idx.data(), k * 3, Transform2D::identity(),
			                cam, Lighting{});
			const int painted = countPainted(r);
			check(painted > prev, "each added fan triangle paints more pixels");
			prev = painted;

			int px = 0, py = 0;
			sectorProbe(16, 16, radius, k - 1, n, px, py);
			check(r.pixelAt(px, py) != 0,
			      "the k-th fan triangle covers its ray");
			if (k < n) {
				sectorProbe(16, 16, radius, k, n, px, py);
				checkEq(r.pixelAt(px, py), 0,
				        "the next ray is still uncovered");
			}
		}
		// n rays of angular width pi/n: total area n/2 * R^2 * sin(pi/n) =
		// ~220 px for n = 8, R = 12; allow for the pixel-centre
		// quantisation on the thin triangles' boundaries.
		check(prev >= 190 && prev <= 250,
		      "full fan area matches the ray triangles");
	}

	// ---------------------------------------------------------------- 6
	// Flare and CircleArc submit real geometry (needs a Game Renderer).
	{
		Game game(emptyScene, 64, 64);
		game.create();
		Renderer* renderer = Game::renderer();
		check(renderer != nullptr, "Game creates a Renderer");
		if (renderer == nullptr) return 1;

		Camera cam(0, 0, 64, 64, 1);

		// --- Flare: gradient fan, light mode by default.
		auto flare = spd::makeRef<Flare>(8, 12.0f);
		flare->x = 32;
		flare->y = 32;
		flare->camera_ = &cam;

		renderer->clear(0);
		renderer->setNormalMode();
		flare->draw();
		check(countPainted(*renderer) > 0,
		      "Flare::draw submits non-zero geometry");
		check(renderer->blendMode() == Renderer::BlendMode::Normal,
		      "Flare restores normal blending after a light-mode draw");
		// The gradient runs u = 0.25 (bright) at the centre to 0.75 (clear)
		// at the tips (texel 3 is already transparent), so the bright core
		// paints and nothing near the 12 px rim does. With the gradient
		// sampled the wrong way round the whole ray would paint.
		//
		// The gradient texture is LINEAR-filtered, exactly like Java's
		// TextureCache.createGradient(), so bilinear sampling bleeds the
		// transparent tail slightly past the last opaque texel: the measured
		// reach is 11.31 px (8*sqrt2), versus 8.94 px under nearest sampling.
		// The lower bound pins that bilinear bleed (a revert to NEAREST drops
		// back to ~8.9), the upper bound keeps the reach short of the 12 px
		// tips where the gradient is fully transparent.
		const float flareReach = maxPaintedRadius(*renderer, 32.5f, 32.5f);
		check(flareReach >= 4.0f, "Flare paints its bright core");
		check(flareReach >= 10.5f,
		      "Flare samples its gradient LINEAR (bilinear tail bleed)");
		check(flareReach <= 11.5f, "Flare's gradient fades out before the tips");

		// A non-light Flare leaves the current blend mode untouched.
		flare->color(0xFFFF0000, false);
		renderer->setLightMode();
		flare->draw();
		check(renderer->blendMode() == Renderer::BlendMode::Light,
		      "non-light Flare leaves the blend mode alone (Java does not reset)");
		renderer->setNormalMode();

		// --- CircleArc: solid fan, sweep controls how much is submitted.
		auto arc = spd::makeRef<CircleArc>(16, 10.0f);
		arc->x = 32;
		arc->y = 32;
		arc->camera_ = &cam;

		renderer->clear(0);
		renderer->setNormalMode();
		arc->draw();
		const int full = countPainted(*renderer);
		check(full > 0, "CircleArc::draw submits non-zero geometry");
		check(renderer->blendMode() == Renderer::BlendMode::Normal,
		      "CircleArc restores normal blending after a light-mode draw");

		renderer->clear(0);
		arc->setSweep(0.5f);
		arc->draw();
		const int half = countPainted(*renderer);
		check(half > 0 && half < full,
		      "a half sweep submits fewer pixels than the full circle");

		game.destroy();
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave43 triangles: all %d checks passed\n", g_checks);
	return 0;
}
