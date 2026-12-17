// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.TorchHalo
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   TorchHalo.java
//
// WHAT THIS IS: the flickering torch glow around a character. It fades in
// (phase 0 -> 1), then burns until putOut(), which fades it out (phase 1 ->
// -1) and removes it.
//
// REPRESENTATION: Java extends com.watabou.noosa.Halo, which is not ported in
// this tree. The port inlines Halo's state (RADIUS, radius, brightness and the
// procedurally generated radial texture -- see makeHaloTexture in the .cpp)
// into this Image subclass instead of creating a shared noosa/Halo that a
// later wave might also port. The documented fields keep their Java names.
//
// CharSprite exists now: update() anchors the halo on the sprite's scaled
// centre. detachTarget() is a port-only safety hook so a dying sprite is never
// dereferenced afterwards.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors { namespace sprites { class CharSprite; } }

namespace effects {

class TorchHalo : public watabou::noosa::Image {
public:
	// Java Halo.RADIUS (Halo.java, protected static final int RADIUS = 128).
	static constexpr int RADIUS = 128;

	// Java: public TorchHalo( CharSprite sprite ) (:32-38)
	explicit TorchHalo(actors::sprites::CharSprite* sprite);

	// Java: @Override public void update() (:40-61)
	void update() override;

	// Java: @Override public void draw() (:63-68)
	void draw() override;

	// Java: public void putOut() (:70-72)
	void putOut();

	// Port-only: drop the target pointer so a destroyed sprite cannot be read.
	void detachTarget() { target = nullptr; }

	// Java Halo.radius( float value ).
	void radius(float value);

protected:
	// Java Halo: protected float radius = RADIUS; protected float brightness = 1;
	float radius_ = static_cast<float>(RADIUS);
	float brightness = 1;

private:
	// Java: private CharSprite target; (:27)
	actors::sprites::CharSprite* target = nullptr;

	// Java: private float phase = 0; (:29)
	float phase = 0;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
