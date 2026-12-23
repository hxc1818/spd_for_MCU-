// Wave 77 lane D: HUD/buff/particle art wiring.
//
// WHAT THIS PINS
//  1. HUD ATLAS REGISTRY. The atlases the named HUD classes sample --
//     interfaces/status_pane.png, toolbar.png, icons.png, boss_hp.png,
//     buffs.png, large_buffs.png, hero_icons.png, talent_icons.png and
//     shadow.png -- are registered in UiAtlas at the real Java dimensions and
//     every name is an asset_manifest.h entry. A StatusPane built from that
//     registry samples status_pane.png for its HP/shield/DOT/exp bars, and a
//     BossHealthBar samples boss_hp.png at Java's exact bar/overlay/skull
//     rectangles (small and large HUD).
//  2. BUFF ICON LATE ADOPT. A BuffIcon built headlessly keeps the UiAtlas
//     stand-in, then refresh() adopts the real buffs atlas once the loader
//     appears; its 7x7 (small) / 16x16 (large) TextureFilm frame stays
//     Java-exact, and a later fallback never replaces the real sheet.
//  3. HERO/TALENT ICON GEOMETRY. HeroIcon(0) and TalentIcon(0) slice the real
//     128x256 and 512x128 sheets at Java's (0,0,16,16) cell.
//  4. ITEM SLOT OVERLAY. An identified PotionOfHealing in an ItemSlot has no
//     overlay icon while the item-icon sheet is missing; after the install the
//     slot draws sprites/item_icons.png at exactly the Icons film rectangle
//     for Java's POTION_HEALING id.
//  5. ICON ID BRIDGE. Icons::iconFor() returns Java's per-item icon ids
//     (ring/scroll/potion), and -1 for an item Java gives no icon and for a
//     null name.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_wave68_frontend_last_mile.cpp and
// tests/ui/test_wave67_effect_textures.cpp.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <utility>

#include "hal/hal.h"
#include "hal_stub.h"

#include "compat/asset_manifest.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/ArcaneResin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BossHealthBar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StatusPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/UiAtlas.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/BitmapCache.h"
#include "game/com/watabou/utils/RectF.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;
namespace utils = spd::game::com::watabou::utils;
namespace sprites = game::sprites;
namespace ui = game::ui;
namespace items = spd::game::com::shatteredpixel::shatteredpixeldungeon::items;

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
	if (std::fabs(got - want) > 1e-5f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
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
// cached textures, no UiAtlas slots and no item-icon film.
void clearAssetState() {
	ui::uiAtlasResetForTest();
	utils::BitmapCache::setLoader(nullptr);
	noosa::Texture::clear();
	utils::BitmapCache::clear();
	sprites::ItemSpriteSheet::Icons::film.reset();
}

const ui::UiAtlasEntry* entryFor(const char* name) {
	int count = 0;
	const ui::UiAtlasEntry* entries = ui::uiAtlasEntries(&count);
	for (int i = 0; i < count; ++i) {
		if (std::string(entries[i].name) == name) return &entries[i];
	}
	return nullptr;
}

// One texel-space source rectangle reconstructed from an Image's UV frame
// (the test_wave59_hud helper): the fallback atlas has the real dimensions, so
// the numbers are Java's with or without staged art.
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

// ------------------------------------------- 1: HUD atlas registry
void testHudAtlasRegistry() {
	clearAssetState();

	struct Expected {
		const char* name;
		int width;
		int height;
	};
	// The real PNG dimensions (docs/ASSETS.md / the Java asset tree).
	const Expected expected[] = {
	    {game::Assets::Interfaces::STATUS, 128, 128},
	    {game::Assets::Interfaces::TOOLBAR, 256, 32},
	    {game::Assets::Interfaces::ICONS, 256, 128},
	    {game::Assets::Interfaces::BOSSHP, 128, 64},
	    {game::Assets::Interfaces::BUFFS_SMALL, 128, 64},
	    {game::Assets::Interfaces::BUFFS_LARGE, 256, 128},
	    {game::Assets::Interfaces::HERO_ICONS, 128, 256},
	    {game::Assets::Interfaces::TALENT_ICONS, 512, 128},
	    {game::Assets::Interfaces::SHADOW, 4, 4},
	};

	for (const Expected& e : expected) {
		check(spd::compat::findAsset(e.name) != nullptr,
		      (std::string(e.name) + " is in asset_manifest.h").c_str());
		const ui::UiAtlasEntry* const entry = entryFor(e.name);
		check(entry != nullptr,
		      (std::string(e.name) + " is registered in UiAtlas").c_str());
		if (entry != nullptr) {
			checkEq(entry->width, e.width, "the fallback width is Java's");
			checkEq(entry->height, e.height, "the fallback height is Java's");
		}
	}

	// StatusPane samples status_pane.png for its bars (Java passes the same
	// asset to every Image/ NinePatch in the constructor).
	{
		ui::StatusPane pane(false);
		const ui::StatusPane::Bars bars = pane.bars();
		check(bars.hp != nullptr &&
		          bars.hp->texture == ui::uiAtlas(game::Assets::Interfaces::STATUS),
		      "StatusPane's HP bar samples interfaces/status_pane.png");
		check(bars.shield != nullptr &&
		          bars.shield->texture ==
		              ui::uiAtlas(game::Assets::Interfaces::STATUS),
		      "StatusPane's shield bar samples interfaces/status_pane.png");
		check(bars.exp != nullptr &&
		          bars.exp->texture ==
		              ui::uiAtlas(game::Assets::Interfaces::STATUS),
		      "StatusPane's exp bar samples interfaces/status_pane.png");
		pane.destroy();
	}
}

// ------------------------------------- 1b: BossHealthBar source frames
void testBossHealthBarFrames() {
	clearAssetState();

	const int savedInterface = game::SPDSettings::interfaceSize();

	// Small HUD (interfaceSize 0), Java BossHealthBar.java:80-92.
	game::SPDSettings::interfaceSize(0);
	{
		const spd::Ref<ui::BossHealthBar> bar = ui::BossHealthBar::create();
		const ui::BossHealthBar::Frames f = bar->frames();
		check(f.bar != nullptr &&
		          f.bar->texture ==
		              ui::uiAtlas(game::Assets::Interfaces::BOSSHP),
		      "BossHealthBar samples interfaces/boss_hp.png");
		check(sameRect(texRect(*f.bar), TexRect{0, 0, 64, 16}),
		      "small boss bar is (0,0,64,16)");
		check(sameRect(texRect(*f.shield), TexRect{71, 5, 47, 4}),
		      "small boss shield is (71,5,47,4)");
		check(sameRect(texRect(*f.hp), TexRect{71, 0, 47, 4}),
		      "small boss HP is (71,0,47,4)");
		check(sameRect(texRect(*f.dot), TexRect{71, 0, 47, 4}),
		      "small boss DOT is (71,0,47,4)");
		check(sameRect(texRect(*f.skull), TexRect{64, 0, 6, 6}),
		      "the no-boss skull fallback is (64,0,6,6)");
		bar->destroy();
	}

	// Large HUD (interfaceSize != 0).
	game::SPDSettings::interfaceSize(2);
	{
		const spd::Ref<ui::BossHealthBar> bar = ui::BossHealthBar::create();
		const ui::BossHealthBar::Frames f = bar->frames();
		check(sameRect(texRect(*f.bar), TexRect{0, 16, 128, 30}),
		      "large boss bar is (0,16,128,30)");
		check(sameRect(texRect(*f.shield), TexRect{0, 55, 96, 9}),
		      "large boss shield is (0,55,96,9)");
		check(sameRect(texRect(*f.hp), TexRect{0, 46, 96, 9}),
		      "large boss HP is (0,46,96,9)");
		check(sameRect(texRect(*f.dot), TexRect{0, 46, 96, 9}),
		      "large boss DOT is (0,46,96,9)");
		bar->destroy();
	}

	game::SPDSettings::interfaceSize(savedInterface);
}

// ------------------------------------------- 2: BuffIcon late adopt
void testBuffIconLateAdopt() {
	clearAssetState();

	// Headless: the constructor gets the UiAtlas stand-in and frames it.
	ui::BuffIcon small(19, false);
	check(ui::uiAtlasIsFallback(game::Assets::Interfaces::BUFFS_SMALL,
	                           small.texture),
	      "a headless BuffIcon holds the buffs stand-in");
	// Java: new TextureFilm( BUFFS_SMALL, 7, 7 ) over 128x64 -> 18 columns.
	// id 19 = (1, 1) -> (7,7)-(14,14).
	checkNear(small.frame().left, 7.0f / 128.0f, "small frame left");
	checkNear(small.frame().top, 7.0f / 64.0f, "small frame top");
	checkNear(small.frame().right, 14.0f / 128.0f, "small frame right");
	checkNear(small.frame().bottom, 14.0f / 64.0f, "small frame bottom");

	ui::BuffIcon large(19, true);
	check(ui::uiAtlasIsFallback(game::Assets::Interfaces::BUFFS_LARGE,
	                           large.texture),
	      "a headless large BuffIcon holds the large stand-in");
	// Java: new TextureFilm( BUFFS_LARGE, 16, 16 ) over 256x128 -> 16
	// columns. id 19 = (3, 1) -> (48,16)-(64,32).
	checkNear(large.frame().left, 48.0f / 256.0f, "large frame left");
	checkNear(large.frame().top, 16.0f / 128.0f, "large frame top");
	checkNear(large.frame().right, 64.0f / 256.0f, "large frame right");
	checkNear(large.frame().bottom, 32.0f / 128.0f, "large frame bottom");

	// Install the real sheets; the same instances upgrade on refresh().
	sheetSizes()[game::Assets::Interfaces::BUFFS_SMALL] = {128, 64};
	sheetSizes()[game::Assets::Interfaces::BUFFS_LARGE] = {256, 128};
	utils::BitmapCache::setLoader(&fakeLoader);

	small.refresh(19);
	check(small.texture ==
	          ui::uiAtlas(game::Assets::Interfaces::BUFFS_SMALL),
	      "BuffIcon adopts interfaces/buffs.png after a late install");
	check(!ui::uiAtlasIsFallback(game::Assets::Interfaces::BUFFS_SMALL,
	                            small.texture),
	      "the adopted buffs sheet is real art");
	checkNear(small.frame().left, 7.0f / 128.0f,
	          "the small frame stays Java-exact after the upgrade");

	large.refresh(19);
	check(large.texture ==
	          ui::uiAtlas(game::Assets::Interfaces::BUFFS_LARGE),
	      "large BuffIcon adopts interfaces/large_buffs.png");
	checkNear(large.frame().right, 64.0f / 256.0f,
	          "the large frame stays Java-exact after the upgrade");

	// A fallback must never replace a real sheet (the UiAtlas rule): drop the
	// loader and the caches, so uiAtlas hands out the stand-in again.
	clearAssetState();
	check(ui::uiAtlasIsFallback(game::Assets::Interfaces::BUFFS_SMALL,
	                           ui::uiAtlas(game::Assets::Interfaces::BUFFS_SMALL)),
	      "the cleared slot is the stand-in again");
	small.refresh(19);
	check(!ui::uiAtlasIsFallback(game::Assets::Interfaces::BUFFS_SMALL,
	                            small.texture),
	      "a stand-in never replaces the adopted real buffs sheet");
}

// ------------------------------- 3: HeroIcon / TalentIcon geometry
void testHeroAndTalentIconGeometry() {
	clearAssetState();

	sheetSizes()[game::Assets::Interfaces::HERO_ICONS] = {128, 256};
	sheetSizes()[game::Assets::Interfaces::TALENT_ICONS] = {512, 128};
	utils::BitmapCache::setLoader(&fakeLoader);

	// Java: new TextureFilm( HERO_ICONS, 16, 16 ); id 0 = (0,0)-(16,16).
	const spd::Ref<ui::HeroIcon> hero = spd::makeRef<ui::HeroIcon>(0);
	check(hero->texture ==
	          ui::uiAtlas(game::Assets::Interfaces::HERO_ICONS),
	      "HeroIcon samples interfaces/hero_icons.png");
	checkNear(hero->frame().right, 16.0f / 128.0f, "hero icon frame right");
	checkNear(hero->frame().bottom, 16.0f / 256.0f, "hero icon frame bottom");

	// Java: new TextureFilm( TALENT_ICONS, 16, 16 ); id 0 = (0,0)-(16,16).
	const spd::Ref<ui::TalentIcon> talent = spd::makeRef<ui::TalentIcon>(0);
	check(talent->texture ==
	          ui::uiAtlas(game::Assets::Interfaces::TALENT_ICONS),
	      "TalentIcon samples interfaces/talent_icons.png");
	checkNear(talent->frame().right, 16.0f / 512.0f, "talent icon frame right");
	checkNear(talent->frame().bottom, 16.0f / 128.0f, "talent icon frame bottom");
}

// ------------------------------------------- 4: ItemSlot overlay
class ProbeItemSlot : public ui::ItemSlot {
public:
	const spd::Ref<noosa::Image>& overlay() const { return itemIcon; }
};

void testItemSlotOverlay() {
	clearAssetState();

	const spd::Ref<game::items::potions::PotionOfHealing> potion =
	    spd::makeRef<game::items::potions::PotionOfHealing>();
	potion->identify(false);

	const spd::Ref<ProbeItemSlot> slot = spd::makeRef<ProbeItemSlot>();
	slot->init();
	slot->item(potion);

	// No item-icon sheet yet: Icons::ensureFilm() is null and the slot has no
	// overlay, exactly like a headless Java image that never got a texture.
	check(slot->overlay() == nullptr,
	      "no item overlay while the icon sheet is missing");

	sheetSizes()[game::Assets::Sprites::ITEM_ICONS] = {128, 64};
	utils::BitmapCache::setLoader(&fakeLoader);

	// Same item: item() refreshes the texts and the overlay icon.
	slot->item(potion);

	const spd::Ref<noosa::Image> overlay = slot->overlay();
	check(overlay != nullptr,
	      "the identified potion gets its overlay icon after the install");
	if (overlay != nullptr) {
		check(overlay->texture ==
		          ui::uiAtlas(game::Assets::Sprites::ITEM_ICONS),
		      "the overlay samples sprites/item_icons.png");

		// Java: itemIcon.frame( ItemSpriteSheet.Icons.film.get( item.icon ) ).
		const noosa::TextureFilm* const film =
		    sprites::ItemSpriteSheet::Icons::ensureFilm();
		const utils::RectF* const want =
		    film != nullptr
		        ? film->get(sprites::ItemSpriteSheet::Icons::POTION_HEALING)
		        : nullptr;
		check(want != nullptr, "POTION_HEALING has an icon frame");
		if (want != nullptr) {
			checkNear(overlay->frame().left, want->left,
			          "overlay frame left is the Java rect");
			checkNear(overlay->frame().top, want->top,
			          "overlay frame top is the Java rect");
			checkNear(overlay->frame().right, want->right,
			          "overlay frame right is the Java rect");
			checkNear(overlay->frame().bottom, want->bottom,
			          "overlay frame bottom is the Java rect");
			// assignIconRect( POTION_HEALING, 6, 7 ).
			checkNear(overlay->width, 6.0f, "the potion icon is 6px wide");
			checkNear(overlay->height, 7.0f, "the potion icon is 7px tall");
		}
	}
}

// ------------------------------------------- 5: icon id bridge
void testIconForBridge() {
	checkEq(sprites::ItemSpriteSheet::Icons::iconFor(
	            "com.shatteredpixel.shatteredpixeldungeon.items.potions."
	            "PotionOfHealing"),
	        sprites::ItemSpriteSheet::Icons::POTION_HEALING,
	        "PotionOfHealing maps to POTION_HEALING");
	checkEq(sprites::ItemSpriteSheet::Icons::iconFor(
	            "com.shatteredpixel.shatteredpixeldungeon.items.rings."
	            "RingOfMight"),
	        sprites::ItemSpriteSheet::Icons::RING_MIGHT,
	        "RingOfMight maps to RING_MIGHT");
	checkEq(sprites::ItemSpriteSheet::Icons::iconFor(
	            "com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	            "ScrollOfUpgrade"),
	        sprites::ItemSpriteSheet::Icons::SCROLL_UPGRADE,
	        "ScrollOfUpgrade maps to SCROLL_UPGRADE");
	checkEq(sprites::ItemSpriteSheet::Icons::iconFor(
	            "com.shatteredpixel.shatteredpixeldungeon.items.potions."
	            "exotic.PotionOfStormClouds"),
	        sprites::ItemSpriteSheet::Icons::POTION_STRMCLOUD,
	        "PotionOfStormClouds maps to POTION_STRMCLOUD");

	// Java assigns no icon to ArcaneResin, and a null name never matches.
	checkEq(sprites::ItemSpriteSheet::Icons::iconFor(
	            game::items::ArcaneResin().javaClassName()),
	        -1, "ArcaneResin has no Java icon id");
	checkEq(sprites::ItemSpriteSheet::Icons::iconFor(nullptr), -1,
	        "a null class name has no icon id");
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	testHudAtlasRegistry();
	testBossHealthBarFrames();
	testBuffIconLateAdopt();
	testHeroAndTalentIconGeometry();
	testItemSlotOverlay();
	testIconForBridge();

	clearAssetState();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave77 hud art: all %d checks passed\n", g_checks);
	return 0;
}
