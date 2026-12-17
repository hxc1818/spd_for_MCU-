// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Effects.
// See Effects.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Effects.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using watabou::noosa::Image;
using watabou::noosa::Texture;
using watabou::utils::RectF;

void Effects::setTexture(const spd::Ref<Texture>& effects) {
	effects_ = effects;
}

// Java: public static Image get( Type type ) (:40-76)
spd::Ref<Image> Effects::get(Type type) {
	// Java: Image icon = new Image( Assets.Effects.EFFECTS );
	// setTexture() overrides the sheet; otherwise the real asset is resolved
	// through the HAL asset loader (null headless, like Speck).
	return get(type, effects_ != nullptr
	                     ? effects_
	                     : Texture::get(Assets::Effects::EFFECTS));
}

spd::Ref<Image> Effects::get(Type type, const spd::Ref<Texture>& effects) {
	// Java: Image icon = new Image( Assets.Effects.EFFECTS );
	auto icon = spd::makeRef<Image>(effects);
	if (effects == nullptr) {
		return icon;
	}

	float u0 = 0.0f;
	float v0 = 0.0f;
	float u1 = 0.0f;
	float v1 = 0.0f;
	switch (type) {
	case Type::RIPPLE:
		effects->uvRect(0, 0, 16, 16, u0, v0, u1, v1);
		break;
	case Type::LIGHTNING:
		effects->uvRect(16, 0, 32, 8, u0, v0, u1, v1);
		break;
	case Type::WOUND:
		effects->uvRect(16, 8, 32, 16, u0, v0, u1, v1);
		break;
	case Type::EXCLAMATION:
		effects->uvRect(0, 16, 6, 25, u0, v0, u1, v1);
		break;
	case Type::CHAIN:
		effects->uvRect(6, 16, 11, 22, u0, v0, u1, v1);
		break;
	case Type::ETHEREAL_CHAIN:
		effects->uvRect(11, 16, 16, 22, u0, v0, u1, v1);
		break;
	case Type::DEATH_RAY:
		effects->uvRect(16, 16, 32, 24, u0, v0, u1, v1);
		break;
	case Type::LIGHT_RAY:
		effects->uvRect(16, 23, 32, 31, u0, v0, u1, v1);
		break;
	case Type::HEALTH_RAY:
		effects->uvRect(16, 30, 32, 38, u0, v0, u1, v1);
		break;
	}

	// Java: icon.frame( icon.texture.uvRect(...) )
	icon->frame(RectF(u0, v0, u1, v1));
	return icon;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
