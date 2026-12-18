// Tests for the noosa Tweener family.
//
// WHAT THIS PINS
//  1. Timing: elapsed advances by Game.elapsed, progress = elapsed / interval,
//     and the final update applies progress exactly 1 (not the overshoot
//     ratio).
//  2. The Java half-frame clamp: when one more frame would overshoot by less
//     than half a frame, the tweener finishes one frame early.
//  3. kill-on-finish: a finished tweener is neither alive nor existing.
//  4. onComplete fires exactly once, also when driven through a Group (which
//     stops updating it after kill()).
//  5. stop(true) completes on the next update; stop(false) cancels but still
//     fires onComplete on the next update (Java behaviour, kept).
//  6. PosTweener / ScaleTweener / AlphaTweener interpolation and exact end
//     values.
//  7. Delayer timing, including the zero-interval default constructor.
//  8. CameraScrollTweener: start snapshots Camera.scroll at construction,
//     updateValues interpolates it toward `end`, and the camera's scroll is
//     exact at completion.
//  9. The port-only null-camera guard (Java would NPE): construction defaults
//     start to (0,0) and update() still completes without touching anything.

#include <cstdio>

#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/noosa/tweeners/AlphaTweener.h"
#include "game/com/watabou/noosa/tweeners/CameraScrollTweener.h"
#include "game/com/watabou/noosa/tweeners/Delayer.h"
#include "game/com/watabou/noosa/tweeners/PosTweener.h"
#include "game/com/watabou/noosa/tweeners/ScaleTweener.h"

using spd::game::com::watabou::noosa::Camera;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Group;
using spd::game::com::watabou::noosa::Visual;
using spd::game::com::watabou::noosa::tweeners::AlphaTweener;
using spd::game::com::watabou::noosa::tweeners::CameraScrollTweener;
using spd::game::com::watabou::noosa::tweeners::Delayer;
using spd::game::com::watabou::noosa::tweeners::PosTweener;
using spd::game::com::watabou::noosa::tweeners::ScaleTweener;
using spd::game::com::watabou::noosa::tweeners::Tweener;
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
	const float diff = got - want;
	if (diff > 1e-5f || diff < -1e-5f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

class CountingListener : public Tweener::Listener {
public:
	int calls = 0;
	Tweener* last = nullptr;

	void onComplete(Tweener* tweener) override {
		++calls;
		last = tweener;
	}
};

}  // namespace

int main() {
	// ---------------------------------------------------------------- 1
	// PosTweener: progression, final exactness, listener, kill-on-finish.
	{
		Game::elapsed = 0.25f;
		Visual v(0, 0, 10, 10);
		auto t = spd::makeRef<PosTweener>(&v, PointF(100, 200), 1.0f);
		CountingListener listener;
		t->listener = &listener;

		check(t->target == &v, "target is the visual");
		checkNear(t->interval, 1.0f, "interval stored");

		t->update();
		checkNear(t->elapsed, 0.25f, "elapsed advances by Game.elapsed");
		checkNear(v.x, 25.0f, "pos x at 25%");
		checkNear(v.y, 50.0f, "pos y at 25%");
		checkEq(listener.calls, 0, "no callback mid-way");

		t->update();
		t->update();
		checkNear(v.x, 75.0f, "pos x at 75%");
		check(t->exists && t->alive, "still alive before the end");

		t->update();
		checkNear(v.x, 100.0f, "final x exact");
		checkNear(v.y, 200.0f, "final y exact");
		checkNear(t->elapsed, 1.0f, "elapsed clamped to interval");
		checkEq(listener.calls, 1, "onComplete once");
		check(listener.last == t.get(), "listener received the tweener");
		check(!t->exists && !t->alive, "kill on finish");
	}

	// ---------------------------------------------------------------- 2
	// Half-frame clamp: 5 frames of 0.19 finish at 0.95 instead of 1.14.
	{
		Game::elapsed = 0.19f;
		Visual v(0, 0, 10, 10);
		auto t = spd::makeRef<PosTweener>(&v, PointF(190, 0), 1.0f);

		for (int i = 0; i < 4; i++) {
			t->update();
		}
		checkNear(t->elapsed, 0.76f, "0.76 after four frames");
		check(t->exists, "still running at 0.76");

		t->update();
		checkNear(t->elapsed, 1.0f, "clamped up to the interval");
		checkNear(v.x, 190.0f, "clamped frame applies progress 1");
		check(!t->exists, "clamped frame finishes");
	}

	// ---------------------------------------------------------------- 3
	// stop(true) completes on the next update; stop(false) cancels but still
	// fires onComplete (the Java elapsed < 0 branch).
	{
		Game::elapsed = 0.1f;
		Visual v(0, 0, 10, 10);
		auto t = spd::makeRef<PosTweener>(&v, PointF(100, 0), 1.0f);
		CountingListener listener;
		t->listener = &listener;

		t->stop(true);
		checkNear(t->elapsed, 1.0f, "stop(true) jumps to the interval");
		t->update();
		checkNear(v.x, 100.0f, "stop(true) applies the end value");
		checkEq(listener.calls, 1, "stop(true) completes");
		check(!t->exists, "stop(true) kills");

		Visual w(0, 0, 10, 10);
		auto u = spd::makeRef<PosTweener>(&w, PointF(100, 0), 1.0f);
		CountingListener cancelled;
		u->listener = &cancelled;
		u->stop(false);
		checkNear(u->elapsed, -1.0f, "stop(false) sets elapsed to -1");
		u->update();
		checkEq(cancelled.calls, 1, "cancel still fires onComplete (Java)");
		check(!u->exists, "cancel kills");
		checkNear(w.x, 0.0f, "cancel does not move the target");
	}

	// ---------------------------------------------------------------- 4
	// onComplete fires once when the tweener is driven through a Group:
	// after kill() the group no longer updates it.
	{
		Game::elapsed = 0.5f;
		Group group;
		Visual v(0, 0, 10, 10);
		auto t = spd::makeRef<PosTweener>(&v, PointF(100, 0), 1.0f);
		CountingListener listener;
		t->listener = &listener;
		group.add(t);
		check(t->parent == &group, "group owns the tweener");

		group.update();
		group.update();
		checkEq(listener.calls, 1, "group-driven completion");
		check(!t->exists, "killed");

		group.update();
		group.update();
		checkEq(listener.calls, 1, "onComplete does not fire again");
	}

	// ---------------------------------------------------------------- 5
	// Delayer: zero interval completes on the first update; a longer delay
	// counts down like any tweener.
	{
		Game::elapsed = 0.1f;
		auto d = spd::makeRef<Delayer>();
		CountingListener listener;
		d->listener = &listener;
		checkNear(d->interval, 0.0f, "default delayer interval 0");
		check(d->target == nullptr, "delayer has no target");
		d->update();
		checkEq(listener.calls, 1, "zero delay completes on first update");
		check(!d->exists, "zero delay kills");

		auto e = spd::makeRef<Delayer>(0.5f);
		CountingListener slow;
		e->listener = &slow;
		e->update();
		e->update();
		e->update();
		e->update();
		checkEq(slow.calls, 0, "delay not elapsed yet");
		e->update();
		checkEq(slow.calls, 1, "delay completed");
		check(!e->exists, "delay killed");
	}

	// ---------------------------------------------------------------- 6
	// AlphaTweener: linear fade both directions, exact endpoints.
	{
		Game::elapsed = 0.5f;
		Visual v(0, 0, 10, 10);
		v.alpha(1.0f);
		auto t = spd::makeRef<AlphaTweener>(&v, 0.0f, 1.0f);
		checkNear(t->start, 1.0f, "alpha start");
		checkNear(t->delta, -1.0f, "alpha delta");

		t->update();
		checkNear(v.alpha(), 0.5f, "alpha halfway down");
		t->update();
		checkNear(v.alpha(), 0.0f, "alpha final down");
		check(!t->exists, "alpha tweener kills");

		Game::elapsed = 1.0f;
		auto u = spd::makeRef<AlphaTweener>(&v, 1.0f, 2.0f);
		u->update();
		checkNear(v.alpha(), 0.5f, "alpha halfway up");
		u->update();
		checkNear(v.alpha(), 1.0f, "alpha final up");
	}

	// ---------------------------------------------------------------- 7
	// ScaleTweener: both axes interpolate independently, exact end.
	{
		Game::elapsed = 0.25f;
		Visual v(0, 0, 10, 10);
		v.scale.set(1, 1);
		auto t = spd::makeRef<ScaleTweener>(&v, PointF(3, 5), 1.0f);

		t->update();
		checkNear(v.scale.x, 1.5f, "scale x at 25%");
		checkNear(v.scale.y, 2.0f, "scale y at 25%");

		t->update();
		t->update();
		t->update();
		checkNear(v.scale.x, 3.0f, "scale x final");
		checkNear(v.scale.y, 5.0f, "scale y final");
	}

	// ---------------------------------------------------------------- 8
	// CameraScrollTweener: start snapshots the camera scroll at
	// construction, updateValues interpolates it toward `end`, and the
	// camera's scroll is exact at completion.
	{
		Game::width = 480;
		Game::height = 320;
		auto cam = Camera::createFullscreen(1.0f);
		cam->scroll.set(10, 20);

		Game::elapsed = 0.25f;
		auto t = spd::makeRef<CameraScrollTweener>(cam.get(), PointF(110, 220), 1.0f);
		check(t->camera == cam.get(), "camera tween holds the camera");
		check(t->target == cam.get(), "Tweener target is the camera gizmo");
		checkNear(t->start.x, 10.0f, "start snapshots scroll x");
		checkNear(t->start.y, 20.0f, "start snapshots scroll y");
		checkNear(t->end.x, 110.0f, "end x");
		checkNear(t->end.y, 220.0f, "end y");

		t->update();
		checkNear(cam->scroll.x, 35.0f, "scroll x at 25%");
		checkNear(cam->scroll.y, 70.0f, "scroll y at 25%");

		t->update();
		t->update();
		checkNear(cam->scroll.x, 85.0f, "scroll x at 75%");
		checkNear(cam->scroll.y, 170.0f, "scroll y at 75%");

		t->update();
		checkNear(cam->scroll.x, 110.0f, "scroll x exact at the end");
		checkNear(cam->scroll.y, 220.0f, "scroll y exact at the end");
		check(!t->exists, "camera tween kills itself");
		cam->destroy();
	}

	// ---------------------------------------------------------------- 9
	// The null-camera guard is port-only safety (Java would NPE on
	// camera.scroll): construction defaults start to (0,0) and update()
	// still completes without touching anything.
	{
		Game::elapsed = 0.5f;
		auto t = spd::makeRef<CameraScrollTweener>(nullptr, PointF(5, 5), 1.0f);
		check(t->camera == nullptr, "null camera is stored");
		checkNear(t->start.x, 0.0f, "null camera: start defaults to zero");
		t->update();
		t->update();
		check(!t->exists, "null camera: the tweener still completes");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("tweeners: all %d checks passed\n", g_checks);
	return 0;
}
