// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .ShaftParticle. See ShaftParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShaftParticle.h"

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

// Java's anonymous Emitter.Factory (:27-37).
class ShaftFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		ShaftParticle* particle = nullptr;
		if (member) {
			particle = static_cast<ShaftParticle*>(member.get());
		} else {
			spd::Ref<ShaftParticle> fresh = spd::makeRef<ShaftParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->reset(x, y);
	}

	bool lightMode() const override { return true; }
};

}  // namespace

Emitter::Factory* ShaftParticle::FACTORY = new ShaftFactory();

// Java: public ShaftParticle() (:34-39)
ShaftParticle::ShaftParticle() {
	lifespan = 1.2f;
	speed.set(0, -6);
}

// Java: public void reset( float x, float y ) (:43-52)
void ShaftParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	offs = -Random::Float(lifespan);
	left = lifespan - offs;
}

// Java: @Override public void update() (:54-63)
void ShaftParticle::update() {
	PixelParticle::update();

	float p = left / lifespan;
	am = p < 0.5f ? p : 1 - p;
	scale.x = (1 - p) * 4;
	scale.y = 16 + (1 - p) * 16;
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
