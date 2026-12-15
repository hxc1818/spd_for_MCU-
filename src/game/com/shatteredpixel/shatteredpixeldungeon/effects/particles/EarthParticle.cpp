// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .EarthParticle. See EarthParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/EarthParticle.h"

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

enum class EarthKind { PLAIN, SMALL, FALLING };

// Java's three anonymous Emitter.Factory instances (:31-53); the only
// difference is which reset overload they call.
class EarthFactory : public Emitter::Factory {
public:
	explicit EarthFactory(EarthKind kind) : kind_(kind) {}

	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		EarthParticle* particle = nullptr;
		if (member) {
			particle = static_cast<EarthParticle*>(member.get());
		} else {
			spd::Ref<EarthParticle> fresh = spd::makeRef<EarthParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		switch (kind_) {
		case EarthKind::PLAIN:
			particle->reset(x, y);
			break;
		case EarthKind::SMALL:
			particle->resetSmall(x, y);
			break;
		case EarthKind::FALLING:
			particle->resetFalling(x, y);
			break;
		}
	}

private:
	EarthKind kind_;
};

}  // namespace

Emitter::Factory* EarthParticle::FACTORY = new EarthFactory(EarthKind::PLAIN);
Emitter::Factory* EarthParticle::SMALL = new EarthFactory(EarthKind::SMALL);
Emitter::Factory* EarthParticle::FALLING = new EarthFactory(EarthKind::FALLING);

// Java: public EarthParticle() (:55-60)
EarthParticle::EarthParticle() {
	color(ColorMath::random(0x444444, 0x777766));
	angle = Random::Float(-30, 30);
}

// Java: public void reset( float x, float y ) (:60-72)
void EarthParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	left = lifespan = 0.5f;
	size_ = 16;

	acc.y = 0;
	speed.y = 0;
	angularSpeed = 0;
}

// Java: public void resetSmall( float x, float y ) (:74-80)
void EarthParticle::resetSmall(float x, float y) {
	reset(x, y);

	left = lifespan = 1.0f;
	size_ = 8;
}

// Java: public void resetFalling( float x, float y ) (:82-92)
void EarthParticle::resetFalling(float x, float y) {
	reset(x, y);

	left = lifespan = 1.0f;
	size_ = 8;

	acc.y = 30;
	speed.y = -5;
	angularSpeed = Random::Float(-90, 90);
}

// Java: @Override public void update() (:94-100)
void EarthParticle::update() {
	PixelParticle::update();

	float p = left / lifespan;
	size((p < 0.5f ? p : 1 - p) * size_);
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
