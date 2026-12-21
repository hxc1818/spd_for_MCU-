// Frontend placeholder sweep: every UI atlas must be the real Java art when
// the staged assets are available, and every headless fallback must be a
// clearly-neutral grey -- never the classic missing-texture magenta.
//
// WHAT THIS PINS
//  1. REGISTRY. UiAtlas registers every atlas the UI layer samples, and every
//     registered name is a real entry in src/compat/asset_manifest.h (the
//     committed index, so this holds even with no staged binaries).
//  2. HEADLESS FALLBACK. With no asset loader every entry resolves a texture
//     of the REAL Java atlas dimensions painted with the documented neutral
//     UI_ATLAS_FALLBACK: flat mid-grey, or (interfaces/shadow.png, whose alpha
//     is geometry) a transparent 1 px border around that grey. The colour is
//     asserted non-magenta (every pixel is checked with uiAtlasIsMagenta()).
//  3. REAL ATLAS AFTER A MISS. Installing the HAL loader later upgrades the
//     same entries: no fallback is cached forever. With assets/generated
//     staged, each texture has the real dimensions, is not the fallback,
//     contains actual art (more than one colour), and sampled pixels equal the
//     pixels the asset pipeline decodes from the staged PNG.
//  4. LIVE-PATH CLASSES. Representative UI classes built after the upgrade
//     (Icons, ChangeIcons, BuffIcon, HeroIcon, TalentIcon) sample those same
//     real textures, so the fix reaches the objects the game draws.
//
// Asset-dependent checks are skipped (with a note) when the binary staging
// tree is absent; the fallback and manifest checks always run.

#include <cstdio>
#include <string>

#include "hal/asset_io.h"
#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/UiAtlas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/ChangeIcons.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/BitmapCache.h"

namespace {

namespace spdn =
    spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;
namespace utils = spd::game::com::watabou::utils;
namespace ui = spdn::ui;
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

// True when `texture` is the fallback the entry documents: flat grey, or a
// transparent 1 px border around a grey interior (the shadow's alpha shape).
bool isDocumentedFallback(const ui::UiAtlasEntry& entry,
                          const noosa::Texture& texture) {
	const noosa::Bitmap& bitmap = texture.bitmap();
	for (int y = 0; y < bitmap.height(); ++y) {
		for (int x = 0; x < bitmap.width(); ++x) {
			const bool border = x == 0 || y == 0 ||
			                    x == bitmap.width() - 1 ||
			                    y == bitmap.height() - 1;
			const std::uint32_t want =
			    entry.fallback == ui::UiAtlasFallback::TRANSPARENT_BORDER &&
			            border
			        ? 0u
			        : ui::UI_ATLAS_FALLBACK;
			if (bitmap.get(x, y) != want) return false;
		}
	}
	return true;
}

// True when at least two pixels differ (the fallback is one flat colour).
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
		              (dir + "/interfaces/icons.png").c_str()) == 1;
	}
	if (!visible) {
		hal_files_shutdown();
		return false;
	}

	asset::setStageRoot(dir.c_str());
	utils::BitmapCache::installHalAssetLoader();
	return true;
}

// 1 + 2: the registry and the neutral headless fallbacks.
void checkRegistryAndFallbacks() {
	utils::BitmapCache::setLoader(nullptr);
	noosa::Texture::clear();
	utils::BitmapCache::clear();
	ui::uiAtlasResetForTest();

	int count = 0;
	const ui::UiAtlasEntry* entries = ui::uiAtlasEntries(&count);
	check(entries != nullptr && count > 0, "the UI atlas registry is populated");
	check(!ui::uiAtlasIsMagenta(ui::UI_ATLAS_FALLBACK),
	      "the documented fallback colour is not magenta");

	for (int i = 0; i < count; ++i) {
		const ui::UiAtlasEntry& entry = entries[i];

		const std::string name(entry.name);

		// The name must exist in the committed manifest, loader or not.
		check(spd::compat::findAsset(entry.name) != nullptr,
		      name + " is in asset_manifest.h");

		const spd::Ref<noosa::Texture>& texture = ui::uiAtlas(entry.name);
		check(texture != nullptr, name + " resolves a headless texture");
		if (texture == nullptr) continue;

		check(texture->width() == entry.width &&
		          texture->height() == entry.height,
		      name + " fallback has the real atlas dimensions");
		check(ui::uiAtlasIsFallback(entry.name, texture),
		      name + " uses the documented fallback");

		// The bitmap is the documented neutral shape: no magenta anywhere.
		check(isDocumentedFallback(entry, *texture),
		      name + " fallback is the documented neutral stand-in");
		bool magenta = false;
		const noosa::Bitmap& bitmap = texture->bitmap();
		for (int y = 0; y < bitmap.height() && !magenta; ++y) {
			for (int x = 0; x < bitmap.width(); ++x) {
				if (ui::uiAtlasIsMagenta(bitmap.get(x, y))) {
					magenta = true;
					break;
				}
			}
		}
		check(!magenta, name + " fallback has no magenta pixel");
	}
}

// 3: installing the loader after a miss upgrades every entry to the real art.
void checkRealAtlasesAfterLateInstall() {
	if (!installAssets()) {
		std::printf("note: staging dir absent; real-atlas checks SKIPPED\n");
		return;
	}

	int count = 0;
	const ui::UiAtlasEntry* entries = ui::uiAtlasEntries(&count);
	for (int i = 0; i < count; ++i) {
		const ui::UiAtlasEntry& entry = entries[i];
		if (!asset::assetExists(entry.name)) {
			std::printf("note: %s not staged; skipped\n", entry.name);
			continue;
		}

		const spd::Ref<noosa::Texture>& texture = ui::uiAtlas(entry.name);
		check(texture != nullptr, entry.name);
		if (texture == nullptr) continue;

		check(!ui::uiAtlasIsFallback(entry.name, texture),
		      "a late install replaces the fallback");
		check(texture->width() == entry.width &&
		          texture->height() == entry.height,
		      "the real atlas has the registered dimensions");
		check(hasMultipleColors(*texture),
		      "the real atlas contains actual art, not one flat colour");

		// Prove it is the staged PNG, not some other image: compare a
		// deterministic sample against the asset pipeline's decode.
		asset::Image decoded;
		if (asset::loadPng(entry.name, decoded) != asset::Status::Ok) {
			check(false, "the staged PNG decodes through the asset pipeline");
			continue;
		}
		check(decoded.width == entry.width &&
		          decoded.height == entry.height,
		      "the staged PNG matches the registered dimensions");
		const noosa::Bitmap& bitmap = texture->bitmap();
		const int xs[3] = {0, entry.width / 2, entry.width - 1};
		const int ys[3] = {0, entry.height / 2, entry.height - 1};
		bool same = true;
		for (int yi = 0; yi < 3; ++yi) {
			for (int xi = 0; xi < 3; ++xi) {
				const int x = xs[xi];
				const int y = ys[yi];
				if (bitmap.get(x, y) !=
				    decoded.pixels[static_cast<std::size_t>(y) *
				                       static_cast<std::size_t>(decoded.width) +
				                   static_cast<std::size_t>(x)]) {
					same = false;
				}
			}
		}
		check(same, "the UI texture is the staged PNG's pixels");
	}
}

// 4: the classes on the live path sample the resolved atlases.
void checkLivePathClasses() {
	if (!utils::BitmapCache::hasLoader()) {
		std::printf("note: no asset loader; live-path class checks SKIPPED\n");
		return;
	}

	const spd::Ref<noosa::Image> icon = ui::get(ui::Icons::ENTER);
	check(icon != nullptr && icon->texture == ui::uiAtlas(spdn::Assets::Interfaces::ICONS),
	      "Icons samples interfaces/icons.png");

	const spd::Ref<noosa::Image> change =
	    ui::changelist::get(ui::changelist::ChangeIcons::V40_BARKSKIN);
	check(change != nullptr &&
	          change->texture ==
	              ui::uiAtlas(spdn::Assets::Interfaces::CHANGE_ICONS),
	      "ChangeIcons samples interfaces/change_icons.png");

	const spd::Ref<ui::BuffIcon> buff = spd::makeRef<ui::BuffIcon>(0, false);
	check(buff->texture == ui::uiAtlas(spdn::Assets::Interfaces::BUFFS_SMALL),
	      "BuffIcon samples interfaces/buffs.png");

	const spd::Ref<ui::HeroIcon> hero = spd::makeRef<ui::HeroIcon>(0);
	check(hero->texture == ui::uiAtlas(spdn::Assets::Interfaces::HERO_ICONS),
	      "HeroIcon samples interfaces/hero_icons.png");

	const spd::Ref<ui::TalentIcon> talent = spd::makeRef<ui::TalentIcon>(0);
	check(talent->texture == ui::uiAtlas(spdn::Assets::Interfaces::TALENT_ICONS),
	      "TalentIcon samples interfaces/talent_icons.png");
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	checkRegistryAndFallbacks();
	checkRealAtlasesAfterLateInstall();
	checkLivePathClasses();

	utils::BitmapCache::setLoader(nullptr);
	ui::uiAtlasResetForTest();
	noosa::Texture::clear();
	utils::BitmapCache::clear();
	asset::setStageRoot(nullptr);
	hal_files_shutdown();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("frontend_placeholders: all %d checks passed\n", g_checks);
	return 0;
}
