// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .EnergyParticle. See EnergyParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/EnergyParticle.h"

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

// Java's anonymous Emitter.Factory (:27-37).
class EnergyFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		EnergyParticle* particle = nullptr;
		if (member) {
			particle = static_cast<EnergyParticle*>(member.get());
		} else {
			spd::Ref<EnergyParticle> fresh = spd::makeRef<EnergyParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->reset(x, y);
	}

	bool lightMode() const override { return true; }
};

}  // namespace

Emitter::Factory* EnergyParticle::FACTORY = new EnergyFactory();

// Java: public EnergyParticle() (:39-45)
EnergyParticle::EnergyParticle() {
	lifespan = 1.0f;
	color(0xFFFFAA);

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(PointF::PI2);
	const float roll2 = Random::Float(24, 32);
	speed.polar(roll1, roll2);
}

// Java: public void reset( float x, float y ) (:47-56)
void EnergyParticle::reset(float x, float y) {
	revive();

	left = lifespan;

	this->x = x - speed.x * lifespan;
	this->y = y - speed.y * lifespan;
}

// Java: @Override public void update() (:58-66)
void EnergyParticle::update() {
	PixelParticle::update();

	float p = left / lifespan;
	am = p < 0.5f ? p * p * 4 : (1 - p) * 2;
	size(Random::Float(5 * left / lifespan));
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
