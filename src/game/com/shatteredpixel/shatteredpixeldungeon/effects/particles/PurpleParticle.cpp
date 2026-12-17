// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .PurpleParticle. See PurpleParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/PurpleParticle.h"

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

// Java's anonymous Emitter.Factory MISSILE (:29-35).
class PurpleMissileFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		PurpleParticle* particle = nullptr;
		if (member) {
			particle = static_cast<PurpleParticle*>(member.get());
		} else {
			spd::Ref<PurpleParticle> fresh = spd::makeRef<PurpleParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->reset(x, y);
	}
};

// Java's anonymous Emitter.Factory BURST (:37-46).
class PurpleBurstFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		PurpleParticle* particle = nullptr;
		if (member) {
			particle = static_cast<PurpleParticle*>(member.get());
		} else {
			spd::Ref<PurpleParticle> fresh = spd::makeRef<PurpleParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->resetBurst(x, y);
	}

	bool lightMode() const override { return true; }
};

}  // namespace

Emitter::Factory* PurpleParticle::MISSILE = new PurpleMissileFactory();
Emitter::Factory* PurpleParticle::BURST = new PurpleBurstFactory();

// Java: public PurpleParticle() (:48-51)
PurpleParticle::PurpleParticle() {
	lifespan = 0.5f;
}

// Java: public void reset( float x, float y ) (:53-63)
void PurpleParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(-5, +5);
	const float roll2 = Random::Float(-5, +5);
	speed.set(roll1, roll2);

	left = lifespan;
}

// Java: public void resetBurst( float x, float y ) (:65-75)
void PurpleParticle::resetBurst(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll3 = Random::Float(PointF::PI2);
	const float roll4 = Random::Float(16, 32);
	speed.polar(roll3, roll4);

	left = lifespan;
}

// Java: @Override public void update() (:77-84)
void PurpleParticle::update() {
	PixelParticle::update();
	// alpha: 1 -> 0; size: 1 -> 5
	size(5 - (am = left / lifespan) * 4);
	// color: 0xFF0044 -> 0x220066
	color(ColorMath::interpolate(0x220066, 0xFF0044, am));
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
