// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .CorrosionParticle. See CorrosionParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/CorrosionParticle.h"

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

// Java's anonymous Emitter.Factory MISSILE (:31-40).
class CorrosionMissileFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		CorrosionParticle* particle = nullptr;
		if (member) {
			particle = static_cast<CorrosionParticle*>(member.get());
		} else {
			spd::Ref<CorrosionParticle> fresh =
			    spd::makeRef<CorrosionParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->resetMissile(x, y);
	}

	bool lightMode() const override { return false; }
};

// Java's anonymous Emitter.Factory SPLASH (:42-51).
class CorrosionSplashFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		CorrosionParticle* particle = nullptr;
		if (member) {
			particle = static_cast<CorrosionParticle*>(member.get());
		} else {
			spd::Ref<CorrosionParticle> fresh =
			    spd::makeRef<CorrosionParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->resetSplash(x, y);
	}

	bool lightMode() const override { return false; }
};

}  // namespace

Emitter::Factory* CorrosionParticle::MISSILE = new CorrosionMissileFactory();
Emitter::Factory* CorrosionParticle::SPLASH = new CorrosionSplashFactory();

// Java: public CorrosionParticle() (:53-58)
CorrosionParticle::CorrosionParticle() {
	lifespan = 0.6f;

	acc.set(0, +30);
}

// Java: public void resetMissile( float x, float y ) (:60-70)
void CorrosionParticle::resetMissile(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan;

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(3.1415926f);
	const float roll2 = Random::Float(6);
	speed.polar(-roll1, roll2);
}

// Java: public void resetSplash( float x, float y ) (:72-82)
void CorrosionParticle::resetSplash(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan;

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll3 = Random::Float(3.1415926f);
	const float roll4 = Random::Float(10, 20);
	speed.polar(roll3, roll4);
}

// Java: @Override public void update() (:84-91)
void CorrosionParticle::update() {
	PixelParticle::update();
	// alpha: 1 -> 0; size: 1 -> 4
	size(4 - (am = left / lifespan) * 3);
	// color: 0xAAAAAA -> 0xFF8800
	color(ColorMath::interpolate(0xFF8800, 0xAAAAAA, am));
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
