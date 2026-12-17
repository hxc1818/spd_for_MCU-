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
// Java extends com.watabou.noosa.Halo, so the port does too (Halo is ported):
// the radial glow texture, RADIUS and radius()/alpha() bookkeeping come from
// the base class.
//
// CharSprite exists now: the constructor derives the radius from the sprite's
// scaled size and update() tracks its visibility and centre. detachTarget() is
// a port-only safety hook so a dying sprite is never dereferenced afterwards.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Halo.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors { namespace sprites { class CharSprite; } }

namespace effects {

class ShieldHalo : public watabou::noosa::Halo {
public:
	// Java: public ShieldHalo( CharSprite sprite ) (:31-47)
	explicit ShieldHalo(actors::sprites::CharSprite* sprite);

	// Java: @Override public void update() (:49-66)
	void update() override;

	// Java: @Override public void draw() (:68-73)
	void draw() override;

	// Java: public void putOut() (:75-77)
	void putOut();

	// Port-only: drop the target pointer so a destroyed sprite cannot be read.
	void detachTarget() { target = nullptr; }

private:
	// Java: private CharSprite target; (:27)
	actors::sprites::CharSprite* target = nullptr;

	// Java: private float phase; (:29)
	float phase = 0;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
