// Tests for Wave 67 lane C: effects and particle textures.
//
// WHAT THIS PINS
//  1. Every effects texture name the code requests is in asset_manifest.h
//     (effects.png, the two split fireball sheets, specks.png,
//     spell_icons.png, text_icons.png).
//  2. LATE INSTALL: a Speck and a SpellSprite built while no asset loader is
//     installed upgrade on the next reset() once one appears -- neither the
//     film nor the instance texture may stay null (the UiAtlas late-loading
//     rule).
//  3. FRAME GEOMETRY: Effects::get(WOUND) frames effects.png exactly like
//     Java's uvRect(16, 8, 32, 16) over the real 32x64 sheet, so the image is
//     16x8.
//  4. PARTICLE CONSTANT: BloodParticle keeps Java's colour 0xCC0000, its
//     0.8f lifespan and its (0, +40) acceleration.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_banner_sprites.cpp and tests/ui/test_wave63_effects_sweep.cpp.

#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "compat/asset_manifest.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BadgeBanner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Effects.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/SpellSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/BloodParticle.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/BitmapCache.h"
#include "game/com/watabou/utils/RectF.h"

namespace {

namespace game =
    spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;
namespace utils = spd::game::com::watabou::utils;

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
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// The real Java PNG sizes for the sheets this test requests. A fake loader
// hands out empty Bitmaps of exactly those sizes, so every normalised UV rect
// and TextureFilm frame is Java-exact.
std::map<std::string, std::pair<int, int>>& sheetSizes() {
	static std::map<std::string, std::pair<int, int>> sizes;
	return sizes;
}

std::shared_ptr<noosa::Bitmap> fakeLoader(const std::string& assetName) {
	const auto it = sheetSizes().find(assetName);
	if (it == sheetSizes().end()) {
		return nullptr;
	}
	return std::make_shared<noosa::Bitmap>(it->second.first,
	                                      it->second.second);
}

void clearAssetState() {
	utils::BitmapCache::setLoader(nullptr);
	noosa::Texture::clear();
	utils::BitmapCache::clear();
}

// ------------------------------------------------ 1: manifest names
void testManifestNames() {
	const char* names[] = {
	    game::Assets::Effects::EFFECTS,
	    "effects/fireball-tall.png",   // Fireball.cpp (title torches)
	    "effects/fireball-short.png",  // Fireball.cpp
	    game::Assets::Effects::SPECKS,
	    game::Assets::Effects::SPELL_ICONS,
	    game::Assets::Effects::TEXT_ICONS,
	    // Effect classes that sample an interface atlas.
	    game::Assets::Interfaces::BADGES,   // BadgeBanner
	    game::Assets::Interfaces::BANNERS,  // BannerSprites
	    game::Assets::Interfaces::SHADOW,   // ShadowBox
	};
	for (const char* name : names) {
		check(spd::compat::findAsset(name) != nullptr, name);
	}
}

// ------------------------------- 2: a Speck upgrades after a late install
void testSpeckLateInstall() {
	clearAssetState();
	check(!utils::BitmapCache::hasLoader(), "no asset loader before install");

	// No sheet yet: the particle is built textureless and no film exists.
	spd::Ref<game::effects::Speck> speck =
	    spd::makeRef<game::effects::Speck>();
	check(speck->texture == nullptr, "headless Speck has no texture");
	check(game::effects::Speck::film() == nullptr,
	      "headless Speck has no film");

	// Install the sheet, then recycle the SAME instance (the emitter path).
	sheetSizes()[game::Assets::Effects::SPECKS] = {128, 8};  // real specks.png
	utils::BitmapCache::setLoader(&fakeLoader);

	speck->reset(0, 0, 0, game::effects::Speck::HEALING);

	check(speck->texture != nullptr,
	      "a Speck recycled after a late install upgrades its sheet");
	check(game::effects::Speck::film() != nullptr,
	      "the late install builds the Speck film");

	// Java: film = new TextureFilm( texture, SIZE, SIZE ) with SIZE = 7 over
	// the 128x8 specks sheet -> 18x1 cells of 7x7.
	const noosa::TextureFilm* film = game::effects::Speck::film();
	check(film != nullptr && film->texWidth() == 128 &&
	          film->texHeight() == 8,
	      "the Speck film keeps the sheet dimensions");
	checkNear(speck->width, 7.0f, "a Speck frame is 7px wide");
	checkNear(speck->height, 7.0f, "a Speck frame is 7px tall");

	const spd::game::com::watabou::utils::RectF frame = speck->frame();
	checkNear(frame.left, 0.0f, "HEALING frame left");
	checkNear(frame.top, 0.0f, "HEALING frame top");
	checkNear(frame.right, 7.0f / 128.0f, "HEALING frame right");
	checkNear(frame.bottom, 7.0f / 8.0f, "HEALING frame bottom");
}

// ------------------------- 3: a SpellSprite upgrades after a late install
void testSpellSpriteLateInstall() {
	clearAssetState();

	spd::Ref<game::effects::SpellSprite> sprite =
	    spd::makeRef<game::effects::SpellSprite>();
	check(sprite->texture == nullptr, "headless SpellSprite has no texture");

	sheetSizes()[game::Assets::Effects::SPELL_ICONS] = {128, 16};
	utils::BitmapCache::setLoader(&fakeLoader);

	sprite->reset(game::effects::SpellSprite::FOOD);

	check(sprite->texture != nullptr,
	      "a recycled SpellSprite upgrades its sheet after a late install");
	// Java: new TextureFilm( texture, SIZE ) with SIZE = 16 over 128x16.
	checkNear(sprite->width, 16.0f, "a spell icon is 16px wide");
	checkNear(sprite->height, 16.0f, "a spell icon is 16px tall");
}

// -------------------------------------- 4: Effects frame geometry
void testEffectsFrameGeometry() {
	clearAssetState();

	sheetSizes()[game::Assets::Effects::EFFECTS] = {32, 64};  // real effects.png
	utils::BitmapCache::setLoader(&fakeLoader);

	const spd::Ref<noosa::Image> wound =
	    game::effects::Effects::get(game::effects::Effects::Type::WOUND);
	check(wound != nullptr && wound->texture != nullptr,
	      "Effects::get(WOUND) resolves effects.png");
	if (wound == nullptr || wound->texture == nullptr) {
		return;
	}
	check(wound->texture->width() == 32 && wound->texture->height() == 64,
	      "effects.png is 32x64");

	// Java: icon.frame( icon.texture.uvRect( 16, 8, 32, 16 ) ).
	checkNear(wound->width, 16.0f, "the WOUND icon is 16px wide");
	checkNear(wound->height, 8.0f, "the WOUND icon is 8px tall");

	const spd::game::com::watabou::utils::RectF frame = wound->frame();
	checkNear(frame.left, 16.0f / 32.0f, "WOUND frame left");
	checkNear(frame.top, 8.0f / 64.0f, "WOUND frame top");
	checkNear(frame.right, 32.0f / 32.0f, "WOUND frame right");
	checkNear(frame.bottom, 16.0f / 64.0f, "WOUND frame bottom");

	// FloatingText's icon film: Java ICON_WIDTH x ICON_HEIGHT = 7x8 cells
	// over the real 128x64 text_icons.png -> 18x8 = 144 frames. The highest
	// Java icon id (MISS_RUN = 82) must exist.
	sheetSizes()[game::Assets::Effects::TEXT_ICONS] = {128, 64};
	const noosa::TextureFilm* icons = game::effects::FloatingText::iconFilm();
	check(icons != nullptr, "FloatingText resolves text_icons.png");
	if (icons != nullptr) {
		checkNear(icons->width(0), 7.0f, "a text icon is 7px wide");
		checkNear(icons->height(0), 8.0f, "a text icon is 8px tall");
		check(icons->get(82) != nullptr,
		      "the highest Java text-icon id (MISS_RUN = 82) exists");
	}
}

// ------------------------- 4b: BadgeBanner upgrades and frames 16x16
void testBadgeBannerGeometry() {
	clearAssetState();

	// No badge sheet: image() is textureless but does not refuse.
	const spd::Ref<noosa::Image> before = game::effects::BadgeBanner::image(0);
	check(before != nullptr && before->texture == nullptr,
	      "headless BadgeBanner::image has no texture");

	sheetSizes()[game::Assets::Interfaces::BADGES] = {128, 256};  // badges.png
	utils::BitmapCache::setLoader(&fakeLoader);

	const spd::Ref<noosa::Image> first = game::effects::BadgeBanner::image(0);
	check(first != nullptr && first->texture != nullptr,
	      "a late install upgrades BadgeBanner's sheet");
	if (first != nullptr) {
		// Java: new TextureFilm( texture, SIZE, SIZE ) with SIZE = 16.
		checkNear(first->width, 16.0f, "a badge is 16px wide");
		checkNear(first->height, 16.0f, "a badge is 16px tall");
	}

	// 128x256 / 16 = 8x16 = 128 frames, exactly covering Java's badge image
	// ids 0..127 (Badges.Badge.CHAMPION_3 is the last, 127).
	const spd::Ref<noosa::Image> last = game::effects::BadgeBanner::image(127);
	check(last != nullptr && last->texture != nullptr,
	      "the last badge image (127) has a frame");
	if (last != nullptr) {
		checkNear(last->height, 16.0f, "the last badge frame is 16px tall");
	}
}

// -------------------------------------- 5: BloodParticle constants
// A probe for the protected fields (PixelParticle keeps them protected so
// subclasses read them, exactly like Java).
class BloodProbe : public game::effects::particles::BloodParticle {
public:
	float lifespanValue() const { return lifespan; }
	float sizeValue() const { return size_; }
};

void testBloodParticleConstants() {
	BloodProbe blood;

	// Java: color( 0xCC0000 ); lifespan = 0.8f; acc.set( 0, +40 );
	// Visual.color(int) delegates to color(float,float,float), which zeroes
	// the multipliers and stores the colour in the ADDITIVE channels
	// (ra/ga/ba), exactly like Java.
	checkNear(blood.rm, 0.0f, "BloodParticle red multiplier");
	checkNear(blood.gm, 0.0f, "BloodParticle green multiplier");
	checkNear(blood.bm, 0.0f, "BloodParticle blue multiplier");
	checkNear(blood.ra, static_cast<float>(0xCC) / 255.0f,
	          "BloodParticle red channel");
	checkNear(blood.ga, 0.0f, "BloodParticle green channel");
	checkNear(blood.ba, 0.0f, "BloodParticle blue channel");
	checkNear(blood.lifespanValue(), 0.8f, "BloodParticle lifespan");
	checkNear(blood.acc.x, 0.0f, "BloodParticle acc.x");
	checkNear(blood.acc.y, 40.0f, "BloodParticle acc.y");

	// Java: reset() sets size = 4 (resetBurst uses 5).
	blood.reset(0, 0);
	checkNear(blood.sizeValue(), 4.0f, "BloodParticle reset size");

	// Blend modes: only the BURST factory overrides lightMode() -> true.
	check(!game::effects::particles::BloodParticle::FACTORY->lightMode(),
	      "BloodParticle FACTORY keeps normal blending");
	check(game::effects::particles::BloodParticle::BURST->lightMode(),
	      "BloodParticle BURST uses light blending");
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();

	testManifestNames();
	testSpeckLateInstall();
	testSpellSpriteLateInstall();
	testEffectsFrameGeometry();
	testBadgeBannerGeometry();
	testBloodParticleConstants();

	clearAssetState();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave67 effect textures: all %d checks passed\n", g_checks);
	return 0;
}
