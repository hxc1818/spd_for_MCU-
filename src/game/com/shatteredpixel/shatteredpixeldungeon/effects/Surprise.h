// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Surprise
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Surprise.java
//
// WHAT THIS IS: the exclamation mark that pops over a surprised character. It
// stretches vertically while fading over one second; the static hit() helpers
// recycle an instance from the target's sprite group.
//
// PORT NOTES
//   * hit() is the Wound::hit pattern: it recycles a Surprise out of the target
//     sprite's parent group and brings it to the front. Headless (no sprite or
//     no parent) it keeps Java's null guards and does nothing; Java NPEs.
//   * The effects sheet defaults to Assets.Effects.EFFECTS (Effects::get);
//     Effects::setTexture still overrides it.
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

class Surprise : public watabou::noosa::Image {
public:
	// Java: public Surprise() (:36-39)
	Surprise();

	// Java: public void reset( int p ) (:41-49)
	void reset(int p);
	// Java: public void reset( Visual v ) (:51-57)
	void reset(watabou::noosa::Visual& v);

	// Java: @Override public void update() (:59-72)
	void update() override;

	// Java: public static void hit( Char ch ) (:74-76)
	static void hit(actors::Char& ch);
	// Java: public static void hit( Char ch, float angle ) (:78-86)
	static void hit(actors::Char& ch, float angle);
	// Java: public static void hit( int pos ) (:88-90)
	static void hit(int pos);
	// Java: public static void hit( int pos, float angle ) (:92-99)
	static void hit(int pos, float angle);

private:
	// Port-only: re-copy Java's constructor state (effects sheet and origin)
	// when a recycled instance is reset. The sheet is late-loading, so a
	// Surprise built before the asset install must not keep sampling the old
	// (or null) texture forever.
	void refreshTexture();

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
