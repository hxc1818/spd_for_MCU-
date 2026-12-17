// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .BloodParticle. See BloodParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/BloodParticle.h"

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

// Java's anonymous Emitter.Factory FACTORY (:29-35).
class BloodFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		BloodParticle* particle = nullptr;
		if (member) {
			particle = static_cast<BloodParticle*>(member.get());
		} else {
			spd::Ref<BloodParticle> fresh = spd::makeRef<BloodParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->reset(x, y);
	}
};

// Java's anonymous Emitter.Factory BURST (:37-45).
class BloodBurstFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		BloodParticle* particle = nullptr;
		if (member) {
			particle = static_cast<BloodParticle*>(member.get());
		} else {
			spd::Ref<BloodParticle> fresh = spd::makeRef<BloodParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->resetBurst(x, y);
	}

	bool lightMode() const override { return true; }
};

}  // namespace

Emitter::Factory* BloodParticle::FACTORY = new BloodFactory();
Emitter::Factory* BloodParticle::BURST = new BloodBurstFactory();

// Java: public BloodParticle() (:47-51)
BloodParticle::BloodParticle() {
	color(0xCC0000);
	lifespan = 0.8f;

	acc.set(0, +40);
}

// Java: public void reset( float x, float y ) (:53-64)
void BloodParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan;

	size_ = 4;
	speed.set(0);
}

// Java: public void resetBurst( float x, float y ) (:66-76)
void BloodParticle::resetBurst(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(PointF::PI2);
	const float roll2 = Random::Float(16, 32);
	speed.polar(roll1, roll2);
	size_ = 5;

	left = 0.5f;
}

// Java: @Override public void update() (:78-83)
void BloodParticle::update() {
	Shrinking::update();
	float p = left / lifespan;
	am = p > 0.6f ? (1 - p) * 2.5f : 1;
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
