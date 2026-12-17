// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .ChallengeParticle. See ChallengeParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ChallengeParticle.h"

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

// Java's anonymous Emitter.Factory (:28-38). lightMode() stays false (the
// explicit override returns false, which is also the base default).
class ChallengeFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		ChallengeParticle* particle = nullptr;
		if (member) {
			particle = static_cast<ChallengeParticle*>(member.get());
		} else {
			spd::Ref<ChallengeParticle> fresh =
			    spd::makeRef<ChallengeParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->reset(x, y);
	}

	bool lightMode() const override { return false; }
};

}  // namespace

Emitter::Factory* ChallengeParticle::FACTORY = new ChallengeFactory();

// Java: public ChallengeParticle() (:40-45)
ChallengeParticle::ChallengeParticle() {
	lifespan = 0.6f;

	color(0xFF0000);
}

// Java: public void reset( float x, float y) (:47-58)
void ChallengeParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan;
	size_ = 8;

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(-8, +8);
	const float roll2 = Random::Float(-16, -32);
	speed.set(roll1, roll2);
}

// Java: @Override public void update() (:60-65)
void ChallengeParticle::update() {
	Shrinking::update();

	am = 1 - left / lifespan;
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
