// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .WebParticle. See WebParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/WebParticle.h"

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

// Java's anonymous Emitter.Factory (:27-36): three strands per emit.
class WebFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		for (int i = 0; i < 3; i++) {
			spd::Ref<Gizmo> member = emitter.recycle();
			WebParticle* particle = nullptr;
			if (member) {
				particle = static_cast<WebParticle*>(member.get());
			} else {
				spd::Ref<WebParticle> fresh = spd::makeRef<WebParticle>();
				emitter.add(fresh);
				particle = fresh.get();
			}
			particle->reset(x, y);
		}
	}
};

}  // namespace

Emitter::Factory* WebParticle::FACTORY = new WebFactory();

// Java: public WebParticle() (:38-43)
WebParticle::WebParticle() {
	color(0xCCCCCC);
	lifespan = 2.0f;
}

// Java: public void reset( float x, float y ) (:45-55)
void WebParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan;
	angle = Random::Float(360);
}

// Java: @Override public void update() (:57-64)
void WebParticle::update() {
	PixelParticle::update();

	float p = left / lifespan;
	am = p < 0.5f ? p : 1 - p;
	scale.y = 12 + p * 6;
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
