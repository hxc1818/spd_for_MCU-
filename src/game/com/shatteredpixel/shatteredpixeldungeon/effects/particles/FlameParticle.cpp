// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .FlameParticle. See FlameParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlameParticle.h"

#include "game/com/watabou/noosa/Gizmo.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {
namespace particles {

using watabou::noosa::Gizmo;
using watabou::noosa::particles::Emitter;

namespace {

// Java's anonymous Emitter.Factory (:27-37).
class FlameFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		FlameParticle* particle = nullptr;
		if (member) {
			particle = static_cast<FlameParticle*>(member.get());
		} else {
			spd::Ref<FlameParticle> fresh = spd::makeRef<FlameParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->reset(x, y);
	}

	bool lightMode() const override { return true; }
};

}  // namespace

Emitter::Factory* FlameParticle::FACTORY = new FlameFactory();

// Java: public FlameParticle() (:39-44)
FlameParticle::FlameParticle() {
	color(0xEE7722);
	lifespan = 0.6f;

	acc.set(0, -80);
}

// Java: public void reset( float x, float y ) (:46-56)
void FlameParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan;

	size_ = 4;
	speed.set(0);
}

// Java: @Override public void update() (:58-63)
void FlameParticle::update() {
	Shrinking::update();
	float p = left / lifespan;
	am = p > 0.8f ? (1 - p) * 5 : 1;
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
