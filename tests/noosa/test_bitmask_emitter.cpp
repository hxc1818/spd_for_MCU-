// Tests for BitmaskEmitter.
//
// WHAT THIS PINS
//  1. Only texels with a non-zero ALPHA byte are accepted. The fixture has an
//     opaque black texel (0xFF000000) and a transparent blue one (0x000000FF):
//     a port that kept Java's literal low-byte mask would pick the blue texel,
//     so the check discriminates the RGBA8888 -> ARGB32 channel change.
//  2. The image's UV frame offsets the sampled region (frame.left/top) and a
//     frame smaller than the texture limits the spawn area.
//  3. Emitted coordinates are target.x/y plus the texel position times the
//     target's scale.
//  4. Spawns are deterministic for a fixed seed, and the inherited quantity /
//     on handling still works through the overridden emit().
//
// The texture is a real ARGB Bitmap wrapped in the port's Texture, exactly the
// data BitmaskEmitter samples.

#include <cstdio>
#include <utility>
#include <vector>

#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/particles/BitmaskEmitter.h"
#include "game/com/watabou/utils/Random.h"

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::particles::BitmaskEmitter;
using spd::game::com::watabou::noosa::particles::Emitter;
using spd::game::com::watabou::utils::Random;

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

bool inRange(float v, float lo, float hi) {
	return v >= lo && v < hi;
}

struct Spawn {
	int index;
	float x;
	float y;
};

class RecordingFactory : public Emitter::Factory {
public:
	std::vector<Spawn> spawns;

	void emit(Emitter& emitter, int index, float px, float py) override {
		(void)emitter;
		Spawn s;
		s.index = index;
		s.x = px;
		s.y = py;
		spawns.push_back(s);
	}

	bool lightMode() const override { return false; }
};

// Builds an ARGB texture with the given texels painted opaque black.
spd::Ref<Texture> maskTexture(
    int texW, int texH,
    const std::vector<std::pair<int, int>>& opaque) {
	auto bitmap = spd::makeRef<Bitmap>(texW, texH, 0);
	for (const auto& texel : opaque) {
		bitmap->set(texel.first, texel.second, 0xFF000000);
	}
	return spd::makeRef<Texture>(bitmap);
}

}  // namespace

int main() {
	Game::elapsed = 0.1f;

	// ---------------------------------------------------------------- 1
	{
		// 4x2: opaque black at (0,0), transparent BLUE at (1,0), the rest 0.
		// Java's `& 0x000000FF` would accept the blue texel (alpha is the low
		// byte in RGBA8888); the port's ARGB bitmap must reject it and accept
		// the opaque black one instead.
		auto bitmap = spd::makeRef<Bitmap>(4, 2, 0);
		bitmap->set(0, 0, 0xFF000000);
		bitmap->set(1, 0, 0x000000FF);
		auto texture = spd::makeRef<Texture>(bitmap);

		Image image(texture);
		RecordingFactory f;
		BitmaskEmitter e(&image);

		Random::pushGenerator(31);
		e.burst(&f, 16);
		e.update();
		Random::popGenerator();

		checkEq(static_cast<int>(f.spawns.size()), 16,
		        "the inherited quantity handling still works");
		for (const Spawn& s : f.spawns) {
			check(inRange(s.x, 0, 1), "alpha test picks the opaque black texel (x)");
			check(inRange(s.y, 0, 1), "alpha test picks the opaque black texel (y)");
		}
	}

	// ---------------------------------------------------------------- 2
	{
		// 4x3 with a single opaque texel at (2,1): the rejection loop must only
		// accept that cell, and scale maps it to a wider window.
		auto texture = maskTexture(4, 3, {{2, 1}});
		Image image(texture);
		image.x = 10;
		image.y = 20;
		image.scale.set(2, 3);

		RecordingFactory f;
		BitmaskEmitter e(&image);

		Random::pushGenerator(5);
		e.burst(&f, 8);
		e.update();
		Random::popGenerator();

		checkEq(static_cast<int>(f.spawns.size()), 8, "eight masked spawns");
		for (const Spawn& s : f.spawns) {
			check(inRange(s.x, 14, 16), "texel x 2 scaled by 2, offset by target.x");
			check(inRange(s.y, 23, 26), "texel y 1 scaled by 3, offset by target.y");
		}
	}

	// ---------------------------------------------------------------- 3
	{
		// 4x4, opaque only at (3,2), and a 2x2 frame starting at (2,1):
		// ofsX = 0.5 * 4 = 2, ofsY = 0.25 * 4 = 1, so the accepted relative
		// texel is x in [1,2), y in [1,2).
		auto texture = maskTexture(4, 4, {{3, 2}});
		Image image(texture);
		image.x = 5;
		image.y = 7;
		image.frame(2, 1, 2, 2);

		RecordingFactory f;
		BitmaskEmitter e(&image);

		Random::pushGenerator(77);
		e.burst(&f, 8);
		e.update();
		Random::popGenerator();

		checkEq(static_cast<int>(f.spawns.size()), 8, "eight frame spawns");
		for (const Spawn& s : f.spawns) {
			check(inRange(s.x, 6, 7), "frame.left offsets the sampled region (x)");
			check(inRange(s.y, 8, 9), "frame.top offsets the sampled region (y)");
		}
	}

	// ------------------------------------------------------- determinism
	{
		auto texture = maskTexture(3, 3, {{0, 0}, {2, 2}});

		std::vector<Spawn> first;
		std::vector<Spawn> second;

		for (int run = 0; run < 2; run++) {
			Image image(texture);
			RecordingFactory f;
			BitmaskEmitter e(&image);

			Random::pushGenerator(909);
			e.burst(&f, 6);
			e.update();
			Random::popGenerator();

			if (run == 0) first = f.spawns; else second = f.spawns;
		}

		checkEq(static_cast<int>(first.size()), 6, "six deterministic spawns");
		bool same = first.size() == second.size();
		for (size_t i = 0; same && i < first.size(); i++) {
			same = first[i].index == second[i].index &&
			       first[i].x == second[i].x &&
			       first[i].y == second[i].y;
		}
		check(same, "same seed produces the same masked spawns");
	}

	Game::elapsed = 0.0f;

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("bitmask emitter: all %d checks passed\n", g_checks);
	return 0;
}
