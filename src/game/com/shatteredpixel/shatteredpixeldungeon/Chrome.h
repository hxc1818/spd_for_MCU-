// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Chrome
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/Chrome.java
//
// WHAT THIS IS: the UI 9-patch style registry. Chrome::get(type) returns a
// NinePatch carrying the exact margins Chrome.java gives each interface
// style -- windows, buttons, toasts, tags, tabs and the blank overlay.
// Callers own the returned patch: as in Java every call constructs a fresh
// NinePatch, so sizing or flipping one caller's patch never disturbs another.
//
// REAL ATLAS: like Java, the patch slices one shared interfaces/chrome.png
// (Assets.Interfaces.CHROME) at the fixed source rectangles Chrome.java uses
// (:47-83), resolved through ui::uiAtlas() -- the retrying form of Java's
// TextureCache.get(). Chrome.java's 128x64 sheet has one region per style,
// and several styles share a region (TOAST_TR and GREY_BUTTON_TR are the same
// 9x9 slice; WINDOW/TAB_SET and TAB_SELECTED/TAB_UNSELECTED differ only by
// offset).
//
// HEADLESS FALLBACK: while UiAtlas has no real chrome.png (no asset loader
// installed, or the staged PNG is missing/corrupt) a deterministic procedural
// Bitmap/Texture per Type stands in: a border band exactly as thick as the
// 9-patch margins, a one-pixel rim and an interior fill. Those fallback
// textures are cached lazily by Type and dropped by resetCache(). A failed
// atlas lookup is never final: the next get() retries uiAtlas() and upgrades
// to the real sheet once it arrives.
//
// The procedural fallback is always at least marginHor + 2 by marginVer + 2,
// so every 9-slice region exists even for GEM (13px margins).
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/NinePatch.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

class Chrome {
public:
	// Java: public enum Type (:28-45) -- the same 16 styles, same order.
	enum class Type {
		TOAST,
		TOAST_TR,
		TOAST_TR_HEAVY,
		TOAST_WHITE,
		WINDOW,
		WINDOW_SILVER,
		RED_BUTTON,
		GREY_BUTTON,
		GREY_BUTTON_TR,
		TAG,
		GEM,
		SCROLL,
		TAB_SET,
		TAB_SELECTED,
		TAB_UNSELECTED,
		BLANK
	};

	// Java: public static NinePatch get( Type type ) (:47-84).
	//
	// Returns a new NinePatch over interfaces/chrome.png (or over the cached
	// procedural fallback when the asset is unavailable). Never null: Type is
	// a closed enum and every enumerator has a style, so the Java default
	// branch (:81-82) is unreachable here.
	static spd::Ref<spd::game::com::watabou::noosa::NinePatch> get(Type type);

	// Port-only: drop the cached procedural fallback textures; the next get()
	// rebuilds them. Live NinePatches keep their own shared reference to the
	// old textures, so nothing dangles. The real atlas is owned by UiAtlas
	// (uiAtlasResetForTest() drops that one).
	static void resetCache();
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
