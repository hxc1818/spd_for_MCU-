// Tests for the noosa Camera port.
//
// WHAT THIS PINS
//  1. createFullscreen() arithmetic, including the ceil() and the centred
//     offset, for zoom 1 and a non-integer fit (zoom 2).
//  2. The screen<->camera transforms are inverses of each other, and
//     snapTo(cx,cy) really puts (cx,cy) at the centre of the screen.
//  3. zoomTo(zoom) keeps the world point under the screen centre fixed.
//  4. hitTest uses the screen rectangle [x, x+screenWidth) x [y, ...), not the
//     world space.
//  5. panTo + update converge in one step at intensity 1 (the Java update
//     factor is min(1, elapsed*intensity)).
//  6. The port-only renderTransform()/worldToScreen() agree with
//     cameraToScreen() when there is no shake.
//
// No display and no HAL backend are needed: Camera is pure math. Game's static
// width/height are set directly, which is what Camera reads.

#include <cmath>
#include <cstdio>

#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"

using spd::game::com::watabou::noosa::Camera;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::PointF;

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
	if (std::fabs(got - want) > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

}  // namespace

int main() {
	Game::width = 480;
	Game::height = 320;

	// ---------------------------------------------------------------- 1
	{
		auto cam = Camera::createFullscreen(1.0f);
		checkEq(cam->x, 0, "zoom 1: x");
		checkEq(cam->y, 0, "zoom 1: y");
		checkEq(cam->width, 480, "zoom 1: width");
		checkEq(cam->height, 320, "zoom 1: height");
		checkEq(cam->screenWidth, 480, "zoom 1: screenWidth");
		checkEq(cam->screenHeight, 320, "zoom 1: screenHeight");
		check(cam->fullScreen, "zoom 1: fullScreen");
		checkNear(cam->zoom, 1.0f, "zoom 1: zoom");
	}
	{
		// ceil(480/2)=240, ceil(320/2)=160, offset (480-480)/2 = 0.
		auto cam = Camera::createFullscreen(2.0f);
		checkEq(cam->width, 240, "zoom 2: width");
		checkEq(cam->height, 160, "zoom 2: height");
		checkEq(cam->x, 0, "zoom 2: x");
		checkEq(cam->y, 0, "zoom 2: y");
	}
	{
		// 480/3 = 160 exactly; use zoom 1.5 to exercise ceil: 480/1.5=320,
		// 320/1.5=213.33 -> 214, offset (320-321)/2 = -1 (int truncation).
		auto cam = Camera::createFullscreen(1.5f);
		checkEq(cam->width, 320, "zoom 1.5: width");
		checkEq(cam->height, 214, "zoom 1.5: height");
		checkEq(cam->x, 0, "zoom 1.5: x");
		checkEq(cam->y, 0, "zoom 1.5: y (ceil + truncating offset)");
	}

	// ---------------------------------------------------------------- 2/3/4
	auto cam = Camera::createFullscreen(1.0f);
	Camera::reset(cam);
	check(Camera::main == cam, "reset sets Camera.main");

	check(cam->hitTest(0, 0), "hitTest top-left inside");
	check(cam->hitTest(479, 319), "hitTest bottom-right inside");
	check(!cam->hitTest(480, 0), "hitTest right edge exclusive");
	check(!cam->hitTest(0, 320), "hitTest bottom edge exclusive");
	check(!cam->hitTest(-1, 0), "hitTest negative");

	cam->scroll.set(10, 20);
	{
		const PointF p = cam->screenToCamera(30, 40);
		checkNear(p.x, 40, "screenToCamera x with scroll");
		checkNear(p.y, 60, "screenToCamera y with scroll");
	}
	cam->scroll.set(0, 0);

	cam->zoomTo(2.0f, 240, 160);
	checkEq(cam->width, 240, "zoomTo: width");
	checkEq(cam->height, 160, "zoomTo: height");
	{
		// The world point under the screen centre must not move.
		const PointF p = cam->screenToCamera(240, 160);
		checkNear(p.x, 240, "zoomTo keeps focus x");
		checkNear(p.y, 160, "zoomTo keeps focus y");
	}

	cam->snapTo(100, 100);
	{
		const PointF p = cam->screenToCamera(240, 160);
		checkNear(p.x, 100, "snapTo centres x");
		checkNear(p.y, 100, "snapTo centres y");
	}

	{
		const Point s = cam->cameraToScreen(100, 100);
		checkEq(s.x, 240, "cameraToScreen x");
		checkEq(s.y, 160, "cameraToScreen y");
	}

	checkNear(cam->screenWidthF(), 480, "screenWidthF");
	checkNear(cam->screenHeightF(), 320, "screenHeightF");

	// ---------------------------------------------------------------- 6
	{
		const PointF a = cam->worldToScreen(123, 45);
		const Point b = cam->cameraToScreen(123, 45);
		checkNear(a.x, static_cast<float>(b.x), "worldToScreen x == cameraToScreen x");
		checkNear(a.y, static_cast<float>(b.y), "worldToScreen y == cameraToScreen y");

		const auto t = cam->renderTransform();
		float tx = 0, ty = 0;
		t.transformPoint(123, 45, tx, ty);
		checkNear(tx, a.x, "renderTransform x == worldToScreen x");
		checkNear(ty, a.y, "renderTransform y == worldToScreen y");
	}

	// ---------------------------------------------------------------- 5
	cam->snapTo(0, 0);
	{
		const PointF target(100, 100);
		cam->panTo(target, 1.0f);
		Game::elapsed = 1.0f;
		cam->update();
		// scroll = target - (width/2, height/2) = (100-120, 100-80)
		checkNear(cam->scroll.x, -20, "panTo converged x");
		checkNear(cam->scroll.y, 20, "panTo converged y");
	}

	// centre offset shifts both scroll and pan target.
	cam->snapTo(0, 0);
	cam->setCenterOffset(5, 7);
	checkNear(cam->scroll.x, -115, "setCenterOffset adjusts scroll x");
	checkNear(cam->scroll.y, 7 - 80, "setCenterOffset adjusts scroll y");

	// resize changes the world size and the screen size (zoom unchanged).
	cam->resize(200, 100);
	checkEq(cam->width, 200, "resize width");
	checkEq(cam->height, 100, "resize height");
	checkEq(cam->screenWidth, 400, "resize screenWidth = width*zoom");

	// shift offsets the scroll without touching the pan intensity.
	cam->scroll.set(0, 0);
	cam->shift(PointF(3, 4));
	checkNear(cam->scroll.x, 3, "shift x");
	checkNear(cam->scroll.y, 4, "shift y");

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("camera: all %d checks passed\n", g_checks);
	return 0;
}
