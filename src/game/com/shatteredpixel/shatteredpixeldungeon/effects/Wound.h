// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Wound
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Wound.java
//
// WHAT THIS IS: the red slash drawn when a character is hit. It expands and
// fades over one second; the static hit() helpers recycle an instance from the
// target's sprite group and place it either on the char's sprite or on a tile.
//
// UNPORTED DEPENDENCIES
//   * sprites.CharSprite is not ported. hit(Char&) / hit(int) keep Java's null
//     guards, and when a sprite actually exists they refuse loudly instead of
//     pretending to animate it (the repo-wide policy for sprite tails, see
//     Char.h). With the headless null sprite they are no-ops.
//   * Assets is not ported: the effects sheet comes from Effects::setTexture
//     (Effects.h), so the constructor keeps Java's no-argument signature.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Visual.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors { class Char; }

namespace effects {

class Wound : public watabou::noosa::Image {
public:
	// Java: public Wound() (:36-41)
	Wound();

	// Java: public void reset( int p ) (:43-50)
	void reset(int p);
	// Java: public void reset( Visual v ) (:52-58)
	void reset(watabou::noosa::Visual& v);

	// Java: @Override public void update() (:60-71)
	void update() override;

	// Java: public static void hit( Char ch ) (:73-75)
	static void hit(actors::Char& ch);
	// Java: public static void hit( Char ch, float angle ) (:77-85)
	static void hit(actors::Char& ch, float angle);
	// Java: public static void hit( int pos ) (:87-89)
	static void hit(int pos);
	// Java: public static void hit( int pos, float angle ) (:91-98)
	static void hit(int pos, float angle);

private:
	// Java: private static final float TIME_TO_FADE = 1f; (:28)
	static constexpr float TIME_TO_FADE = 1.0f;

	// Java: private float time; (:30)
	float time = 0;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
