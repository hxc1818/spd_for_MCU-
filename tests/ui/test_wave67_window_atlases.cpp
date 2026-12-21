// Wave 67 lane A: window atlases through the retrying UiAtlas resolver.
//
// WHAT THIS PINS
//  1. WINDOW ATLAS REGISTRY. Every atlas the windows package samples is a real
//     entry in src/compat/asset_manifest.h, and each one registered in UiAtlas
//     (window chrome, shadow, icons, item icons, hero/buff/talent icons) is
//     listed by uiAtlasEntries().
//  2. HEADLESS FALLBACK. With no asset loader every registered window atlas is
//     the documented neutral stand-in of the REAL Java dimensions -- flat grey,
//     never magenta -- and a Window built then carries the UiAtlas shadow
//     stand-in and a usable chrome NinePatch.
//  3. LATE INSTALL. Installing the HAL loader after those misses upgrades the
//     same window atlases to the real art: a Window built afterwards samples
//     the real interfaces/chrome.png and interfaces/shadow.png, and
//     WndJournal::catalogSecondIcon() draws with the real item-icon sheet.
//
// Asset-dependent checks are skipped (with a note) when the binary staging
// tree is absent; the registry and headless checks always run.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "hal/asset_io.h"
#include "hal/hal.h"
#include "hal_stub.h"

#include "compat/asset_manifest.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/UiAtlas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMessage.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/BitmapCache.h"

// The CMake test targets define the repo root; a bare syntax-only compile does
// not, and then the asset-dependent checks simply skip at runtime.
#ifndef SPD_SOURCE_DIR
#define SPD_SOURCE_DIR ""
#endif

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;
namespace utils = spd::game::com::watabou::utils;
namespace ui = spdn::ui;
namespace windows = spdn::windows;
namespace sprites = spdn::sprites;
namespace asset = spd::hal::asset;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void check(bool ok, const std::string& what) {
	check(ok, what.c_str());
}

// One atlas the windows package samples, plus the window path that does it.
struct WindowAtlas {
	const char* name;
	const char* sampledBy;
};

const WindowAtlas kWindowAtlases[] = {
	{spdn::Assets::Interfaces::CHROME, "ui::Window chrome (Chrome::get)"},
	{spdn::Assets::Interfaces::SHADOW, "ui::Window drop shadow"},
	{spdn::Assets::Interfaces::ICONS, "ui::Icons in window buttons"},
	{spdn::Assets::Sprites::ITEM_ICONS, "WndJournal catalog second icon"},
	{spdn::Assets::Sprites::ITEMS, "ItemSprite grids (WndBag, WndHeroInfo)"},
	{spdn::Assets::Interfaces::BADGES, "WndBadge via effects::BadgeBanner"},
	{spdn::Assets::Interfaces::HERO_ICONS, "ui::HeroIcon title icons"},
	{spdn::Assets::Interfaces::BUFFS_SMALL, "ui::BuffIcon"},
	{spdn::Assets::Interfaces::BUFFS_LARGE, "ui::BuffIcon (large)"},
	{spdn::Assets::Interfaces::TALENT_ICONS, "ui::TalentIcon"},
	{spdn::Assets::Interfaces::TALENT_BUTTON, "ui::TalentButton"},
};

const ui::UiAtlasEntry* uiAtlasEntry(const char* name) {
	int count = 0;
	const ui::UiAtlasEntry* entries = ui::uiAtlasEntries(&count);
	for (int i = 0; i < count; ++i) {
		if (std::strcmp(entries[i].name, name) == 0) return &entries[i];
	}
	return nullptr;
}

// True when any pixel is the classic missing-texture magenta.
bool containsMagenta(const noosa::Texture& texture) {
	const noosa::Bitmap& bitmap = texture.bitmap();
	for (int y = 0; y < bitmap.height(); ++y) {
		for (int x = 0; x < bitmap.width(); ++x) {
			if (ui::uiAtlasIsMagenta(bitmap.get(x, y))) return true;
		}
	}
	return false;
}

// True when at least two pixels differ (a flat fallback has one colour).
bool hasMultipleColors(const noosa::Texture& texture) {
	const noosa::Bitmap& bitmap = texture.bitmap();
	if (bitmap.isEmpty()) return false;
	const std::uint32_t first = bitmap.get(0, 0);
	for (int y = 0; y < bitmap.height(); ++y) {
		for (int x = 0; x < bitmap.width(); ++x) {
			if (bitmap.get(x, y) != first) return true;
		}
	}
	return false;
}

// Installs the real HAL loader over assets/generated when it is present.
bool installAssets() {
	if (hal_files_init() != HAL_OK) return false;

	const std::string dir = std::string(SPD_SOURCE_DIR) + "/assets/generated";
	bool visible = hal_files_exists(dir.c_str()) == 1;
	if (!visible) {
		visible = hal_files_exists(
		              (dir + "/interfaces/chrome.png").c_str()) == 1;
	}
	if (!visible) {
		hal_files_shutdown();
		return false;
	}

	asset::setStageRoot(dir.c_str());
	utils::BitmapCache::installHalAssetLoader();
	return true;
}

// WndMessage is the smallest real window; the probe exposes the protected
// chrome/shadow the Window base built so the test can inspect their textures.
class ProbeWndMessage : public windows::WndMessage {
public:
	ProbeWndMessage() : WndMessage("Hi") {}

	const spd::Ref<noosa::NinePatch>& chromeForTest() const { return chrome; }
	const spd::Ref<spdn::effects::ShadowBox>& shadowForTest() const {
		return shadow;
	}
};

spd::Ref<noosa::Scene> g_scene;

spd::Ref<noosa::Scene> sceneFactory() {
	g_scene = spd::makeRef<noosa::Scene>();
	return g_scene;
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave67_window_atlases: all %d checks passed\n", g_checks);
	return 0;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	ui::uiAtlasResetForTest();
	noosa::Texture::clear();
	utils::BitmapCache::clear();

	// ------------------------------ 1: the window atlas registry

	for (const WindowAtlas& atlas : kWindowAtlases) {
		check(spd::compat::findAsset(atlas.name) != nullptr,
		      std::string(atlas.name) + " (" + atlas.sampledBy +
		          ") is in asset_manifest.h");
	}

	const ui::UiAtlasEntry* chromeEntry =
	    uiAtlasEntry(spdn::Assets::Interfaces::CHROME);
	check(chromeEntry != nullptr,
	      "interfaces/chrome.png is registered in UiAtlas");
	if (chromeEntry != nullptr) {
		check(chromeEntry->width == 128 && chromeEntry->height == 64,
		      "the window chrome atlas is the real 128x64 sheet");
	}

	// ------------------------------ 2: headless neutral fallbacks

	for (const WindowAtlas& atlas : kWindowAtlases) {
		const ui::UiAtlasEntry* entry = uiAtlasEntry(atlas.name);
		if (entry == nullptr) continue;

		const std::string name(atlas.name);
		const spd::Ref<noosa::Texture>& texture = ui::uiAtlas(atlas.name);
		check(texture != nullptr, name + " resolves a headless texture");
		if (texture == nullptr) continue;

		check(texture->width() == entry->width &&
		          texture->height() == entry->height,
		      name + " fallback has the real atlas dimensions");
		check(ui::uiAtlasIsFallback(atlas.name, texture),
		      name + " uses the documented UiAtlas fallback");
		check(!containsMagenta(*texture), name + " fallback is never magenta");
	}

	// The windows below need the noosa Game (screen size, cameras).
	noosa::Game game(sceneFactory, 480, 320);
	game.create();
	game.render();

	{
		ProbeWndMessage wnd;
		check(wnd.shadowForTest() != nullptr,
		      "a headless Window builds its drop shadow");
		if (wnd.shadowForTest() != nullptr) {
			const spd::Ref<noosa::Texture>& shadow =
			    wnd.shadowForTest()->texture();
			check(shadow == ui::uiAtlas(spdn::Assets::Interfaces::SHADOW),
			      "a headless Window shadow samples uiAtlas(shadow)");
			check(ui::uiAtlasIsFallback(spdn::Assets::Interfaces::SHADOW,
			                           shadow),
			      "the headless Window shadow is the UiAtlas fallback");
		}
		check(wnd.chromeForTest() != nullptr &&
		          wnd.chromeForTest()->texture() != nullptr,
		      "a headless Window still has a usable chrome NinePatch");
	}

	// ------------------------------ 3: late loader install

	bool assets = installAssets();
	if (!assets) {
		std::printf("note: staging dir absent; late-install checks SKIPPED\n");
	} else {
		for (const WindowAtlas& atlas : kWindowAtlases) {
			const ui::UiAtlasEntry* entry = uiAtlasEntry(atlas.name);
			if (entry == nullptr) continue;

			const std::string name(atlas.name);
			const spd::Ref<noosa::Texture>& texture = ui::uiAtlas(atlas.name);
			check(!ui::uiAtlasIsFallback(atlas.name, texture),
			      name + " upgrades after the late loader install");
			check(texture->width() == entry->width &&
			          texture->height() == entry->height,
			      name + " real texture has the registered dimensions");
			check(hasMultipleColors(*texture),
			      name + " real atlas contains actual art");
		}

		// A window built after the install samples the real atlases.
		{
			ProbeWndMessage wnd;
			check(wnd.shadowForTest() != nullptr &&
			          wnd.shadowForTest()->texture() ==
			              ui::uiAtlas(spdn::Assets::Interfaces::SHADOW),
			      "a post-install Window shadow samples the real shadow");
			check(wnd.shadowForTest() != nullptr &&
			          !ui::uiAtlasIsFallback(
			              spdn::Assets::Interfaces::SHADOW,
			              wnd.shadowForTest()->texture()),
			      "a post-install Window shadow is not the fallback");
			check(wnd.chromeForTest() != nullptr &&
			          wnd.chromeForTest()->texture() ==
			              ui::uiAtlas(spdn::Assets::Interfaces::CHROME),
			      "a post-install Window chrome samples the real "
			      "interfaces/chrome.png");
		}

		// WndJournal's catalog second icon through the retrying resolver.
		sprites::ItemSpriteSheet::initFromAssets();
		check(sprites::ItemSpriteSheet::Icons::film != nullptr,
		      "the item-icon film is built after the late install");
		const int icon = sprites::ItemSpriteSheet::Icons::RING_ACCURACY;
		const spd::Ref<noosa::Image> secondIcon =
		    windows::WndJournal::catalogSecondIcon(icon);
		check(secondIcon != nullptr,
		      "WndJournal builds a catalog second icon after the install");
		if (secondIcon != nullptr) {
			check(secondIcon->texture ==
			          ui::uiAtlas(spdn::Assets::Sprites::ITEM_ICONS),
			      "the second icon samples uiAtlas(item_icons)");
			check(!ui::uiAtlasIsFallback(spdn::Assets::Sprites::ITEM_ICONS,
			                            secondIcon->texture),
			      "the second icon is real art, not the fallback");
			const utils::RectF* const frame =
			    sprites::ItemSpriteSheet::Icons::film->get(icon);
			check(frame != nullptr &&
			          secondIcon->frame().left == frame->left &&
			          secondIcon->frame().top == frame->top &&
			          secondIcon->frame().right == frame->right &&
			          secondIcon->frame().bottom == frame->bottom,
			      "the second icon keeps the item-icon film frame");
		}
		check(windows::WndJournal::catalogSecondIcon(-1) == nullptr,
		      "no icon id means no second icon");
	}

	game.destroy();

	utils::BitmapCache::setLoader(nullptr);
	ui::uiAtlasResetForTest();
	noosa::Texture::clear();
	utils::BitmapCache::clear();
	if (assets) {
		asset::setStageRoot(nullptr);
		hal_files_shutdown();
	}

	return finish();
}
