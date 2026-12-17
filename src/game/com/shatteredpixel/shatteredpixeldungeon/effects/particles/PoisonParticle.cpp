// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .PoisonParticle. See PoisonParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/PoisonParticle.h"

#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/utils/ColorMath.h"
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
using watabou::utils::Random;

namespace {

// Java's anonymous Emitter.Factory MISSILE (:31-41).
class PoisonMissileFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		PoisonParticle* particle = nullptr;
		if (member) {
			particle = static_cast<PoisonParticle*>(member.get());
		} else {
			spd::Ref<PoisonParticle> fresh = spd::makeRef<PoisonParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->resetMissile(x, y);
	}

	bool lightMode() const override { return true; }
};

// Java's anonymous Emitter.Factory SPLASH (:43-53).
class PoisonSplashFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		PoisonParticle* particle = nullptr;
		if (member) {
			particle = static_cast<PoisonParticle*>(member.get());
		} else {
			spd::Ref<PoisonParticle> fresh = spd::makeRef<PoisonParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->resetSplash(x, y);
	}

	bool lightMode() const override { return true; }
};

}  // namespace

Emitter::Factory* PoisonParticle::MISSILE = new PoisonMissileFactory();
Emitter::Factory* PoisonParticle::SPLASH = new PoisonSplashFactory();

// Java: public PoisonParticle() (:55-60)
PoisonParticle::PoisonParticle() {
	lifespan = 0.6f;

	acc.set(0, +30);
}

// Java: public void resetMissile( float x, float y ) (:62-72)
void PoisonParticle::resetMissile(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan;

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(3.1415926f);
	const float roll2 = Random::Float(6);
	speed.polar(-roll1, roll2);
}

// Java: public void resetSplash( float x, float y ) (:74-84)
void PoisonParticle::resetSplash(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan;

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(3.1415926f);
	const float roll2 = Random::Float(10, 20);
	speed.polar(roll1, roll2);
}

// Java: @Override public void update() (:86-93)
void PoisonParticle::update() {
	PixelParticle::update();
	// alpha: 1 -> 0; size: 1 -> 4
	size(4 - (am = left / lifespan) * 3);
	// color: 0x8844FF -> 0x00FF00
	color(ColorMath::interpolate(0x00FF00, 0x8844FF, am));
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
