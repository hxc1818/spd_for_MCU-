// Wave 59 lane C tests: entity and effect visual fidelity.
//
// WHAT THIS PINS
//  1. A mob sprite's real frame geometry: GooSprite slices sprites/goo.png
//     (256x16) into 20x14 cells, so idle frame id 2 is exactly the third cell
//     of row 0, and the sprite's pixel size is Java's 20x14.
//  2. A multi-row frame id: FetidRatSprite's idle uses ids 32-33 on the rat
//     sheet (256x64, 16x15 cells, 16 columns), so id 32 is row 2, column 0.
//  3. An effect's real texture name: Effects::get(WOUND) requests
//     effects/effects.png and frames Java's uvRect(16, 8, 32, 16).
//  4. A particle's colour and blend: FlameParticle's additive colour is
//     0xEE7722 and its factory is light-mode; ShadowParticle::UP is not.
//  5. Fireball resolves its two split sheets through the texture cache by
//     their manifest names (tall in landscape, short in portrait) when the
//     host does not inject them, and keeps Java's 61x61 / 47x47 films.
//  6. TargetedCell copies the real Icons.TARGET reticle (16x16 at (0,32) of
//     the 256x128 icon atlas) when the host does not inject one.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_wave39_sprites.cpp.

#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Effects.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Fireball.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/TargetedCell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlameParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FetidRatSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GooSprite.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/BitmapCache.h"

using spd::Ref;
using spd::makeRef;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::Effects;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::Fireball;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::TargetedCell;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::particles::
    FlameParticle;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::particles::
    ShadowParticle;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    FetidRatSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::
    GooSprite;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::MovieClip;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::utils::BitmapCache;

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
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-5f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// Minimal concrete Level: setSize() fills the arrays the sprite maths reads.
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.Wave59Level";
	}
};

// Fake asset source: sheet name -> pixel size, mirroring the real Java PNGs
// for the sheets this test uses.
std::map<std::string, std::pair<int, int>>& sheetSizes() {
	static std::map<std::string, std::pair<int, int>> sizes;
	return sizes;
}

int g_loads = 0;
std::string g_lastRequested;

std::shared_ptr<Bitmap> fakeLoader(const std::string& assetName) {
	++g_loads;
	g_lastRequested = assetName;
	const auto it = sheetSizes().find(assetName);
	if (it == sheetSizes().end()) {
		return nullptr;
	}
	return std::make_shared<Bitmap>(it->second.first, it->second.second);
}void installFakeSheets() {
	sheetSizes()[Assets::Sprites::GOO] = {256, 16};            // real goo.png
	sheetSizes()[Assets::Sprites::RAT] = {256, 64};            // real rat.png
	sheetSizes()[Assets::Effects::EFFECTS] = {32, 64};         // real effects.png
	sheetSizes()["effects/fireball-tall.png"] = {256, 512};    // real sheet
	sheetSizes()["effects/fireball-short.png"] = {256, 256};   // real sheet
}

// Exposes the protected animation slots.
template <class T>
class Probe : public T {
public:
	using T::T;

	Ref<MovieClip::Animation> idleAnim() const { return this->idle_; }
	Ref<MovieClip::Animation> currentAnim() const { return this->curAnim; }
};

}  // namespace

int main() {
	BitmapCache::clear();
	Texture::clear();
	BitmapCache::setLoader(nullptr);

	installFakeSheets();
	BitmapCache::setLoader(&fakeLoader);

	// ------------------------------------------- 1: GooSprite geometry
	{
		Probe<GooSprite> goo;
		check(goo.texture == Texture::get(Assets::Sprites::GOO),
		      "GooSprite uses sprites/goo.png");
		check(g_lastRequested == Assets::Sprites::GOO,
		      "the goo sheet name reaches the loader");
		check(g_loads == 1, "the goo sheet loads once");

		// Java: new TextureFilm( texture, 20, 14 ) over 256x16 -> 12x1 cells.
		checkNear(goo.width, 20.0f, "a goo frame is 20px wide");
		checkNear(goo.height, 14.0f, "a goo frame is 14px tall");

		const Ref<MovieClip::Animation> idle = goo.idleAnim();
		check(idle != nullptr && idle->frames.size() == 5,
		      "goo idle has Java's five frames");
		if (idle != nullptr && idle->frames.size() == 5) {
			// Java: idle.frames( frames, 2, 1, 0, 0, 1 ).
			checkNear(idle->frames[0].left, 40.0f / 256.0f,
			          "goo idle frame id 2 left UV");
			checkNear(idle->frames[0].top, 0.0f, "goo idle frame id 2 top UV");
			checkNear(idle->frames[0].right, 60.0f / 256.0f,
			          "goo idle frame id 2 right UV");
			checkNear(idle->frames[0].bottom, 14.0f / 16.0f,
			          "goo idle frame id 2 bottom UV");
			checkNear(idle->frames[1].left, 20.0f / 256.0f,
			          "goo idle frame id 1 left UV");
		}
	}

	// ------------------------------------- 2: multi-row frame ids
	{
		Probe<FetidRatSprite> fetid;
		check(fetid.texture == Texture::get(Assets::Sprites::RAT),
		      "FetidRatSprite uses sprites/rat.png");
		const Ref<MovieClip::Animation> idle = fetid.idleAnim();
		check(idle != nullptr && !idle->frames.empty(),
		      "FetidRatSprite plays an idle animation");
		if (idle != nullptr && !idle->frames.empty()) {
			// Java: idle.frames( frames, 32, 32, 32, 33 ); the rat film is
			// 16 columns wide, so id 32 is row 2, column 0.
			checkNear(idle->frames[0].left, 0.0f, "rat id 32 left UV");
			checkNear(idle->frames[0].top, 30.0f / 64.0f, "rat id 32 top UV");
			checkNear(idle->frames[0].right, 16.0f / 256.0f,
			          "rat id 32 right UV");
			checkNear(idle->frames[0].bottom, 45.0f / 64.0f,
			          "rat id 32 bottom UV");
			checkNear(idle->frames[3].left, 16.0f / 256.0f,
			          "rat id 33 left UV");
		}
	}

	// ------------------------------------- 3: Effects texture + frame
	{
		Texture::clear();
		g_loads = 0;
		const Ref<spd::game::com::watabou::noosa::Image> wound =
		    Effects::get(Effects::Type::WOUND);
		check(wound != nullptr && wound->texture != nullptr,
		      "Effects::get(WOUND) resolves a texture");
		check(g_lastRequested == Assets::Effects::EFFECTS,
		      "Wound requests effects/effects.png");
		if (wound != nullptr && wound->texture != nullptr) {
			// Java: icon.frame( icon.texture.uvRect( 16, 8, 32, 16 ) ) over
			// the real 32x64 sheet.
			checkNear(wound->frame().left, 16.0f / 32.0f, "wound left UV");
			checkNear(wound->frame().top, 8.0f / 64.0f, "wound top UV");
			checkNear(wound->frame().right, 32.0f / 32.0f, "wound right UV");
			checkNear(wound->frame().bottom, 16.0f / 64.0f,
			          "wound bottom UV");
		}
	}

	// ------------------------------------- 4: particle colour + blend
	{
		const Ref<FlameParticle> flame = makeRef<FlameParticle>();
		flame->reset(0, 0);
		// Java: color( 0xEE7722 ) sets the additive channels.
		checkNear(flame->ra, 0xEE / 255.0f, "flame additive red");
		checkNear(flame->ga, 0x77 / 255.0f, "flame additive green");
		checkNear(flame->ba, 0x22 / 255.0f, "flame additive blue");
		check(FlameParticle::FACTORY->lightMode(),
		      "the flame factory draws in light mode");
		check(!ShadowParticle::UP->lightMode(),
		      "the shadow factory draws with normal blending");
	}

	// ------------------------------------- 5: Fireball's split sheets
	{
		Game::width = 480;
		Game::height = 320;  // landscape
		Texture::clear();
		g_loads = 0;
		{
			Fireball fireball;
			check(g_lastRequested == "effects/fireball-tall.png",
			      "landscape Fireball requests fireball-tall.png");
			check(fireball.texture != nullptr,
			      "landscape Fireball resolves the tall sheet");
			// Java: new TextureFilm( texture, 61, 61 ).
			checkNear(fireball.width, 61.0f, "a tall fireball frame is 61px");
			checkNear(fireball.height, 61.0f,
			          "a tall fireball frame is 61px tall");
		}

		Game::width = 320;
		Game::height = 480;  // portrait
		{
			Fireball fireball;
			check(g_lastRequested == "effects/fireball-short.png",
			      "portrait Fireball requests fireball-short.png");
			check(fireball.texture != nullptr,
			      "portrait Fireball resolves the short sheet");
			checkNear(fireball.width, 47.0f, "a short fireball frame is 47px");
		}
	}

	// ------------------------------------- 6: TargetedCell's reticle
	{
		Ref<TestLevel> level = makeRef<TestLevel>();
		level->setSize(5, 5);
		Dungeon::level = level;

		{
			TargetedCell cell;
			cell.reset(6, -1.0f);
			// Java: copy( Icons.get( Icons.TARGET ) ) -- a 16x16 frame at
			// (0, 32) of the 256x128 icon sheet.
			checkNear(cell.width, 16.0f, "the reticle is 16px wide");
			checkNear(cell.height, 16.0f, "the reticle is 16px tall");
			checkNear(cell.frame().left, 0.0f, "reticle left UV");
			checkNear(cell.frame().top, 32.0f / 128.0f, "reticle top UV");
			checkNear(cell.frame().right, 16.0f / 256.0f,
			          "reticle right UV");
			checkNear(cell.frame().bottom, 48.0f / 128.0f,
			          "reticle bottom UV");

			// Expire it so the static `cells` map does not keep a pointer to
			// this stack object.
			Game::elapsed = 2.0f;
			cell.update();
			Game::elapsed = 0.0f;
		}

		Dungeon::level = nullptr;
	}

	BitmapCache::setLoader(nullptr);
	BitmapCache::clear();
	Texture::clear();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave59 entity visuals: all %d checks passed\n", g_checks);
	return 0;
}
