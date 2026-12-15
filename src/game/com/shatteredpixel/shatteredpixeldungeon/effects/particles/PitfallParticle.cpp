// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .PitfallParticle. See PitfallParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/PitfallParticle.h"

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

// Java's two anonymous factories (:26-40): same body, different size.
class PitfallFactory : public Emitter::Factory {
public:
	explicit PitfallFactory(int size) : size_(size) {}

	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		PitfallParticle* particle = nullptr;
		if (member) {
			particle = static_cast<PitfallParticle*>(member.get());
		} else {
			spd::Ref<PitfallParticle> fresh = spd::makeRef<PitfallParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->reset(x, y, size_);
	}

private:
	int size_;
};

}  // namespace

Emitter::Factory* PitfallParticle::FACTORY4 = new PitfallFactory(4);
Emitter::Factory* PitfallParticle::FACTORY8 = new PitfallFactory(8);

// Java: public PitfallParticle() (:42-47)
PitfallParticle::PitfallParticle() {
	color(0x000000);
	angle = Random::Float(-30, 30);
}

// Java: public void reset( float x, float y, int size ) (:49-59)
void PitfallParticle::reset(float x, float y, int size) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan = 1.0f;

	size_ = static_cast<float>(size);
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
