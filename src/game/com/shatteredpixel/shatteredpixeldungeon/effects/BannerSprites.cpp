// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.effects
// .BannerSprites (SPN v4.0.3). See BannerSprites.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BannerSprites.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

// Java: Image icon = new Image( Assets.Interfaces.BANNERS ); (:39)
spd::Ref<watabou::noosa::Image> BannerSprites::get(Type type) {
	return get(type, watabou::noosa::Texture::get(Assets::Interfaces::BANNERS));
}

spd::Ref<watabou::noosa::Image> BannerSprites::get(
    Type type, const spd::Ref<watabou::noosa::Texture>& banners) {
	auto icon = spd::makeRef<watabou::noosa::Image>(banners);
	if (banners == nullptr) {
		return icon;
	}

	// Java: icon.texture.uvRect( ... ) -- texel coordinates normalised by the
	// texture size. Image::frame then keeps that UV rect and derives the
	// scaled width/height from it, exactly like Image.frame(RectF) in Java.
	float u0 = 0.0f;
	float v0 = 0.0f;
	float u1 = 0.0f;
	float v1 = 0.0f;
	switch (type) {
	case Type::TITLE_PORT:
		banners->uvRect(0, 0, 139, 100, u0, v0, u1, v1);
		break;
	case Type::TITLE_GLOW_PORT:
		banners->uvRect(139, 0, 278, 100, u0, v0, u1, v1);
		break;
	case Type::TITLE_LAND:
		banners->uvRect(0, 100, 240, 157, u0, v0, u1, v1);
		break;
	case Type::TITLE_GLOW_LAND:
		banners->uvRect(240, 100, 480, 157, u0, v0, u1, v1);
		break;
	case Type::BOSS_SLAIN:
		banners->uvRect(0, 157, 127, 225, u0, v0, u1, v1);
		break;
	case Type::GAME_OVER:
		banners->uvRect(128, 157, 256, 192, u0, v0, u1, v1);
		break;
	}

	icon->frame(watabou::utils::RectF(u0, v0, u1, v1));
	return icon;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
