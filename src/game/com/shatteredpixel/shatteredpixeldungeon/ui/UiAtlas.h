// SPD-MCU -- port-only UI atlas resolver. See UiAtlas.cpp.
//
// WHAT THIS IS: the single place the UI layer turns an SPD asset name into a
// Texture. Every UI class that samples an interface/splash/sprite atlas goes
// through uiAtlas(), which is exactly Java's
//   TextureCache.get( Assets.<group>.<NAME> )
// call: the name is the exact path in src/compat/asset_manifest.h and the
// bitmap comes from BitmapCache (the HAL loader when the game installed it).
//
// HEADLESS FALLBACK CONTRACT: with no asset loader (or a missing/undecodable
// staged file) Texture::get() returns nullptr, exactly like Java's failed
// Pixmap decode. The UI keeps drawing then, but only with a neutral grey
// bitmap of the REAL Java atlas dimensions:
//   * grey is clearly a placeholder, never mistaken for art;
//   * it is never magenta -- magenta is the classic "missing texture" colour
//     and must not appear in the UI;
//   * the real dimensions keep every normalised UV rect / TextureFilm frame
//     Java-exact, so a later real load samples the same regions;
//   * entries whose alpha carries geometry (interfaces/shadow.png) keep
//     their transparent border (UiAtlasFallback::TRANSPARENT_BORDER) so a
//     NinePatch cannot paint outside the window it shadows.
//
// LATE LOADING: a failed lookup is never cached as final. uiAtlas() retries
// Texture::get() on every call until it succeeds, so installing the asset
// loader after a UI object was first built still upgrades all later objects
// instead of pinning the placeholder forever (the bug this helper fixes).
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// How a headless fallback is painted.
enum class UiAtlasFallback {
	// Every pixel is UI_ATLAS_FALLBACK (an opaque mid-grey).
	NEUTRAL_GREY,
	// Transparent one-pixel border, UI_ATLAS_FALLBACK interior. Used by
	// interfaces/shadow.png: a NinePatch samples its 1 px margin as the
	// stretched edge, and the real shadow is transparent there. An opaque
	// fallback would paint a solid 16 px block around every window.
	TRANSPARENT_BORDER,
};

// One atlas the UI samples: the exact asset_manifest.h path plus the real
// Java atlas dimensions the headless fallback reproduces.
struct UiAtlasEntry {
	const char* name;
	int width;
	int height;
	UiAtlasFallback fallback = UiAtlasFallback::NEUTRAL_GREY;
};

// Every UI atlas, in live-path order (HUD, indicators, menus, icons, splashes).
// Returns the table and, when `count` is non-null, its length.
const UiAtlasEntry* uiAtlasEntries(int* count = nullptr);

// The neutral headless fallback colour (opaque mid-grey). Never magenta.
constexpr std::uint32_t UI_ATLAS_FALLBACK = 0xFF808080u;

// Java: TextureCache.get( assetName ). Retries until the real atlas is
// available; returns the documented grey fallback meanwhile. `assetName` must
// be one of uiAtlasEntries().
const spd::Ref<watabou::noosa::Texture>& uiAtlas(const char* assetName);

// Port-only: true when `texture` is the headless fallback for `assetName`
// (tests use it to prove a real atlas replaced the placeholder).
bool uiAtlasIsFallback(const char* assetName,
                       const spd::Ref<watabou::noosa::Texture>& texture);

// Port-only: true for the classic missing-texture magenta (strong red and
// blue, no green), regardless of alpha. Tests pin that no fallback is this.
bool uiAtlasIsMagenta(std::uint32_t argb);

// Port-only: forget the resolved/fallback slots. The Texture and Bitmap
// caches are separate; a test that wants a clean slate clears those too
// (Texture::clear() + BitmapCache::clear()).
void uiAtlasResetForTest();

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
