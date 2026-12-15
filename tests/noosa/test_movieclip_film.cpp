// Tests for MovieClip's TextureFilm frame builder (the second Java
// Animation.frames overload) and playback of the resulting animation.
//
// WHAT THIS PINS
//  1. setFrames( film, ids ) stores film.get(id) for every id, in order, and
//     keeps the fps-derived delay and loop flag.
//  2. The existing explicit-RectF builder and clone() still behave.
//  3. play() shows frame 0; update() advances only once Game.elapsed pushes
//     frameTimer past the delay (Java's strict `>`), and a finished non-looped
//     animation stops on its last frame.
//  4. Playing the same animation again while it runs is a no-op; force
//     restarts it.
//  5. A looped animation wraps back to frame 0; paused stops advancing.

#include <cstdio>
#include <vector>

#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/RectF.h"

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::MovieClip;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::TextureFilm;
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
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

bool rectEq(const RectF& a, const RectF& b) {
	return a.left == b.left && a.top == b.top && a.right == b.right &&
	       a.bottom == b.bottom;
}

}  // namespace

int main() {
	auto bmp = spd::makeRef<Bitmap>(70, 14, 0xFF000000u);
	auto tex = spd::makeRef<Texture>(bmp);
	TextureFilm film(tex, 7, 7);  // 10 columns x 2 rows

	// ------------------------------------------- 1: the film overload
	MovieClip::Animation anim(10, false);
	anim.setFrames(film, {0, 3, 5});

	checkEq(static_cast<int>(anim.frames.size()), 3, "three film frames");
	checkNear(anim.delay, 0.1f, "delay = 1 / fps");
	check(!anim.looped, "the loop flag is kept");
	check(rectEq(anim.frames[0], *film.get(0)), "frame 0 = film.get(0)");
	check(rectEq(anim.frames[1], *film.get(3)), "frame 1 = film.get(3)");
	check(rectEq(anim.frames[2], *film.get(5)), "frame 2 = film.get(5)");

	// ---------------------------------------- 2: the existing builder
	{
		MovieClip::Animation explicitAnim(20, true);
		std::vector<RectF> rects;
		rects.push_back(RectF(0, 0, 0.5f, 0.5f));
		rects.push_back(RectF(0.5f, 0.5f, 1, 1));
		explicitAnim.setFrames(rects);
		checkEq(static_cast<int>(explicitAnim.frames.size()), 2,
		        "explicit frames still work");
		check(rectEq(explicitAnim.frames[1], rects[1]),
		      "explicit frames keep their values");

		MovieClip::Animation clone = anim.clone();
		checkNear(clone.delay, anim.delay, "clone keeps the delay");
		check(clone.looped == anim.looped, "clone keeps the loop flag");
		checkEq(static_cast<int>(clone.frames.size()), 3,
		        "clone keeps the frames");
		check(rectEq(clone.frames[2], anim.frames[2]),
		      "clone copies the frame rects");
	}

	// --------------------------------------------- 3: playback
	MovieClip clip(tex);
	auto animRef = spd::makeRef<MovieClip::Animation>(anim);
	clip.play(animRef);
	check(rectEq(clip.frame(), *film.get(0)), "play shows frame 0");

	Game::elapsed = 0.05f;
	clip.update();
	check(rectEq(clip.frame(), *film.get(0)), "no advance before the delay");

	clip.play(animRef);  // same running animation: ignored
	check(rectEq(clip.frame(), *film.get(0)), "replay while running is a no-op");

	Game::elapsed = 0.06f;
	clip.update();
	check(rectEq(clip.frame(), *film.get(3)), "advanced to frame 1");

	Game::elapsed = 0.2f;
	clip.update();
	check(rectEq(clip.frame(), *film.get(5)), "advanced to the last frame");
	check(!clip.looping(), "a finished non-looped animation is not looping");

	clip.play(animRef, true);
	check(rectEq(clip.frame(), *film.get(0)), "force restarts at frame 0");

	// --------------------------------------------- 4: looping
	MovieClip::Animation loopAnim(10, true);
	loopAnim.setFrames(film, {1, 2});
	auto loopRef = spd::makeRef<MovieClip::Animation>(loopAnim);

	clip.play(loopRef);
	check(rectEq(clip.frame(), *film.get(1)), "loop starts at its frame 0");
	check(clip.looping(), "looping() reports the looped animation");

	Game::elapsed = 0.11f;
	clip.update();
	check(rectEq(clip.frame(), *film.get(2)), "loop advanced");

	Game::elapsed = 0.1f;
	clip.update();
	check(rectEq(clip.frame(), *film.get(1)), "loop wraps to the first frame");

	// --------------------------------------------- 5: paused
	clip.paused = true;
	Game::elapsed = 1.0f;
	clip.update();
	check(rectEq(clip.frame(), *film.get(1)), "paused does not advance");
	clip.paused = false;

	Game::elapsed = 0.0f;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("movieclip film: all %d checks passed\n", g_checks);
	return 0;
}
