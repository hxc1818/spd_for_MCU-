// Wave 68 lane A: frontend last mile -- chrome, item film, shadow and the
// recycled effects.
//
// WHAT THIS PINS
//  1. CHROME. Headless Chrome keeps its procedural fallback (the UiAtlas
//     stand-in is never sliced as art); after a late loader install the very
//     next Chrome::get() samples uiAtlas(interfaces/chrome.png) at Java's
//     source rectangle and margins.
//  2. ITEM FILM. Icons::ensureFilm() is null while headless (a miss is not
//     final), builds the Java film once the item-icon sheet appears, and
//     rebuilds it when the sheet changes identity after a cache clear.
//  3. SHADOW. A ShadowBox built headless carries the documented UiAtlas
//     shadow stand-in; one built after the install samples the real sheet.
//  4. RECYCLED EFFECTS. A Wound/Surprise taken from Group::recycle<T>()
//     re-copies the effects sheet (and the constructor's hardlight/origin)
//     on reset, so an instance created before the install is not stuck with
//     the old (or null) texture.
//  5. FIREBALL CONSTANTS. Assets::Effects names the two split sheets the
//     manifest stages (the combined Java sheet is retired).
//  6. WELCOME TORCHES. WelcomeScene::placeTorch builds the two Fireballs over
//     the title banner at Java's hot spots (title.x+30 / title.right-30,
//     title.y+35 in landscape), centred and bottom-anchored like
//     WelcomeScene.java:244-251, and the tall sheet slices into 61x61 frames.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_wave67_effect_textures.cpp.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <utility>

#include "hal/hal.h"
#include "hal_stub.h"

#include "compat/asset_manifest.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Effects.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Fireball.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/ShadowBox.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Surprise.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Wound.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/WelcomeScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/UiAtlas.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/BitmapCache.h"
#include "game/com/watabou/utils/RectF.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;
namespace utils = spd::game::com::watabou::utils;
namespace effects = game::effects;
namespace scenes = game::scenes;
namespace sprites = game::sprites;
namespace ui = game::ui;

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

// Fake asset source: sheet name -> pixel size. Unknown names fail the load
// exactly like a missing staged file.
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

// Back to the documented headless state: no loader, no decoded bitmaps, no
// cached textures and no UiAtlas slots (a resolved slot would mask a miss).
void clearAssetState() {
	ui::uiAtlasResetForTest();
	utils::BitmapCache::setLoader(nullptr);
	noosa::Texture::clear();
	utils::BitmapCache::clear();
	game::Chrome::resetCache();
}

// ------------------------------------- 1: Chrome upgrades after install
void testChromeLateInstall() {
	clearAssetState();

	const spd::Ref<noosa::NinePatch> headless =
	    game::Chrome::get(game::Chrome::Type::WINDOW);
	check(headless != nullptr && headless->texture() != nullptr,
	      "headless Chrome still returns a usable NinePatch");

	const spd::Ref<noosa::Texture>& standIn =
	    ui::uiAtlas(game::Assets::Interfaces::CHROME);
	check(ui::uiAtlasIsFallback(game::Assets::Interfaces::CHROME, standIn),
	      "the headless chrome atlas is the UiAtlas stand-in");
	check(headless->texture() != standIn,
	      "headless Chrome keeps its procedural fallback, not the grey "
	      "UiAtlas stand-in");

	// Install the real 128x64 chrome sheet, then ask again.
	sheetSizes()[game::Assets::Interfaces::CHROME] = {128, 64};
	utils::BitmapCache::setLoader(&fakeLoader);

	const spd::Ref<noosa::NinePatch> real =
	    game::Chrome::get(game::Chrome::Type::WINDOW);
	check(real != nullptr && real->texture() != nullptr,
	      "a post-install Chrome NinePatch has a texture");
	check(real->texture() == ui::uiAtlas(game::Assets::Interfaces::CHROME),
	      "Chrome consumes the UiAtlas chrome entry after a late install");
	check(!ui::uiAtlasIsFallback(game::Assets::Interfaces::CHROME,
	                            real->texture()),
	      "the post-install chrome is real art, not the stand-in");

	// Java: new NinePatch( Asset, 0, 0, 20, 20, 6 ) for WINDOW.
	const utils::RectF& src = real->sourceRect();
	checkNear(src.left, 0.0f, "WINDOW source left");
	checkNear(src.top, 0.0f, "WINDOW source top");
	checkNear(src.right, 20.0f / 128.0f, "WINDOW source right");
	checkNear(src.bottom, 20.0f / 64.0f, "WINDOW source bottom");
	check(real->marginLeft() == 6 && real->marginTop() == 6 &&
	          real->marginRight() == 6 && real->marginBottom() == 6,
	      "WINDOW keeps Java's 6px margins");
}

// ------------------------------- 2: the item-icon film retries lazily
void testItemFilmLateInstall() {
	clearAssetState();

	check(sprites::ItemSpriteSheet::Icons::ensureFilm() == nullptr,
	      "headless Icons::ensureFilm() is null and retryable");

	sheetSizes()[game::Assets::Sprites::ITEM_ICONS] = {128, 64};
	utils::BitmapCache::setLoader(&fakeLoader);

	const noosa::TextureFilm* film =
	    sprites::ItemSpriteSheet::Icons::ensureFilm();
	check(film != nullptr, "the icon film is built after the late install");
	check(film == sprites::ItemSpriteSheet::Icons::film.get(),
	      "ensureFilm() exposes the Java-style film field");
	check(sprites::ItemSpriteSheet::iconsTexture() ==
	          ui::uiAtlas(game::Assets::Sprites::ITEM_ICONS),
	      "the icon film is sliced from the UiAtlas item-icon sheet");

	if (film != nullptr) {
		// Java: RING_ACCURACY = xy(1,1) = 0 -> 7x7 at the sheet's top-left.
		const utils::RectF* const ring =
		    film->get(sprites::ItemSpriteSheet::Icons::RING_ACCURACY);
		check(ring != nullptr, "RING_ACCURACY has a film frame");
		if (ring != nullptr) {
			checkNear(ring->left, 0.0f, "RING_ACCURACY frame left");
			checkNear(ring->top, 0.0f, "RING_ACCURACY frame top");
			checkNear(ring->right, 7.0f / 128.0f,
			          "RING_ACCURACY frame right");
			checkNear(ring->bottom, 7.0f / 64.0f,
			          "RING_ACCURACY frame bottom");
		}
	}

	// A cache clear can hand out a different icon sheet: the film must follow
	// it instead of pinning the first successful texture.
	ui::uiAtlasResetForTest();
	noosa::Texture::clear();
	utils::BitmapCache::clear();
	sheetSizes()[game::Assets::Sprites::ITEM_ICONS] = {256, 128};

	const noosa::TextureFilm* upgraded =
	    sprites::ItemSpriteSheet::Icons::ensureFilm();
	check(upgraded != nullptr && upgraded->texWidth() == 256,
	      "the icon film rebuilds when the sheet changes identity");
}

// ---------------------------------- 3: ShadowBox upgrades after install
void testShadowLateInstall() {
	clearAssetState();

	{
		// Java's headless contract: the shadow asset is missing, so the
		// texture stays null (the UiAtlas stand-in is not adopted here).
		effects::ShadowBox headless;
		check(headless.texture() == nullptr,
		      "a headless ShadowBox keeps Java's null shadow texture");
		check(ui::uiAtlasIsFallback(game::Assets::Interfaces::SHADOW,
		                           ui::uiAtlas(
		                               game::Assets::Interfaces::SHADOW)),
		      "the headless shadow lookup is the retryable UiAtlas miss");
	}

	sheetSizes()[game::Assets::Interfaces::SHADOW] = {4, 4};
	utils::BitmapCache::setLoader(&fakeLoader);

	effects::ShadowBox real;
	check(real.texture() ==
	          ui::uiAtlas(game::Assets::Interfaces::SHADOW),
	      "a post-install ShadowBox samples the real shadow");
	check(!ui::uiAtlasIsFallback(game::Assets::Interfaces::SHADOW,
	                            real.texture()),
	      "the post-install shadow is real art, not the stand-in");
}

// --------------------- 4: recycled effects re-copy the effects sheet
void testRecycledEffectRetexture() {
	clearAssetState();

	const spd::Ref<noosa::Group> group = spd::makeRef<noosa::Group>();

	// Headless: the Wound is built textureless, then dies and is recycled.
	const spd::Ref<effects::Wound> firstWound =
	    group->recycle<effects::Wound>();
	check(firstWound != nullptr && firstWound->texture == nullptr,
	      "a headless Wound has no effects sheet");
	if (firstWound == nullptr) {
		return;
	}
	firstWound->kill();

	// The effects sheet arrives after the instance was built.
	sheetSizes()[game::Assets::Effects::EFFECTS] = {32, 64};
	utils::BitmapCache::setLoader(&fakeLoader);

	const spd::Ref<effects::Wound> wound = group->recycle<effects::Wound>();
	check(wound == firstWound,
	      "the dead Wound is recycled instead of reconstructed");

	noosa::Image target;
	target.width = 20.0f;
	target.height = 10.0f;
	wound->reset(target);

	check(wound->texture ==
	          noosa::Texture::get(game::Assets::Effects::EFFECTS),
	      "a recycled Wound re-copies the late-installed effects sheet");
	checkNear(wound->width, 16.0f, "a recycled Wound is 16px wide");
	checkNear(wound->height, 8.0f, "a recycled Wound is 8px tall");

	const utils::RectF frame = wound->frame();
	checkNear(frame.left, 16.0f / 32.0f, "Wound frame left");
	checkNear(frame.top, 8.0f / 64.0f, "Wound frame top");
	checkNear(frame.right, 32.0f / 32.0f, "Wound frame right");
	checkNear(frame.bottom, 16.0f / 64.0f, "Wound frame bottom");

	// The Java constructor's hardlight tint and origin are restored too.
	checkNear(wound->rm, 1.0f, "Wound hardlight red multiplier");
	checkNear(wound->gm, 0.0f, "Wound hardlight green multiplier");
	checkNear(wound->bm, 0.0f, "Wound hardlight blue multiplier");
	checkNear(wound->origin.x, 8.0f, "Wound origin x");
	checkNear(wound->origin.y, 4.0f, "Wound origin y");

	// Surprise follows the same recycle rule (EXCLAMATION = 6x9 at 0,16).
	const spd::Ref<effects::Surprise> firstSurprise =
	    group->recycle<effects::Surprise>();
	check(firstSurprise != nullptr, "a Surprise is created");
	if (firstSurprise == nullptr) {
		return;
	}
	firstSurprise->kill();

	const spd::Ref<effects::Surprise> surprise =
	    group->recycle<effects::Surprise>();
	check(surprise == firstSurprise, "the dead Surprise is recycled");
	surprise->reset(target);

	check(surprise->texture ==
	          noosa::Texture::get(game::Assets::Effects::EFFECTS),
	      "a recycled Surprise re-copies the effects sheet");
	checkNear(surprise->width, 6.0f, "a Surprise is 6px wide");
	checkNear(surprise->height, 9.0f, "a Surprise is 9px tall");
	checkNear(surprise->origin.x, 3.0f, "Surprise origin x");
	checkNear(surprise->origin.y, 4.5f, "Surprise origin y");
}

// ------------------------------- 5: the split fireball asset constants
void testFireballConstants() {
	check(std::strcmp(game::Assets::Effects::FIREBALL_TALL,
	                  "effects/fireball-tall.png") == 0,
	      "Assets::Effects::FIREBALL_TALL is the tall sheet");
	check(std::strcmp(game::Assets::Effects::FIREBALL_SHORT,
	                  "effects/fireball-short.png") == 0,
	      "Assets::Effects::FIREBALL_SHORT is the short sheet");
	check(spd::compat::findAsset(game::Assets::Effects::FIREBALL_TALL) !=
	          nullptr,
	      "effects/fireball-tall.png is in the asset manifest");
	check(spd::compat::findAsset(game::Assets::Effects::FIREBALL_SHORT) !=
	          nullptr,
	      "effects/fireball-short.png is in the asset manifest");
}

// -------------------- 6: the welcome title torches at Java's hot spots
void testWelcomeTorchPlacement() {
	clearAssetState();
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);
	hal_stub_files_reset("spd_wave69_welcome_torch");

	// Reach the full layout branch instead of the early TitleScene redirect
	// (WelcomeScene.cpp:198).
	game::SPDSettings::version(0);
	game::SPDSettings::intro(true);

	// Real sheet sizes: the tall sheet is 256x512 (61x61 frames), the short
	// one 256x256 (47x47 frames).
	sheetSizes()[game::Assets::Effects::FIREBALL_TALL] = {256, 512};
	sheetSizes()[game::Assets::Effects::FIREBALL_SHORT] = {256, 256};
	utils::BitmapCache::setLoader(&fakeLoader);

	noosa::Game app(&scenes::WelcomeScene::createScene, 480, 320);
	app.create();
	app.render();

	auto* welcome = static_cast<scenes::WelcomeScene*>(noosa::Game::scene());
	check(welcome != nullptr, "WelcomeScene boots headlessly");
	if (welcome == nullptr) {
		return;
	}

	const spd::Ref<noosa::Image> title = welcome->titleBanner();
	check(title != nullptr, "the welcome banner image exists");
	if (title != nullptr) {
		// The placeholder is the real 512x256 banners atlas size, so the
		// TITLE_LAND slice keeps Java's 240x57 geometry.
		checkNear(title->width, 240.0f,
		          "the welcome banner is the 240px TITLE_LAND slice");
		checkNear(title->height, 57.0f,
		          "the welcome banner is the 57px TITLE_LAND slice");
	}
	const spd::Ref<effects::Fireball> left = welcome->leftTorch();
	const spd::Ref<effects::Fireball> right = welcome->rightTorch();
	check(left != nullptr, "the left welcome torch is a real Fireball");
	check(right != nullptr, "the right welcome torch is a real Fireball");

	if (title != nullptr && left != nullptr) {
		// Java: placeTorch( title.x + 30, title.y + 35 ) in landscape,
		// fb.x = x - fb.width()/2f, fb.y = y - fb.height(), then align().
		checkNear(left->x,
		          scenes::PixelScene::align(title->x + 30.0f -
		                                    left->width / 2.0f),
		          "left welcome torch is centred on title.x+30");
		checkNear(left->y,
		          scenes::PixelScene::align(title->y + 35.0f - left->height),
		          "left welcome torch bottom sits at title.y+35");
		checkNear(left->width, 61.0f, "the tall fireball frame is 61px wide");
		checkNear(left->height, 61.0f, "the tall fireball frame is 61px tall");
	}
	if (title != nullptr && right != nullptr) {
		checkNear(right->x,
		          scenes::PixelScene::align(title->x + title->widthScaled() -
		                                    30.0f - right->width / 2.0f),
		          "right welcome torch is centred on title.right-30");
		checkNear(right->y,
		          scenes::PixelScene::align(title->y + 35.0f - right->height),
		          "right welcome torch bottom sits at title.y+35");
		// The second fireball is mirrored and half-way through the animation
		// (Fireball.java:53-58), same frame size.
		check(right->flipHorizontal,
		      "the second welcome torch is flipped like Java");
		checkNear(right->width, 61.0f,
		          "the mirrored fireball frame is still 61px");
	}
}

}  // namespace

int main() {
	testFireballConstants();
	testChromeLateInstall();
	testItemFilmLateInstall();
	testShadowLateInstall();
	testRecycledEffectRetexture();
	testWelcomeTorchPlacement();

	clearAssetState();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave68 frontend last mile: all %d checks passed\n", g_checks);
	return 0;
}
