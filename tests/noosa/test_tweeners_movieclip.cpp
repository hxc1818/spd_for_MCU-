// Tests for the noosa Tweener family's CameraScrollTweener and MovieClip's
// animation state machine -- the parts test_tweeners.cpp and
// test_movieclip_film.cpp do not pin.
//
// WHAT THIS PINS
//  1. CameraScrollTweener snapshots the camera scroll at construction,
//     interpolates scroll = inter(start, end, progress) on every update, lands
//     exactly on the end point, and kills itself. stop(false) cancels without
//     moving the camera (Tweener's elapsed < 0 branch).
//  2. MovieClip's while-loop advances several frames in one update when
//     Game.elapsed spans more than one delay, wrapping to frame 0 for a looped
//     animation and clamping to the last frame for a finished one.
//  3. The listener fires exactly once per completed non-looped animation and
//     is not called again while the clip stays finished.
//  4. Listener reentrancy: a listener may play another animation (the clip
//     switches to it, Java's "play during update" path) or clear curAnim
//     (Java's null check returns early; the port must not touch it again).
//  5. play(same animation) after it finished restarts it, play(null) is a
//     no-op like Java's, and an empty-frames animation is guarded.
//  6. Animation::clone() round-trips the fps through Math.round(1/delay), so a
//     clone's delay equals the original's for non-integer fps, and the loop
//     flag and frames are kept.
//
// Headless: plain main, check() helpers, no Game, non-zero exit on failure.

#include <cstdio>
#include <vector>

#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/noosa/tweeners/CameraScrollTweener.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/RectF.h"

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Camera;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::MovieClip;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::TextureFilm;
using spd::game::com::watabou::noosa::tweeners::CameraScrollTweener;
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
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

bool rectEq(const RectF& a, const RectF& b) {
	return a.left == b.left && a.top == b.top && a.right == b.right &&
	       a.bottom == b.bottom;
}

// Exposes MovieClip's protected playback state so the frame machine can be
// observed directly instead of through pixels.
class ProbeClip : public MovieClip {
public:
	explicit ProbeClip(const spd::Ref<Texture>& tx) : MovieClip(tx) {}

	MovieClip::Animation* current() const { return curAnim.get(); }
	int currentFrame() const { return curFrame; }
	float timer() const { return frameTimer; }
	bool isFinished() const { return finished; }

	// Java's updateAnimation checks `curAnim == null` after the listener.
	void clearAnim() { curAnim = nullptr; }
};

// A listener that records the completion and can react like real game code:
// start another animation or drop the current one.
class ScriptedListener : public MovieClip::Listener {
public:
	enum class Mode { RECORD, PLAY_NEXT, CLEAR_ANIM };

	Mode mode = Mode::RECORD;
	int calls = 0;
	MovieClip::Animation* last = nullptr;
	ProbeClip* clip = nullptr;
	spd::Ref<MovieClip::Animation> next;

	void onComplete(MovieClip::Animation& anim) override {
		++calls;
		last = &anim;
		switch (mode) {
		case Mode::PLAY_NEXT:
			if (clip != nullptr && next) clip->play(next);
			break;
		case Mode::CLEAR_ANIM:
			if (clip != nullptr) clip->clearAnim();
			break;
		case Mode::RECORD:
			break;
		}
	}
};

}  // namespace

int main() {
	// ---------------------------------------------------------------- 1
	// CameraScrollTweener: snapshot, interpolation, exact end, cancel.
	{
		Game::elapsed = 0.5f;
		Camera cam(0, 0, 60, 40, 1.0f);
		cam.scroll.set(10, 20);

		auto t = spd::makeRef<CameraScrollTweener>(&cam, PointF(50, 80), 2.0f);
		check(t->target == static_cast<spd::game::com::watabou::noosa::Gizmo*>(&cam),
		      "target is the camera");
		check(t->camera == &cam, "camera field is the camera");
		checkNear(t->start.x, 10, "start x snapshots the scroll");
		checkNear(t->start.y, 20, "start y snapshots the scroll");
		checkNear(t->end.x, 50, "end x");
		checkNear(t->end.y, 80, "end y");

		t->update();  // elapsed 0.5, progress 0.25
		checkNear(cam.scroll.x, 20, "progress 1/4 x");
		checkNear(cam.scroll.y, 35, "progress 1/4 y");
		t->update();  // elapsed 1.0, progress 0.5
		checkNear(cam.scroll.x, 30, "progress 1/2 x");
		checkNear(cam.scroll.y, 50, "progress 1/2 y");
		t->update();  // elapsed 1.5, progress 0.75
		checkNear(cam.scroll.x, 40, "progress 3/4 x");
		checkNear(cam.scroll.y, 65, "progress 3/4 y");
		t->update();  // elapsed 2.0: exact end, kill
		checkNear(cam.scroll.x, 50, "final x is exact");
		checkNear(cam.scroll.y, 80, "final y is exact");
		check(!t->exists && !t->alive, "tweener kills itself at the end");
	}
	{
		// stop(false) cancels: the next update runs the elapsed < 0 branch and
		// never calls updateValues, so the camera does not move.
		Game::elapsed = 0.25f;
		Camera cam(0, 0, 20, 20, 1.0f);
		cam.scroll.set(5, 6);
		auto t = spd::makeRef<CameraScrollTweener>(&cam, PointF(100, 100), 1.0f);
		t->stop(false);
		t->update();
		checkNear(cam.scroll.x, 5, "cancel leaves x alone");
		checkNear(cam.scroll.y, 6, "cancel leaves y alone");
		check(!t->exists, "cancel kills");
	}
	{
		// PORT NOTE: Java stores the constructor's PointF references
		// (start = camera.scroll; end = pos), so later mutations would leak
		// into the tween. The port stores values; pin that choice.
		Camera cam(0, 0, 10, 10, 1.0f);
		cam.scroll.set(1, 2);
		PointF dst(3, 4);
		auto t = spd::makeRef<CameraScrollTweener>(&cam, dst, 1.0f);
		cam.scroll.set(100, 200);
		dst.set(999, 999);
		checkNear(t->start.x, 1, "start is a snapshot, not an alias");
		checkNear(t->start.y, 2, "start is a snapshot (y)");
		checkNear(t->end.x, 3, "end is a snapshot, not an alias");
		checkNear(t->end.y, 4, "end is a snapshot (y)");
	}
	{
		// Port-only guard: a null camera is tolerated (Java would NPE in the
		// constructor). updateValues must not dereference it.
		auto t = spd::makeRef<CameraScrollTweener>(nullptr, PointF(7, 8), 1.0f);
		check(t->camera == nullptr, "null camera kept null");
		check(t->start.isZero(), "null camera starts at the origin");
		Game::elapsed = 0.5f;
		t->update();
		check(t->exists, "null-camera tween still runs");
	}

	// Shared texture for the MovieClip sections: 8x4 texels sliced into a
	// 4x2 grid of 2x2 frames (ids 0..7).
	auto bmp = spd::makeRef<Bitmap>(8, 4, 0xFF000000u);
	auto tex = spd::makeRef<Texture>(bmp);
	TextureFilm film(tex, 2, 2);
	check(film.get(7) != nullptr, "film has 8 frames");

	ProbeClip clip(tex);

	// ---------------------------------------------------------------- 2
	// One update spanning several delays.
	{
		MovieClip::Animation anim(10, false);  // delay 0.1
		anim.setFrames(film, {0, 3, 5});
		auto animRef = spd::makeRef<MovieClip::Animation>(anim);

		ScriptedListener listener;
		clip.listener = &listener;
		clip.play(animRef);

		Game::elapsed = 0.35f;  // 3 advances: 2 -> last frame, then finish
		clip.update();
		checkEq(clip.currentFrame(), 2, "multi-delay update lands on the last frame");
		checkNear(clip.timer(), 0.0f, "a finished animation zeroes the timer");
		check(clip.isFinished(), "non-looped animation is finished");
		checkEq(listener.calls, 1, "listener fired once");
		check(listener.last == animRef.get(), "listener received the animation");
		check(rectEq(clip.frame(), *film.get(5)), "frame applied is the last one");

		// Finished: further updates are no-ops (Java's !finished gate).
		Game::elapsed = 1.0f;
		clip.update();
		checkEq(listener.calls, 1, "listener does not fire again while finished");
		checkEq(clip.currentFrame(), 2, "frame stays on the last one");

		// A looped animation wraps in the same update and keeps a remainder.
		MovieClip::Animation loopAnim(10, true);
		loopAnim.setFrames(film, {0, 1, 2});
		auto loopRef = spd::makeRef<MovieClip::Animation>(loopAnim);
		clip.play(loopRef);
		Game::elapsed = 0.35f;  // 3 advances: 0 -> 1 -> 2 -> wrap to 0
		clip.update();
		checkEq(clip.currentFrame(), 0, "looped animation wraps to frame 0");
		check(clip.timer() > 0.0f && clip.timer() < 0.1f,
		      "wrap keeps the leftover time");
		Game::elapsed = 0.06f;  // remainder + 0.06 crosses one delay
		clip.update();
		checkEq(clip.currentFrame(), 1, "the remainder is carried into the next update");
	}

	// ---------------------------------------------------------------- 4
	// Listener reentrancy.
	{
		MovieClip::Animation first(10, true);
		first.setFrames(film, {0});
		auto firstRef = spd::makeRef<MovieClip::Animation>(first);

		MovieClip::Animation next(10, true);
		next.setFrames(film, {4});
		auto nextRef = spd::makeRef<MovieClip::Animation>(next);

		ScriptedListener listener;
		listener.mode = ScriptedListener::Mode::PLAY_NEXT;
		listener.clip = &clip;
		listener.next = nextRef;
		clip.listener = &listener;
		clip.play(firstRef);

		Game::elapsed = 0.11f;
		clip.update();
		checkEq(listener.calls, 1, "listener ran");
		check(clip.current() == nextRef.get(), "listener switched the animation");
		check(rectEq(clip.frame(), *film.get(4)), "the new animation's frame 0 applied");
		check(!clip.isFinished(), "the new animation starts unfinished");
	}
	{
		// A listener that drops curAnim: Java returns from updateAnimation and
		// never touches the reference again.
		MovieClip::Animation anim(10, true);
		anim.setFrames(film, {2});
		auto animRef = spd::makeRef<MovieClip::Animation>(anim);

		ScriptedListener listener;
		listener.mode = ScriptedListener::Mode::CLEAR_ANIM;
		listener.clip = &clip;
		clip.listener = &listener;
		clip.play(animRef);

		Game::elapsed = 0.11f;
		clip.update();
		check(clip.current() == nullptr, "listener cleared the animation");
		check(!clip.looping(), "no animation means not looping");
		Game::elapsed = 1.0f;
		clip.update();  // must not crash on the null animation
		check(clip.current() == nullptr, "cleared animation stays cleared");
	}

	// ---------------------------------------------------------------- 5
	// Replay after finish, play(null), empty frames.
	{
		MovieClip::Animation anim(10, false);
		anim.setFrames(film, {0, 1});
		auto animRef = spd::makeRef<MovieClip::Animation>(anim);

		ScriptedListener listener;
		clip.listener = &listener;
		clip.play(animRef);
		Game::elapsed = 1.0f;
		clip.update();
		check(clip.isFinished(), "animation finished");
		checkEq(listener.calls, 1, "first completion");

		// Same animation again, no force: Java's gate is
		// (curAnim == anim) && (looped || !finished), so a finished
		// non-looped animation restarts.
		clip.play(animRef);
		checkEq(clip.currentFrame(), 0, "replay restarts at frame 0");
		check(!clip.isFinished(), "replay clears finished");
		check(rectEq(clip.frame(), *film.get(0)), "replay applies frame 0");

		clip.update();
		checkEq(listener.calls, 2, "the replayed animation completes again");

		clip.play(spd::Ref<MovieClip::Animation>());
		check(clip.current() == nullptr, "play(null) clears the animation");
		check(!clip.looping(), "play(null) is not looping");
		Game::elapsed = 0.5f;
		clip.update();  // no-op
		check(clip.current() == nullptr, "null animation stays null");

		// Empty frames: Java would throw at frames[0]; the port's play guard
		// skips the frame lookup and updateAnimation terminates.
		MovieClip::Animation empty(10, true);
		empty.setFrames(std::vector<RectF>());
		auto emptyRef = spd::makeRef<MovieClip::Animation>(empty);
		clip.play(emptyRef);
		Game::elapsed = 0.5f;
		clip.update();
		check(clip.current() == emptyRef.get(), "empty animation still plays");
	}

	// ---------------------------------------------------------------- 6
	// Animation::clone round-trips the fps.
	{
		MovieClip::Animation a(60, true);
		a.setFrames(film, {0, 1});
		MovieClip::Animation c = a.clone();
		checkNear(c.delay, a.delay, "fps 60 clone keeps the delay");
		check(c.looped, "clone keeps looped");
		checkEq(static_cast<int>(c.frames.size()), 2, "clone keeps the frame count");
		check(rectEq(c.frames[1], a.frames[1]), "clone copies the frame rects");

		MovieClip::Animation b(3, false);
		MovieClip::Animation d = b.clone();
		checkNear(d.delay, b.delay, "fps 3 clone keeps the delay");
		check(!d.looped, "clone keeps a non-looped flag");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("tweeners movieclip: all %d checks passed\n", g_checks);
	return 0;
}
