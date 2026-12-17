// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .SmokeParticle. See SmokeParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SmokeParticle.h"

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

enum class SmokeKind { PLAIN, SPEW };

// Java's two anonymous factories (:27-41).
class SmokeFactory : public Emitter::Factory {
public:
	explicit SmokeFactory(SmokeKind kind) : kind_(kind) {}

	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		SmokeParticle* particle = nullptr;
		if (member) {
			particle = static_cast<SmokeParticle*>(member.get());
		} else {
			spd::Ref<SmokeParticle> fresh = spd::makeRef<SmokeParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		if (kind_ == SmokeKind::PLAIN) {
			particle->reset(x, y);
		} else {
			particle->resetSpew(x, y);
		}
	}

private:
	SmokeKind kind_;
};

}  // namespace

Emitter::Factory* SmokeParticle::FACTORY = new SmokeFactory(SmokeKind::PLAIN);
Emitter::Factory* SmokeParticle::SPEW = new SmokeFactory(SmokeKind::SPEW);

// Java: public SmokeParticle() (:43-47)
SmokeParticle::SmokeParticle() {
	color(0x222222);

	acc.set(0, -40);
}

// Java: public void reset( float x, float y ) (:49-59)
void SmokeParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan = Random::Float(0.6f, 1.0f);
	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(-4, +4);
	const float roll2 = Random::Float(-8, +8);
	speed.set(roll1, roll2);
}

// Java: public void resetSpew( float x, float y ) (:61-72)
void SmokeParticle::resetSpew(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	acc.set(-40, 40);

	left = lifespan = Random::Float(0.6f, 1.0f);
	// Java evaluates the arguments left to right; sequence the draws.
	const float roll3 = Random::Float(PointF::PI * 1.7f, PointF::PI * 1.8f);
	const float roll4 = Random::Float(30, 60);
	speed.polar(roll3, roll4);
}

// Java: @Override public void update() (:74-81)
void SmokeParticle::update() {
	PixelParticle::update();

	float p = left / lifespan;
	am = p > 0.8f ? 2 - 2 * p : p * 0.5f;
	size(16 - p * 8);
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
