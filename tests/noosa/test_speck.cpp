// Tests for effects::Speck (the core particle type).
//
// WHAT THIS PINS
//  1. The static film is lazy: null before the first Speck, then a 7x7 grid of
//     the injected texture, built exactly once.
//  2. Every TYPE_* constant keeps its Java value (they double as film ids and
//     are saved in bundles, so a typo is a data bug).
//  3. reset() maps ids to frames like Java: the special ids reuse LIGHT, STAR,
//     BONE, STEAM or SCREAM; everything else uses its own frame. width/height
//     become the 7x7 film cell and the position is offset by origin.
//  4. factory(id) is cached per id: the same pointer comes back, different ids
//     differ, and the lightMode of the FIRST registration wins.
//  5. A factory emitted through an Emitter spawns a 7x7 Speck with the right
//     frame, and a dead Speck is recycled (same object, revived) instead of
//     allocating a new one.
//  6. image() resets motion/scale and makes the particle immortal (left is
//     infinity), while a normal particle's alpha follows the lifespan curve.
//  7. Colour lerp sanity: ColorMath endpoints and the CORROSION update, which
//     hardlights from grey toward orange as p grows.

#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/ColorMath.h"
#include "game/com/watabou/utils/RectF.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::Speck;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::TextureFilm;
using spd::game::com::watabou::noosa::particles::Emitter;
using spd::game::com::watabou::utils::ColorMath;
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

// Spawns one particle of `type` through a fresh Emitter and pins its size,
// frame and existence.
void checkFactoryFrame(int type, int frameId, const TextureFilm& film,
                       const char* what) {
	Emitter emitter;
	emitter.burst(Speck::factory(type), 1);
	emitter.update();

	checkEq(emitter.length, 1, what);
	if (emitter.length < 1) return;

	Speck* particle = static_cast<Speck*>(emitter.get(0).get());
	check(particle != nullptr, what);
	if (particle == nullptr) return;

	checkNear(particle->width, 7.0f, what);
	checkNear(particle->height, 7.0f, what);
	check(rectEq(particle->frame(), *film.get(frameId)), what);
	check(particle->exists, what);
}

}  // namespace

int main() {
	// ---------------------------------------------------------- 1: film
	check(Speck::film() == nullptr, "film is null before the first Speck");

	auto bmp = spd::makeRef<Bitmap>(70, 14, 0xFF000000u);
	auto tex = spd::makeRef<Texture>(bmp);

	Speck speck(tex);
	check(Speck::film() != nullptr, "the first Speck builds the film");
	const TextureFilm& film = *Speck::film();

	checkEq(film.texWidth(), 70, "film keeps the texture width");
	checkEq(film.texHeight(), 14, "film keeps the texture height");
	checkNear(film.width(0), 7.0f / 70.0f, "frame width is 7 texels");
	checkNear(film.height(0), 7.0f / 14.0f, "frame height is 7 texels");

	checkNear(speck.origin.x, 3.5f, "origin x = SIZE / 2");
	checkNear(speck.origin.y, 3.5f, "origin y = SIZE / 2");

	{
		const TextureFilm* built = Speck::film();
		Speck second(tex);
		check(Speck::film() == built, "a second Speck does not rebuild the film");
	}

	// ------------------------------------------------------ 2: constants
	{
		struct IdCheck {
			int id;
			int want;
			const char* name;
		};
		const IdCheck ids[] = {
		    {Speck::HEALING, 0, "HEALING"},       {Speck::STAR, 1, "STAR"},
		    {Speck::LIGHT, 2, "LIGHT"},           {Speck::QUESTION, 3, "QUESTION"},
		    {Speck::UP, 4, "UP"},                 {Speck::SCREAM, 5, "SCREAM"},
		    {Speck::BONE, 6, "BONE"},             {Speck::WOOL, 7, "WOOL"},
		    {Speck::ROCK, 8, "ROCK"},             {Speck::NOTE, 9, "NOTE"},
		    {Speck::CHANGE, 10, "CHANGE"},        {Speck::HEART, 11, "HEART"},
		    {Speck::BUBBLE, 12, "BUBBLE"},        {Speck::STEAM, 13, "STEAM"},
		    {Speck::COIN, 14, "COIN"},            {Speck::DOWN, 15, "DOWN"},
		    {Speck::DISCOVER, 101, "DISCOVER"},   {Speck::EVOKE, 102, "EVOKE"},
		    {Speck::MASK, 103, "MASK"},           {Speck::CROWN, 104, "CROWN"},
		    {Speck::RATTLE, 105, "RATTLE"},       {Speck::JET, 106, "JET"},
		    {Speck::TOXIC, 107, "TOXIC"},         {Speck::CORROSION, 108, "CORROSION"},
		    {Speck::PARALYSIS, 109, "PARALYSIS"}, {Speck::DUST, 110, "DUST"},
		    {Speck::STENCH, 111, "STENCH"},       {Speck::FORGE, 112, "FORGE"},
		    {Speck::CONFUSION, 113, "CONFUSION"}, {Speck::RED_LIGHT, 114, "RED_LIGHT"},
		    {Speck::CALM, 115, "CALM"},           {Speck::SMOKE, 116, "SMOKE"},
		    {Speck::STORM, 117, "STORM"},         {Speck::INFERNO, 118, "INFERNO"},
		    {Speck::BLIZZARD, 119, "BLIZZARD"},   {Speck::YELLOW_LIGHT, 120, "YELLOW_LIGHT"},
		    {Speck::BLUE_LIGHT, 121, "BLUE_LIGHT"},
		};
		for (const IdCheck& c : ids) {
			checkEq(c.id, c.want, c.name);
		}
	}

	// ---------------------------------------------------------- 3: reset
	{
		speck.reset(0, 10, 20, Speck::HEALING);
		checkNear(speck.width, 7.0f, "reset sizes the cell to 7x7 (width)");
		checkNear(speck.height, 7.0f, "reset sizes the cell to 7x7 (height)");
		check(rectEq(speck.frame(), *film.get(Speck::HEALING)),
		      "HEALING uses its own frame");
		checkNear(speck.x, 10 - 3.5f, "reset x = pos - origin.x");
		checkNear(speck.y, 20 - 3.5f, "reset y = pos - origin.y");
		checkNear(speck.speed.y, -20.0f, "HEALING rises");

		speck.reset(0, 0, 0, Speck::DISCOVER);
		check(rectEq(speck.frame(), *film.get(Speck::LIGHT)),
		      "DISCOVER reuses the LIGHT frame");

		speck.reset(0, 0, 0, Speck::EVOKE);
		check(rectEq(speck.frame(), *film.get(Speck::STAR)),
		      "EVOKE reuses the STAR frame");

		speck.reset(0, 0, 0, Speck::RATTLE);
		check(rectEq(speck.frame(), *film.get(Speck::BONE)),
		      "RATTLE reuses the BONE frame");

		speck.reset(0, 0, 0, Speck::JET);
		check(rectEq(speck.frame(), *film.get(Speck::STEAM)),
		      "JET reuses the STEAM frame");

		speck.reset(0, 0, 0, Speck::CALM);
		check(rectEq(speck.frame(), *film.get(Speck::SCREAM)),
		      "CALM reuses the SCREAM frame");
	}

	// ------------------------------------------------- 4/5: factory + emit
	{
		Game::elapsed = 0.1f;

		Emitter::Factory* healingFactory = Speck::factory(Speck::HEALING);
		check(Speck::factory(Speck::HEALING) == healingFactory,
		      "factory is cached per type");
		check(Speck::factory(Speck::STAR) != healingFactory,
		      "different types get different factories");
		check(!healingFactory->lightMode(), "factory defaults to normal mode");

		Emitter::Factory* maskFactory = Speck::factory(Speck::MASK, true);
		check(maskFactory->lightMode(), "lightMode is captured");
		check(Speck::factory(Speck::MASK, false) == maskFactory,
		      "a later call returns the registered factory");
		check(Speck::factory(Speck::MASK, false)->lightMode(),
		      "the first registration's lightMode wins");

		checkFactoryFrame(Speck::HEALING, Speck::HEALING, film,
		                  "HEALING factory spawns the HEALING frame");
		checkFactoryFrame(Speck::STAR, Speck::STAR, film,
		                  "STAR factory spawns the STAR frame");
		checkFactoryFrame(Speck::STEAM, Speck::STEAM, film,
		                  "STEAM factory spawns the STEAM frame");
		checkFactoryFrame(Speck::DISCOVER, Speck::LIGHT, film,
		                  "DISCOVER factory spawns the LIGHT frame");
		checkFactoryFrame(Speck::RATTLE, Speck::BONE, film,
		                  "RATTLE factory spawns the BONE frame");

		// Recycling: the same Speck object comes back from a dead slot.
		Emitter emitter;
		emitter.burst(Speck::factory(Speck::HEALING), 1);
		emitter.update();
		checkEq(emitter.length, 1, "one particle spawned");
		Speck* particle = static_cast<Speck*>(emitter.get(0).get());
		check(particle != nullptr && particle->exists, "particle is alive");

		Game::elapsed = 2.0f;  // HEALING lives 1s
		emitter.update();
		check(!particle->exists, "particle expires after its lifespan");

		Game::elapsed = 0.1f;
		emitter.burst(Speck::factory(Speck::HEALING), 1);
		emitter.update();
		check(emitter.get(0).get() == particle, "the dead Speck is recycled");
		check(particle->exists, "reset revives the recycled Speck");

		// Alpha curve: HEALING at p = 0.75 has am = 2 - 2p = 0.5.
		particle->reset(0, 0, 0, Speck::HEALING);
		Game::elapsed = 0.75f;
		particle->update();
		checkNear(particle->am, 0.5f, "HEALING fades along its lifespan");
	}

	// ----------------------------------------------------------- 6: image
	{
		Speck star(tex);
		star.image(Speck::STAR);
		check(rectEq(star.frame(), *film.get(Speck::STAR)),
		      "image sets the frame");
		checkNear(star.scale.x, 1.0f, "image resets scale");
		checkNear(star.speed.x, 0.0f, "image resets speed");
		checkNear(star.angle, 0.0f, "image resets angle");

		Game::elapsed = 100.0f;
		star.update();
		check(star.exists, "image particles are immortal (left is infinity)");
		Game::elapsed = 0.0f;
	}

	// ---------------------------------------------------- 7: colour lerp
	{
		checkEq(ColorMath::interpolate(0xAAAAAA, 0xFF8800, 0.0f), 0xAAAAAA,
		        "lerp starts at A");
		checkEq(ColorMath::interpolate(0xAAAAAA, 0xFF8800, 1.0f), 0xFF8800,
		        "lerp ends at B");

		const int mid = ColorMath::interpolate(0xAAAAAA, 0xFF8800, 0.5f);
		check(((mid >> 16) & 0xFF) > 0xAA && ((mid >> 16) & 0xFF) < 0xFF,
		      "mid red is between the endpoints");
		check(((mid >> 8) & 0xFF) > 0x88 && ((mid >> 8) & 0xFF) < 0xAA,
		      "mid green is between the endpoints");

		speck.reset(0, 0, 0, Speck::CORROSION);
		checkNear(speck.rm, 0xAA / 255.0f,
		          "CORROSION starts hardlit grey");
		Game::elapsed = 0.5f;
		speck.update();
		check(speck.rm > 0xAA / 255.0f,
		      "CORROSION lerps from grey toward orange");
		Game::elapsed = 0.0f;
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("speck: all %d checks passed\n", g_checks);
	return 0;
}
