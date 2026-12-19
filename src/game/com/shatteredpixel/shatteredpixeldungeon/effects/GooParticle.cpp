// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.
// GooSprite$GooParticle. See GooParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/GooParticle.h"

#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using watabou::noosa::particles::Emitter;

namespace {

// Java's anonymous Emitter.Factory (:173-178):
//   ((GooParticle)emitter.recycle( GooParticle.class )).reset( x, y );
// Group::recycle<T>() is the reflection-free equivalent of Java's typed
// recycle (Group.h).
class GooFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<GooParticle> particle = emitter.recycle<GooParticle>();
		particle->reset(x, y);
	}
};

}  // namespace

Emitter::Factory* GooParticle::FACTORY = new GooFactory();

// Java: public GooParticle() (:180-187)
GooParticle::GooParticle() {
	color(0x000000);
	lifespan = 0.3f;

	acc.set(0, +50);
}

// Java: public void reset( float x, float y ) (:189-199)
void GooParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan;

	size_ = 4;
	// Java evaluates the arguments left to right; sequence the two draws.
	const float angle = -com::watabou::utils::Random::Float(
		com::watabou::utils::PointF::PI);
	const float length = com::watabou::utils::Random::Float(32, 48);
	speed.polar(angle, length);
}

// Java: @Override public void update() (:201-206)
void GooParticle::update() {
	Shrinking::update();
	float p = left / lifespan;
	am = p > 0.5f ? (1 - p) * 2.0f : 1.0f;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
