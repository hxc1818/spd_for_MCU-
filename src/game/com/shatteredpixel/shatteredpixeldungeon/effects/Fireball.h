// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Fireball
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Fireball.java
//
// WHAT THIS IS: the looping fireball animation. Two instances alternate (the
// static `second` toggle): the second one is mirrored and starts half-way
// through the animation so two fireballs don't look identical.
//
// PORT NOTES
//   * The two sheets (tall for landscape, short for portrait) are resolved
//     through Texture::get( Assets::Effects::FIREBALL_TALL / FIREBALL_SHORT )
//     exactly like Java; setTextures() can still pre-inject them (TitleScene
//     does). With no sheet (headless) the fireball stays textureless like
//     Speck. The no-argument constructor keeps Java's alternate-instance
//     behaviour.
//   * `curAnim` and `curFrame` are MovieClip's protected fields in the port
//     (MovieClip.h), so the half-way offset is ported literally.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class Fireball : public watabou::noosa::MovieClip {
public:
	// Host seam: the two fireball sheets.
	static void setTextures(const spd::Ref<watabou::noosa::Texture>& tall,
	                        const spd::Ref<watabou::noosa::Texture>& shortSheet);

	// Java: public Fireball() (:30-33)
	Fireball();

	// Java: public Fireball(boolean second) (:35-65)
	explicit Fireball(bool isSecond);

private:
	// Java: private static boolean second = false; (:27)
	inline static bool second = false;

	inline static spd::Ref<watabou::noosa::Texture> tallTexture_;
	inline static spd::Ref<watabou::noosa::Texture> shortTexture_;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
