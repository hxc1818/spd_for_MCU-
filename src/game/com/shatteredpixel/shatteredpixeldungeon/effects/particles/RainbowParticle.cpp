// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .RainbowParticle. See RainbowParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/RainbowParticle.h"

#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/utils/PointF.h"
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
using watabou::utils::PointF;
using watabou::utils::Random;

namespace {

// Java's anonymous Emitter.Factory BURST (:31-40).
class RainbowBurstFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		RainbowParticle* particle = nullptr;
		if (member) {
			particle = static_cast<RainbowParticle*>(member.get());
		} else {
			spd::Ref<RainbowParticle> fresh = spd::makeRef<RainbowParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->resetBurst(x, y);
	}

	bool lightMode() const override { return true; }
};

}  // namespace

Emitter::Factory* RainbowParticle::BURST = new RainbowBurstFactory();

// Java: public RainbowParticle() (:43-47)
RainbowParticle::RainbowParticle() {
	color(Random::Int(0x1000000));
	lifespan = 0.5f;
}

// Java: public void reset( float x, float y ) (:50-60)
void RainbowParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(-5, +5);
	const float roll2 = Random::Float(-5, +5);
	speed.set(roll1, roll2);

	left = lifespan;
}

// Java: public void resetBurst( float x, float y ) (:62-72)
void RainbowParticle::resetBurst(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll3 = Random::Float(PointF::PI2);
	const float roll4 = Random::Float(16, 32);
	speed.polar(roll3, roll4);

	left = lifespan;
}

// Java: @Override public void update() (:74-79)
void RainbowParticle::update() {
	PixelParticle::update();
	// alpha: 1 -> 0; size: 1 -> 5
	size(5 - (am = left / lifespan) * 4);
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
