// Tests for the SPD sprites N-Z batch (wave 35B): RatSprite, SlimeSprite,
// SnakeSprite, SwarmSprite, ThiefSprite, WraithSprite, SheepSprite,
// ShieldedSprite and RotLasherSprite.
//
// WHAT THIS PINS
//  1. Each sprite's idle/run/attack/die animation keeps Java's exact fps
//     (delay = 1/fps), loop flag and frame-id sequence.
//  2. The frame geometry is Java's: every frame is a cell of the sprite's
//     TextureFilm (width * texWidth == Java frame width).
//  3. The constructor's play()/idle() entry point is the idle animation.
//  4. The sprites that override blood() keep Java's ARGB constant.
//
// The animation fields are protected on CharSprite (Java has them on the
// sprite), so a thin Probe subclass exposes them without changing the port.

#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RotLasherSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SheepSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ShieldedSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SlimeSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SnakeSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SwarmSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ThiefSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WraithSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/RectF.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::RatSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::RotLasherSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::SheepSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::ShieldedSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::SlimeSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::SnakeSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::SwarmSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::ThiefSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::WraithSprite;
using spd::game::com::watabou::noosa::MovieClip;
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

bool near(float a, float b) {
	const float d = a - b;
	return (d < 0.0f ? -d : d) <= 1e-4f;
}

bool sameRect(const RectF& a, const RectF& b) {
	return near(a.left, b.left) && near(a.top, b.top) &&
	       near(a.right, b.right) && near(a.bottom, b.bottom);
}

// Exposes the protected animation slots of a concrete sprite.
template <class S>
class Probe : public S {
public:
	Probe() : S() {}
	spd::Ref<MovieClip::Animation> idleAnim() { return this->idle_; }
	spd::Ref<MovieClip::Animation> runAnim() { return this->run_; }
	spd::Ref<MovieClip::Animation> attackAnim() { return this->attack_; }
	spd::Ref<MovieClip::Animation> dieAnim() { return this->die_; }
	spd::Ref<MovieClip::Animation> currentAnim() { return this->curAnim; }
};

// Java: new TextureFilm( texture, fw, fh ) with the headless placeholder sheet.
TextureFilm filmFor(int fw, int fh) {
	return spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
	    headless::film(fw, fh);
}

void expectAnim(const spd::Ref<MovieClip::Animation>& anim, int fps,
                bool looped, std::initializer_list<int> ids,
                const TextureFilm& film, int fw, int fh, const char* label) {
	check(anim != nullptr, label);
	if (anim == nullptr) {
		return;
	}
	check(anim->looped == looped, label);
	// Java: delay = 1f / fps; fps 0 gives +infinity (an always-visible frame).
	if (fps == 0) {
		check(std::isinf(anim->delay), label);
	} else {
		check(near(anim->delay, 1.0f / static_cast<float>(fps)), label);
	}
	check(anim->frames.size() == ids.size(), label);
	if (anim->frames.size() != ids.size()) {
		return;
	}
	std::size_t i = 0;
	bool all = true;
	for (int id : ids) {
		const RectF* want = film.get(id);
		all = all && want != nullptr && sameRect(anim->frames[i], *want);
		++i;
	}
	check(all, label);
	// Geometry: the normalised cell times the film width is Java's pixel size.
	check(near(anim->frames[0].width() * static_cast<float>(film.texWidth()),
	           static_cast<float>(fw)),
	      label);
	check(near(anim->frames[0].height() * static_cast<float>(film.texHeight()),
	           static_cast<float>(fh)),
	      label);
}

// One sprite's whole animation table.
struct Expect {
	int fw;
	int fh;
	int idleFps;
	int runFps;
	int attackFps;
	int dieFps;
	std::initializer_list<int> idle;
	std::initializer_list<int> run;
	std::initializer_list<int> attack;
	std::initializer_list<int> die;
};

template <class S>
void checkSprite(const Expect& e, const char* name) {
	Probe<S> sprite;
	const TextureFilm film = filmFor(e.fw, e.fh);
	expectAnim(sprite.idleAnim(), e.idleFps, true, e.idle, film, e.fw, e.fh, name);
	expectAnim(sprite.runAnim(), e.runFps, true, e.run, film, e.fw, e.fh, name);
	expectAnim(sprite.attackAnim(), e.attackFps, false, e.attack, film, e.fw,
	           e.fh, name);
	expectAnim(sprite.dieAnim(), e.dieFps, false, e.die, film, e.fw, e.fh, name);
	check(sprite.currentAnim() == sprite.idleAnim(), name);
}

}  // namespace

int main() {
	// RatSprite.java: 16x15, idle 2, run 10, attack 15, die 10.
	checkSprite<RatSprite>({16, 15, 2, 10, 15, 10,
	                        {0, 0, 0, 1}, {6, 7, 8, 9, 10},
	                        {2, 3, 4, 5, 0}, {11, 12, 13, 14}},
	                       "RatSprite");

	// SlimeSprite.java: 14x12, idle 3, run 10, attack 15, die 10 + blood.
	checkSprite<SlimeSprite>({14, 12, 3, 10, 15, 10,
	                          {0, 1, 1, 0}, {0, 2, 3, 3, 2, 0},
	                          {2, 3, 4, 6, 5}, {0, 5, 6, 7}},
	                         "SlimeSprite");
	{
		Probe<SlimeSprite> s;
		check(static_cast<unsigned>(s.blood()) == 0xFF88CC44u,
		      "SlimeSprite blood");
	}

	// SnakeSprite.java: 12x11, idle 10, run 8, attack 15, die 10.
	checkSprite<SnakeSprite>({12, 11, 10, 8, 15, 10,
	                          {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	                           1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 3, 2, 1, 1},
	                          {4, 5, 6, 7}, {8, 9, 10, 9, 0}, {11, 12, 13}},
	                         "SnakeSprite");

	// SwarmSprite.java: 16x16, idle 15, run 15, attack 20, die 15 + blood.
	checkSprite<SwarmSprite>({16, 16, 15, 15, 20, 15,
	                          {0, 1, 2, 3, 4, 5}, {0, 1, 2, 3, 4, 5},
	                          {6, 7, 8, 9}, {10, 11, 12, 13, 14}},
	                         "SwarmSprite");
	{
		Probe<SwarmSprite> s;
		check(static_cast<unsigned>(s.blood()) == 0xFF8BA077u,
		      "SwarmSprite blood");
	}

	// ThiefSprite.java: 12x13, idle 1, run 15, die 10, attack 12; enters idle().
	checkSprite<ThiefSprite>({12, 13, 1, 15, 12, 10,
	                          {0, 0, 0, 1, 0, 0, 0, 0, 1}, {0, 0, 2, 3, 3, 4},
	                          {10, 11, 12, 0}, {5, 6, 7, 8, 9}},
	                         "ThiefSprite");

	// WraithSprite.java: 14x15, idle 5, run 10, attack 10, die 8 + blood.
	checkSprite<WraithSprite>({14, 15, 5, 10, 10, 8,
	                          {0, 1}, {0, 1}, {0, 2, 3}, {0, 4, 5, 6, 7}},
	                         "WraithSprite");
	{
		Probe<WraithSprite> s;
		check(static_cast<unsigned>(s.blood()) == 0x88000000u,
		      "WraithSprite blood");
	}

	// SheepSprite.java: 16x15, idle 8; run/attack are idle clones; die 20 {0}.
	{
		Probe<SheepSprite> s;
		const TextureFilm film = filmFor(16, 15);
		expectAnim(s.idleAnim(), 8, true,
		           {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 0}, film, 16, 15,
		           "SheepSprite idle");
		// Java: run = idle.clone(); attack = idle.clone().
		check(s.runAnim() != s.idleAnim() &&
		          s.runAnim()->frames.size() == s.idleAnim()->frames.size() &&
		          near(s.runAnim()->delay, s.idleAnim()->delay) &&
		          s.runAnim()->looped == s.idleAnim()->looped,
		      "SheepSprite run is an idle clone");
		check(s.attackAnim() != s.idleAnim() &&
		          s.attackAnim()->frames.size() ==
		              s.idleAnim()->frames.size() &&
		          near(s.attackAnim()->delay, s.idleAnim()->delay) &&
		          s.attackAnim()->looped == s.idleAnim()->looped,
		      "SheepSprite attack is an idle clone");
		expectAnim(s.dieAnim(), 20, false, {0}, film, 16, 15, "SheepSprite die");
		check(s.currentAnim() == s.idleAnim(), "SheepSprite plays idle");
	}

	// ShieldedSprite.java: 12x16, idle 2, run 12, attack 12, die 12.
	checkSprite<ShieldedSprite>({12, 16, 2, 12, 12, 12,
	                            {21, 21, 21, 22, 21, 21, 22, 22},
	                            {25, 26, 27, 28}, {23, 24}, {29, 30, 31}},
	                           "ShieldedSprite");

	// RotLasherSprite.java: 12x16, idle/run fps 0 (single frame), attack 24,
	// die 12 + blood.
	checkSprite<RotLasherSprite>({12, 16, 0, 0, 24, 12,
	                             {0}, {0}, {0, 1, 2, 2, 1}, {3, 4, 5, 6}},
	                            "RotLasherSprite");
	{
		Probe<RotLasherSprite> s;
		check(static_cast<unsigned>(s.blood()) == 0xFF88CC44u,
		      "RotLasherSprite blood");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave35_sprites_b: all %d checks passed\n", g_checks);
	return 0;
}
