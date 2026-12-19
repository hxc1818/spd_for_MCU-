// Tests for Wave 59 lane B: HUD, chrome and title-screen polish.
//
// WHAT THIS PINS
//  1. TITLE LAYOUT. TitleScene boots headlessly and builds the real title
//     stack: TitleBackground, the BannerSprites logo, its pulsing glow and the
//     two Fireball torches. With the staged splashes/title + interfaces
//     atlases installed through BitmapCache (the repo ships them) the banner
//     is the landscape 240x57 slice centred at (120, 45.5), the glow shares
//     its frame, and the torches sit at Java's (title.x+30, title.y+35) hot
//     spots. Without an asset loader the objects still exist (empty images).
//  2. STATUS BAR FRAME RECTS. A StatusPane's bar Images still slice
//     interfaces/status_pane.png at Java's exact source rectangles: the small
//     pane's 50x4 shield/HP bars (HP twice: hp and the DOT overlay), its 17x4
//     exp bar and 12x9 HP cutout; the large pane's 128x9 shield/HP/DOT bars
//     and 128x7 exp bar. The port-only StatusPane::bars() view exposes them
//     (Java keeps them private); the test reads the UV rects back through
//     Image::frame() and the (128x128) texture, so the placeholder sheet and
//     the real one give the same texel numbers.
//  3. TOOLBAR SLOT COUNT. QuickSlot.SIZE is 6, a Toolbar laid out at 480 px
//     wide shows all 6 quickslots, and its height is the inventory button's.
//  4. WINDOW CHROME PATCH GEOMETRY. Window sizes its private camera from the
//     chrome NinePatch: the default WINDOW style (6 px margins) makes a
//     100x50 window a 112x62 camera centred at (184, 129); a GEM chrome
//     (13 px margins) makes the same window 126x76 at (177, 122).
//  5. PIXELSCENE TEXT ZOOM. renderTextBlock(size) creates at
//     size*round(defaultZoom) and zooms by 1/round(defaultZoom): the visual
//     size is unchanged while the glyph raster gets the extra detail.

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal/asset_io.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Fireball.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StatusPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Toolbar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/BitmapCache.h"
#include "game/com/watabou/utils/RectF.h"

namespace {

namespace spdn =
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

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	if (std::fabs(got - want) > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// Installs the real asset loader over the staged tree when it is present.
// Returns false (and every asset-dependent check is skipped) otherwise.
bool installAssets() {
	if (hal_files_init() != HAL_OK) return false;

	const std::string dir = std::string(SPD_SOURCE_DIR) + "/assets/generated";
	bool visible = hal_files_exists(dir.c_str()) == 1;
	if (!visible) {
		visible =
		    hal_files_exists((dir + "/interfaces/banners.png").c_str()) == 1;
	}
	if (!visible) {
		hal_files_shutdown();
		return false;
	}

	spd::hal::asset::setStageRoot(dir.c_str());
	utils::BitmapCache::installHalAssetLoader();
	return true;
}

// One texel-space source rectangle reconstructed from an Image's UV frame.
struct TexRect {
	int x = 0;
	int y = 0;
	int w = 0;
	int h = 0;
};

bool sameRect(const TexRect& a, const TexRect& b) {
	return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

TexRect texRect(const noosa::Image& image) {
	TexRect r;
	if (image.texture == nullptr) return r;
	const utils::RectF f = image.frame();
	const float w = static_cast<float>(image.texture->width());
	const float h = static_cast<float>(image.texture->height());
	r.x = static_cast<int>(std::lround(f.left * w));
	r.y = static_cast<int>(std::lround(f.top * h));
	r.w = static_cast<int>(std::lround((f.right - f.left) * w));
	r.h = static_cast<int>(std::lround((f.bottom - f.top) * h));
	return r;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	const bool assets = installAssets();

	noosa::Game game(&spdn::scenes::TitleScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(0.2f);
	game.render();  // first frame: PixelScene::create + TitleScene::create
	game.render();  // one update of the animated title layers
	game.render();

	auto* titleScene =
	    static_cast<spdn::scenes::TitleScene*>(noosa::Game::scene());
	check(titleScene != nullptr, "TitleScene boots headlessly");
	if (titleScene == nullptr) {
		std::fprintf(stderr, "TitleScene was not created\n");
		return 1;
	}

	// ---------------------------------------------------- 1: title layout
	{
		check(titleScene->titleBackground() != nullptr,
		      "TitleBackground is part of the title scene");
		check(titleScene->titleBanner() != nullptr,
		      "BannerSprites logo is part of the title scene");
		check(titleScene->titleGlow() != nullptr,
		      "the title glow is part of the title scene");

		const spd::Ref<noosa::Image> banner = titleScene->titleBanner();
		const spd::Ref<noosa::Image> glow = titleScene->titleGlow();
		if (banner != nullptr && glow != nullptr) {
			check(banner->y > 0.0f, "the banner sits below the top edge");
			checkNear(glow->y, banner->y,
			          "the glow shares the banner's top edge");
			checkNear(glow->x, banner->x + (banner->width - glow->width) / 2.0f,
			          "the glow is centred on the banner");

			if (assets) {
				// splashes/title + banners resolve: Java's landscape layout.
				checkNear(banner->width, 240.0f,
				          "landscape banner is the 240px TITLE_LAND slice");
				checkNear(banner->height, 57.0f,
				          "landscape banner is the 57px TITLE_LAND slice");
				checkNear(banner->x, 120.0f,
				          "banner is horizontally centred (480-240)/2");
				// topRegion = max(57-6, 320*0.45) = 144; y = 2 +
				// (144-57)/2 = 45.5, then PixelScene::align rounds the
				// half pixel up to 46.
				checkNear(banner->y, 46.0f,
				          "banner y = align(2 + (topRegion - height)/2)");

				check(titleScene->leftTorch() != nullptr,
				      "left torch exists when fireball sheets load");
				check(titleScene->rightTorch() != nullptr,
				      "right torch exists when fireball sheets load");
				if (titleScene->leftTorch() != nullptr) {
					const spd::Ref<spdn::effects::Fireball> torch =
					    titleScene->leftTorch();
					checkNear(torch->x,
					          spdn::scenes::PixelScene::align(
					              banner->x + 30.0f - torch->width / 2.0f),
					          "left torch is centred on title.x+30");
					checkNear(torch->y,
					          spdn::scenes::PixelScene::align(
					              banner->y + 35.0f - torch->height),
					          "left torch bottom sits at title.y+35");
				}
			}
		}

		const spd::Ref<noosa::BitmapText> titleText = titleScene->titleText();
		check(titleText != nullptr, "title text still exists");
		if (titleText != nullptr) {
			checkNear(titleText->y, 106.0f,
			          "title text moved below the banner");
		}
	}

	// ------------------------------------- 2: status bar frame rects
	{
		// Small HUD pane. No hero: the constructor still slices every bar.
		spdn::ui::StatusPane smallPane(false);
		const spdn::ui::StatusPane::Bars bars = smallPane.bars();

		check(sameRect(texRect(*bars.shield), TexRect{0, 44, 50, 4}),
		      "small shield bar is (0,44,50,4)");
		check(sameRect(texRect(*bars.hp), TexRect{0, 40, 50, 4}),
		      "small HP bar is (0,40,50,4)");
		check(sameRect(texRect(*bars.dot), TexRect{0, 40, 50, 4}),
		      "small DOT overlay is (0,40,50,4)");
		check(sameRect(texRect(*bars.exp), TexRect{0, 48, 17, 4}),
		      "small exp bar is (0,48,17,4)");
		check(sameRect(texRect(*bars.hpCutout), TexRect{90, 0, 12, 9}),
		      "small HP cutout is (90,0,12,9)");
		checkNear(smallPane.height(), 0.0f,
		          "small pane height only changes in layout()");

		// Releases the BuffIndicator's hero instance slot too.
		smallPane.destroy();
	}
	{
		// Large (landscape/boss) HUD pane.
		spdn::ui::StatusPane largePane(true);
		const spdn::ui::StatusPane::Bars bars = largePane.bars();

		check(sameRect(texRect(*bars.shield), TexRect{0, 112, 128, 9}),
		      "large shield bar is (0,112,128,9)");
		check(sameRect(texRect(*bars.hp), TexRect{0, 103, 128, 9}),
		      "large HP bar is (0,103,128,9)");
		check(sameRect(texRect(*bars.dot), TexRect{0, 103, 128, 9}),
		      "large DOT overlay is (0,103,128,9)");
		check(sameRect(texRect(*bars.exp), TexRect{0, 121, 128, 7}),
		      "large exp bar is (0,121,128,7)");

		largePane.destroy();
	}

	// ----------------------------------------- 3: toolbar slot count
	{
		checkEq(spdn::QuickSlot::SIZE, 6, "QuickSlot.SIZE is 6");

		// A sentinel proves Toolbar::layout() is what sets it back.
		spdn::ui::QuickSlotButton::lastVisible = -1;

		const spd::Ref<spdn::ui::Toolbar> toolbar =
		    spdn::ui::Toolbar::create();
		check(toolbar != nullptr, "Toolbar::create builds the HUD bar");
		if (toolbar != nullptr) {
			checkNear(toolbar->height(), 26.0f,
			          "toolbar height is the inventory button's");
			toolbar->setRect(0.0f, 0.0f, 480.0f, toolbar->height());
			checkEq(spdn::ui::QuickSlotButton::lastVisible, 6,
			        "480px-wide toolbar shows all 6 quickslots");

			// Drops the quickslot singletons the children registered.
			toolbar->destroy();
		}
	}

	// ----------------------------------- 4: window chrome patch geometry
	{
		const spd::Ref<spdn::ui::Window> wnd =
		    spd::makeRef<spdn::ui::Window>(100, 50);
		check(spdn::ui::Window::isWindow(wnd.get()),
		      "a Window registers itself");

		noosa::Camera* cam = wnd->camera();
		check(cam != nullptr, "a Window owns its camera");
		if (cam != nullptr) {
			// WINDOW chrome margins are 6/6/6/6.
			checkEq(cam->width, 112, "WINDOW chrome adds 12px to the width");
			checkEq(cam->height, 62, "WINDOW chrome adds 12px to the height");
			checkEq(cam->x, 184, "window camera is centred horizontally");
			checkEq(cam->y, 129, "window camera is centred vertically");
			checkNear(cam->zoom, spdn::scenes::PixelScene::defaultZoom,
			          "window camera uses the scene zoom");
		}

		// A chrome with different margins drives the same geometry.
		const spd::Ref<noosa::NinePatch> gem =
		    spdn::Chrome::get(spdn::Chrome::Type::GEM);
		const spd::Ref<spdn::ui::Window> gemWnd =
		    spd::makeRef<spdn::ui::Window>(100, 50, gem);
		noosa::Camera* gemCam = gemWnd->camera();
		check(gemCam != nullptr, "the GEM-chrome window has a camera");
		if (gemCam != nullptr) {
			// GEM margins are 13/13/13/13.
			checkEq(gemCam->width, 126, "GEM chrome adds 26px to the width");
			checkEq(gemCam->height, 76, "GEM chrome adds 26px to the height");
			checkEq(gemCam->x, 177, "GEM-chrome camera is centred");
			checkEq(gemCam->y, 122, "GEM-chrome camera is centred");
		}
	}

	// ------------------------------------------ 5: PixelScene text zoom
	{
		const float saved = spdn::scenes::PixelScene::defaultZoom;
		spdn::scenes::PixelScene::defaultZoom = 2.0f;

		const spd::Ref<noosa::BitmapText> text =
		    spdn::scenes::PixelScene::renderTextBlock("HELLO", 9);
		check(text != nullptr, "renderTextBlock( String, size ) returns text");
		if (text != nullptr) {
			const float glyphH =
			    static_cast<float>(noosa::BitmapText::glyphHeight());
			checkNear(text->scale.y, 9.0f / glyphH,
			          "text zoom cancels the doubled pixel size");
		}

		const spd::Ref<noosa::BitmapText> empty =
		    spdn::scenes::PixelScene::renderTextBlock(9);
		check(empty != nullptr && empty->text().empty(),
		      "renderTextBlock( size ) is the empty-string overload");

		spdn::scenes::PixelScene::defaultZoom = saved;
	}

	game.destroy();

	if (assets) {
		spd::hal::asset::setStageRoot(nullptr);
		hal_files_shutdown();
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave59_hud: all %d checks passed\n", g_checks);
	return 0;
}
