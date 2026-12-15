// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .ElmoParticle. See ElmoParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ElmoParticle.h"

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
class ElmoFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		ElmoParticle* particle = nullptr;
		if (member) {
			particle = static_cast<ElmoParticle*>(member.get());
		} else {
			spd::Ref<ElmoParticle> fresh = spd::makeRef<ElmoParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->reset(x, y);
	}

	bool lightMode() const override { return true; }
};

}  // namespace

Emitter::Factory* ElmoParticle::FACTORY = new ElmoFactory();

// Java: public ElmoParticle() (:39-44)
ElmoParticle::ElmoParticle() {
	color(0x22EE66);
	lifespan = 0.6f;

	acc.set(0, -80);
}

// Java: public void reset( float x, float y ) (:46-56)
void ElmoParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan;

	size_ = 4;
	speed.set(0);
}

// Java: @Override public void update() (:58-63)
void ElmoParticle::update() {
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
