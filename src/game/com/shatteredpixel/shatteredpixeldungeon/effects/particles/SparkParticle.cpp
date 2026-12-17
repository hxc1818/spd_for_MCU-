// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .SparkParticle. See SparkParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {
namespace particles {

using tiles::DungeonTilemap;
using watabou::noosa::Gizmo;
using watabou::noosa::particles::Emitter;
using watabou::utils::Random;

namespace {

enum class SparkKind { PLAIN, STATIC };

// Java's two anonymous factories (:32-54).
class SparkFactory : public Emitter::Factory {
public:
	explicit SparkFactory(SparkKind kind) : kind_(kind) {}

	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		SparkParticle* particle = nullptr;
		if (member) {
			particle = static_cast<SparkParticle*>(member.get());
		} else {
			spd::Ref<SparkParticle> fresh = spd::makeRef<SparkParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		if (kind_ == SparkKind::PLAIN) {
			particle->reset(x, y);
		} else {
			particle->resetStatic(x, y);
		}
	}

	bool lightMode() const override { return true; }

private:
	SparkKind kind_;
};

}  // namespace

Emitter::Factory* SparkParticle::FACTORY = new SparkFactory(SparkKind::PLAIN);
Emitter::Factory* SparkParticle::STATIC = new SparkFactory(SparkKind::STATIC);

// Java: public SparkParticle() (:56-61)
SparkParticle::SparkParticle() {
	size(2);

	acc.set(0, +50);
}

// Java: public void reset( float x, float y ) (:63-74)
void SparkParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;
	size_ = 5;

	left = lifespan = Random::Float(0.5f, 1.0f);

	// Java evaluates the arguments left to right; sequence the draws.
	const float roll1 = Random::Float(3.1415926f);
	const float roll2 = Random::Float(20, 40);
	speed.polar(-roll1, roll2);
}

// Java: public void resetStatic( float x, float y) (:76-84)
void SparkParticle::resetStatic(float x, float y) {
	reset(x, y);

	left = lifespan = Random::Float(0.25f, 0.5f);

	acc.set(0, 0);
	speed.set(0, 0);
}

// Java: public void resetAttracting( float x, float y, Visual attracting )
// (:86-99)
void SparkParticle::resetAttracting(float x, float y,
                                    watabou::noosa::Visual& attracting) {
	reset(x, y);

	left = lifespan = Random::Float(0.2f, 0.35f);

	acc.set(0);
	speed.set((attracting.x + attracting.width / 2.0f) - x,
	          (attracting.y + attracting.height / 2.0f) - y);
	speed.normalize().scale(DungeonTilemap::SIZE * 3.0f);

	// offset the particles slightly so they don't go too far outside of the
	// cell
	this->x -= speed.x / 8.0f;
	this->y -= speed.y / 8.0f;
}

// Java: public void setMaxSize( float value ) (:101-103)
void SparkParticle::setMaxSize(float value) {
	size_ = value;
}

// Java: @Override public void update() (:105-109)
void SparkParticle::update() {
	PixelParticle::update();
	size(Random::Float(size_ * left / lifespan));
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
