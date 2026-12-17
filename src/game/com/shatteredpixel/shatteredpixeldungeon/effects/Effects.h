// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Effects
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Effects.java
//
// WHAT THIS IS: the effects-sheet frame accessor. Each Type names one
// sub-rectangle of the shared effects texture; get() returns an Image framed
// to exactly that rectangle, with the Java UV coordinates copied verbatim.
//
// ASSET SEAM (same pattern as Speck, FloatingText and SpellSprite): Assets is
// ported, so the no-argument get(Type) defaults to Assets.Effects.EFFECTS
// through Texture::get (the HAL asset loader at boot; empty headless).
// setTexture() still overrides the sheet; the two-argument overload takes an
// explicit sheet for callers that own one.
// No PNG decoder is involved here: any Texture of the right dimensions works,
// and the UV rects are normalised by the texture size exactly like
// SmartTexture.uvRect.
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

class Effects {
public:
	// Java: public enum Type { RIPPLE, LIGHTNING, WOUND, EXCLAMATION, CHAIN,
	//   ETHEREAL_CHAIN, DEATH_RAY, LIGHT_RAY, HEALTH_RAY }
	enum class Type {
		RIPPLE,
		LIGHTNING,
		WOUND,
		EXCLAMATION,
		CHAIN,
		ETHEREAL_CHAIN,
		DEATH_RAY,
		LIGHT_RAY,
		HEALTH_RAY
	};

	// Host seam: the effects sheet used by get(Type). Java reads
	// Assets.Effects.EFFECTS in get()'s `new Image(...)`.
	static void setTexture(const spd::Ref<watabou::noosa::Texture>& effects);

	// Java: public static Image get( Type type )
	static spd::Ref<watabou::noosa::Image> get(Type type);

	// The explicit-sheet overload (see the ASSET SEAM note).
	static spd::Ref<watabou::noosa::Image> get(
	    Type type, const spd::Ref<watabou::noosa::Texture>& effects);

private:
	inline static spd::Ref<watabou::noosa::Texture> effects_;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
