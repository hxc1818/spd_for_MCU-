// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .WoolParticle. See WoolParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/WoolParticle.h"

#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/utils/ColorMath.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {
namespace particles {

using watabou::noosa::Gizmo;
using watabou::noosa::particles::Emitter;
using watabou::utils::ColorMath;
using watabou::utils::Random;

namespace {

// Java's anonymous Emitter.Factory (:27-33).
class WoolFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		WoolParticle* particle = nullptr;
		if (member) {
			particle = static_cast<WoolParticle*>(member.get());
		} else {
			spd::Ref<WoolParticle> fresh = spd::makeRef<WoolParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->reset(x, y);
	}
};

}  // namespace

Emitter::Factory* WoolParticle::FACTORY = new WoolFactory();

// Java: public WoolParticle() (:35-40)
WoolParticle::WoolParticle() {
	color(ColorMath::random(0x999999, 0xEEEEE0));

	acc.set(0, -40);
}

// Java: public void reset( float x, float y ) (:42-53)
void WoolParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan = Random::Float(0.6f, 1.0f);
	size_ = 5;

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(-10, +10);
	const float roll2 = Random::Float(-10, +10);
	speed.set(roll1, roll2);
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
