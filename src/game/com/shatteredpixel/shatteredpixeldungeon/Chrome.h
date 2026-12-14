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
// ASSET SEAM: Java slices one shared chrome.png at fixed source rectangles.
// The PNG pipeline is not ported yet, so the port generates a deterministic
// procedural placeholder Bitmap/Texture per Type instead: a border band
// exactly as thick as the 9-patch margins, a one-pixel rim and an interior
// fill. Textures are cached lazily by Type and dropped by resetCache().
// Replacing the placeholder builder with a PNG decoder later changes no
// caller -- the margins are the contract and are copied verbatim from
// Chrome.java (:47-83), including the asymmetric SCROLL (5,11,5,11) and
// TAB_* (3,7,3,5) patches and the zero-margin BLANK.
//
// The procedural texture is always at least marginHor + 2 by marginVer + 2,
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
	// Returns a new NinePatch over the cached texture for `type`. Never null:
	// Type is a closed enum and every enumerator has a style, so the Java
	// default branch (:81-82) is unreachable here.
	static spd::Ref<spd::game::com::watabou::noosa::NinePatch> get(Type type);

	// Port-only: drop the cached placeholder textures; the next get()
	// rebuilds them. Live NinePatches keep their own shared reference to the
	// old textures, so nothing dangles.
	static void resetCache();
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
