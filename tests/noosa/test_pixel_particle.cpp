// Tests for PseudoPixel and PixelParticle.
//
// WHAT THIS PINS
//  1. PseudoPixel is a 1x1 solid texture whose size() drives scale, and the
//     colour constructor routes through Visual's colour fields.
//  2. reset() revives a particle and stores position, colour, size and
//     lifespan (left == lifespan).
//  3. update() counts the lifespan down by Game.elapsed and kills at <= 0.
//  4. The Shrinking variant scales size with the remaining life fraction.
//  5. reset() revives a particle that already died.

#include <cstdio>

#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/PseudoPixel.h"
#include "game/com/watabou/noosa/particles/PixelParticle.h"

using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::PseudoPixel;
using spd::game::com::watabou::noosa::particles::PixelParticle;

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
	if (diff > 1e-5f || diff < -1e-5f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

// Exposes PixelParticle's protected state to the tests without changing it.
class ProbeParticle : public PixelParticle {
public:
	float leftForTest() const { return left; }
	float lifespanForTest() const { return lifespan; }
	float sizeForTest() const { return size_; }
};

class ProbeShrinking : public PixelParticle::Shrinking {
public:
	float leftForTest() const { return left; }
};

}  // namespace

int main() {
	// ---------------------------------------------------------------- 1
	{
		PseudoPixel p(10, 20, 0xFF0000);
		checkNear(p.x, 10, "pseudo pixel x");
		checkNear(p.y, 20, "pseudo pixel y");
		checkNear(p.width, 1, "1x1 texture width");
		checkNear(p.height, 1, "1x1 texture height");
		checkNear(p.ra, 1.0f, "red channel");
		checkNear(p.ga, 0.0f, "green channel");
		checkNear(p.ba, 0.0f, "blue channel");

		p.size(3, 4);
		checkNear(p.scale.x, 3, "size(w,h): scale x");
		checkNear(p.scale.y, 4, "size(w,h): scale y");
		p.size(5);
		checkNear(p.scale.x, 5, "size(v): scale x");
		checkNear(p.scale.y, 5, "size(v): scale y");
	}

	// ---------------------------------------------------------------- 2/3
	{
		Game::elapsed = 0.25f;
		ProbeParticle p;
		checkNear(p.origin.x, 0.5f, "particle origin centred x");
		checkNear(p.origin.y, 0.5f, "particle origin centred y");

		p.reset(10, 20, 0x00FF00, 4, 1.0f);
		check(p.exists && p.alive, "reset revives");
		checkNear(p.x, 10, "reset x");
		checkNear(p.y, 20, "reset y");
		checkNear(p.scale.x, 4, "reset size");
		checkNear(p.ga, 1.0f, "reset colour");
		checkNear(p.lifespanForTest(), 1.0f, "lifespan stored");
		checkNear(p.leftForTest(), 1.0f, "left starts at lifespan");

		p.update();
		checkNear(p.leftForTest(), 0.75f, "left counts down");
		check(p.exists, "alive at 0.75");

		p.update();
		p.update();
		checkNear(p.leftForTest(), 0.25f, "left 0.25");
		check(p.exists, "alive at 0.25");

		p.update();
		checkNear(p.leftForTest(), 0.0f, "left 0");
		check(!p.exists && !p.alive, "killed at end of life");

		p.reset(0, 0, 0xFFFFFF, 2, 0.5f);
		check(p.exists && p.alive, "reset revives a dead particle");
		checkNear(p.leftForTest(), 0.5f, "left reset");
		checkNear(p.scale.x, 2, "size reset");
	}

	// ---------------------------------------------------------------- 4
	{
		Game::elapsed = 0.25f;
		ProbeShrinking s;
		s.reset(0, 0, 0xFFFFFF, 4, 1.0f);

		s.update();
		checkNear(s.scale.x, 3.0f, "shrink at 75% life");
		checkNear(s.scale.y, 3.0f, "shrink both axes");
		checkNear(s.leftForTest(), 0.75f, "shrinking left 0.75");

		s.update();
		checkNear(s.scale.x, 2.0f, "shrink at 50% life");
		s.update();
		checkNear(s.scale.x, 1.0f, "shrink at 25% life");

		s.update();
		check(!s.exists, "shrinking kills at end of life");
		checkNear(s.scale.x, 0.0f, "shrink to zero");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("pixel particle: all %d checks passed\n", g_checks);
	return 0;
}
