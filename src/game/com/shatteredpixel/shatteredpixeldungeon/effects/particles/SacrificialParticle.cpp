// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .SacrificialParticle. See SacrificialParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SacrificialParticle.h"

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
class SacrificialFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		SacrificialParticle* particle = nullptr;
		if (member) {
			particle = static_cast<SacrificialParticle*>(member.get());
		} else {
			spd::Ref<SacrificialParticle> fresh =
			    spd::makeRef<SacrificialParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->reset(x, y);
	}

	bool lightMode() const override { return true; }
};

}  // namespace

Emitter::Factory* SacrificialParticle::FACTORY = new SacrificialFactory();

// Java: public SacrificialParticle() (:39-44)
SacrificialParticle::SacrificialParticle() {
	color(0x4488EE);
	lifespan = 0.6f;

	acc.set(0, -100);
}

// Java: public void reset( float x, float y ) (:46-56)
void SacrificialParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y - 4;

	left = lifespan;

	size_ = 4;
	speed.set(0);
}

// Java: @Override public void update() (:58-63)
void SacrificialParticle::update() {
	Shrinking::update();
	float p = left / lifespan;
	am = p > 0.75f ? (1 - p) * 4 : 1;
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
