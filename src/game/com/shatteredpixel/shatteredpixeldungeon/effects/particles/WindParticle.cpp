// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .WindParticle. See WindParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/WindParticle.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
using watabou::utils::PointF;
using watabou::utils::Random;

namespace {

// Java's anonymous Emitter.Factory (:31-37).
class WindFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		WindParticle* particle = nullptr;
		if (member) {
			particle = static_cast<WindParticle*>(member.get());
		} else {
			spd::Ref<WindParticle> fresh = spd::makeRef<WindParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->reset(x, y);
	}
};

}  // namespace

Emitter::Factory* WindParticle::FACTORY = new WindFactory();

// Java's static initialisers, kept lazy (see the header note).
float& WindParticle::sharedAngle() {
	static float angle = Random::Float(PointF::PI2);
	return angle;
}

PointF& WindParticle::sharedSpeed() {
	static PointF speed = PointF().polar(sharedAngle(), 5);
	return speed;
}

// Java: public WindParticle() (:39-44)
WindParticle::WindParticle() {
	lifespan = Random::Float(1, 2);
	scale.set(size_ = Random::Float(3));
}

// Java: public void reset( float x, float y ) (:50-68)
void WindParticle::reset(float x, float y) {
	revive();

	left = lifespan;

	PixelParticle::speed.set(sharedSpeed());
	PixelParticle::speed.scale(size_);

	this->x = x - PixelParticle::speed.x * lifespan / 2;
	this->y = y - PixelParticle::speed.y * lifespan / 2;

	sharedAngle() += Random::Float(-0.1f, +0.1f);
	sharedSpeed() = PointF().polar(sharedAngle(), 5);

	am = 0;
}

// Java: @Override public void update() (:70-76)
void WindParticle::update() {
	PixelParticle::update();

	float p = left / lifespan;
	am = (p < 0.5f ? p : 1 - p) * size_ * 0.2f;
}

// Java: public Wind( int pos ) (:74-83)
WindParticle::Wind::Wind(int pos) {
	pos_ = pos;
	PointF p = DungeonTilemap::tileToWorld(pos);
	this->pos(p.x, p.y, DungeonTilemap::SIZE, DungeonTilemap::SIZE);

	pour(FACTORY, 2.5f);
}

// Java: @Override public void update() (:85-89)
void WindParticle::Wind::update() {
	visible = pos_ < Dungeon::level->heroFOV.size() &&
	          Dungeon::level->heroFOV[pos_];

	if (visible) {
		Emitter::update();
	}
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
