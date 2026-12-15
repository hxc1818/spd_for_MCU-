// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.ShieldHalo
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   ShieldHalo.java
//
// WHAT THIS IS: the purple halo around a character with a shield buff. It
// pulses (am/aa oscillate) and follows the target; putOut() collapses it.
//
// REPRESENTATION: like TorchHalo, Java extends the unported noosa.Halo, so the
// halo state is inlined into this Image subclass rather than creating a shared
// noosa/Halo.
//
// UNPORTED DEPENDENCY: sprites.CharSprite is not ported. The constructor's
// radius is derived from the sprite's size in Java; headless it is 0
// (documented). update()'s `visible = target.visible` and centre tracking
// refuse loudly when a sprite exists.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace sprites { class CharSprite; }

namespace effects {

class ShieldHalo : public watabou::noosa::Image {
public:
	// Java Halo.RADIUS (Halo.java, protected static final int RADIUS = 128).
	static constexpr int RADIUS = 128;

	// Java: public ShieldHalo( CharSprite sprite ) (:31-47)
	explicit ShieldHalo(sprites::CharSprite* sprite);

	// Java: @Override public void update() (:49-66)
	void update() override;

	// Java: @Override public void draw() (:68-73)
	void draw() override;

	// Java: public void putOut() (:75-77)
	void putOut();

	// Java Halo.radius( float value ).
	void radius(float value);

protected:
	// Java Halo: protected float radius = RADIUS; protected float brightness = 1;
	float radius_ = static_cast<float>(RADIUS);
	float brightness = 1;

private:
	// Java: private CharSprite target; (:27)
	sprites::CharSprite* target = nullptr;

	// Java: private float phase; (:29)
	float phase = 0;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
