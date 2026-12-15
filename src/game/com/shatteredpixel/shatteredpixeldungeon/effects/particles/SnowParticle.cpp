// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .SnowParticle. See SnowParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SnowParticle.h"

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

// Java's anonymous Emitter.Factory (:27-33).
class SnowFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		SnowParticle* particle = nullptr;
		if (member) {
			particle = static_cast<SnowParticle*>(member.get());
		} else {
			spd::Ref<SnowParticle> fresh = spd::makeRef<SnowParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->reset(x, y);
	}
};

}  // namespace

Emitter::Factory* SnowParticle::FACTORY = new SnowFactory();

// Java: public SnowParticle() (:35-39)
SnowParticle::SnowParticle() {
	speed.set(0, Random::Float(5, 8));
	lifespan = 1.2f;
}

// Java: public void reset( float x, float y ) (:41-48)
void SnowParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y - speed.y * lifespan;

	left = lifespan;
}

// Java: @Override public void update() (:50-55)
void SnowParticle::update() {
	PixelParticle::update();
	float p = left / lifespan;
	am = (p < 0.5f ? p : 1 - p) * 1.5f;
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
