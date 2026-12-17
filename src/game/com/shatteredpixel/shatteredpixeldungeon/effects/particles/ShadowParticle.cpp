// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .ShadowParticle. See ShadowParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"

#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/utils/ColorMath.h"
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
using watabou::utils::ColorMath;
using watabou::utils::PointF;
using watabou::utils::Random;

namespace {

enum class ShadowKind { MISSILE, CURSE, UP };

// Java's three anonymous factories (:29-51); they differ only in the reset
// call, and none overrides lightMode() (so all are normal blending).
class ShadowFactory : public Emitter::Factory {
public:
	explicit ShadowFactory(ShadowKind kind) : kind_(kind) {}

	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		ShadowParticle* particle = nullptr;
		if (member) {
			particle = static_cast<ShadowParticle*>(member.get());
		} else {
			spd::Ref<ShadowParticle> fresh = spd::makeRef<ShadowParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		switch (kind_) {
		case ShadowKind::MISSILE:
			particle->reset(x, y);
			break;
		case ShadowKind::CURSE:
			particle->resetCurse(x, y);
			break;
		case ShadowKind::UP:
			particle->resetUp(x, y);
			break;
		}
	}

private:
	ShadowKind kind_;
};

}  // namespace

Emitter::Factory* ShadowParticle::MISSILE = new ShadowFactory(ShadowKind::MISSILE);
Emitter::Factory* ShadowParticle::CURSE = new ShadowFactory(ShadowKind::CURSE);
Emitter::Factory* ShadowParticle::UP = new ShadowFactory(ShadowKind::UP);

// Java: no explicit constructor -- the implicit default one.
ShadowParticle::ShadowParticle() = default;

// Java: public void reset( float x, float y ) (:53-63)
void ShadowParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(-5, +5);
	const float roll2 = Random::Float(-5, +5);
	speed.set(roll1, roll2);

	size_ = 6;
	left = lifespan = 0.5f;
}

// Java: public void resetCurse( float x, float y ) (:65-76)
void ShadowParticle::resetCurse(float x, float y) {
	revive();

	size_ = 8;
	left = lifespan = 0.5f;

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll3 = Random::Float(PointF::PI2);
	const float roll4 = Random::Float(16, 32);
	speed.polar(roll3, roll4);
	this->x = x - speed.x * lifespan;
	this->y = y - speed.y * lifespan;
}

// Java: public void resetUp( float x, float y ) (:78-89)
void ShadowParticle::resetUp(float x, float y) {
	revive();

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll5 = Random::Float(-8, +8);
	const float roll6 = Random::Float(-32, -48);
	speed.set(roll5, roll6);
	this->x = x;
	this->y = y;

	size_ = 6;
	left = lifespan = 1.0f;
}

// Java: @Override public void update() (:91-99)
void ShadowParticle::update() {
	Shrinking::update();

	float p = left / lifespan;
	// alpha: 0 -> 1 -> 0; size: 6 -> 0; color: 0x660044 -> 0x000000
	color(ColorMath::interpolate(0x000000, 0x440044, p));
	am = p < 0.5f ? p * p * 4 : (1 - p) * 2;
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
