// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .BlastParticle. See BlastParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/BlastParticle.h"

#include "game/com/watabou/noosa/Gizmo.h"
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
using watabou::utils::Random;

namespace {

// Java's anonymous Emitter.Factory (:29-40).
class BlastFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		BlastParticle* particle = nullptr;
		if (member) {
			particle = static_cast<BlastParticle*>(member.get());
		} else {
			spd::Ref<BlastParticle> fresh = spd::makeRef<BlastParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->reset(x, y);
	}

	bool lightMode() const override { return true; }
};

}  // namespace

// Static-lifetime singleton, like Java's class-initialised constant.
Emitter::Factory* BlastParticle::FACTORY = new BlastFactory();

// Java: public BlastParticle() (:42-46)
BlastParticle::BlastParticle() {
	color(0xEE7722);
	acc.set(0, +50);
}

// Java: public void reset( float x, float y ) (:46-56)
void BlastParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan = Random::Float();

	size_ = 8;
	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(3.1415926f);
	const float roll2 = Random::Float(32, 64);
	speed.polar(-roll1, roll2);
}

// Java: @Override public void update() (:58-61)
void BlastParticle::update() {
	Shrinking::update();
	am = left > 0.8f ? (1 - left) * 5 : 1;
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
