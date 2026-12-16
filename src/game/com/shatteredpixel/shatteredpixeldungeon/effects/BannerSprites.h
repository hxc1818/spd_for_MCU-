// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.effects
// .BannerSprites (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   BannerSprites.java
//
// WHAT THIS IS: the banner/title art atlas accessor. Each Type names one
// sub-rectangle of the shared banners texture; get() returns an Image framed
// to exactly that rectangle, with the Java UV coordinates copied verbatim.
//
// ASSETS: Java reads Assets.Interfaces.BANNERS directly. get(Type) resolves it
// through Texture::get (BitmapCache HAL loader); get(Type, Texture) stays for
// callers that already hold a texture (and for headless tests). No PNG decoder
// is involved here: any Texture of the right dimensions works, and the UV
// rects are normalised by the texture size exactly like SmartTexture.uvRect.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class BannerSprites {
public:
	// Java: public enum Type (:29-36) -- same values, same order.
	enum class Type {
		TITLE_PORT,
		TITLE_GLOW_PORT,
		TITLE_LAND,
		TITLE_GLOW_LAND,
		BOSS_SLAIN,
		GAME_OVER
	};

	// Java: public static Image get( Type type ) (:38-61).
	//
	// Returns a new Image over Assets.Interfaces.BANNERS framed to the UV
	// rect of `type`; the Image is empty when the sheet is unavailable.
	static spd::Ref<watabou::noosa::Image> get(Type type);

	// Host seam: same, over an explicit banners texture. The caller keeps the
	// texture alive through the Image's shared reference, exactly like Java's
	// SmartTexture cache.
	static spd::Ref<watabou::noosa::Image> get(
	    Type type, const spd::Ref<watabou::noosa::Texture>& banners);
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
