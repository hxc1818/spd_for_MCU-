// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .FlowParticle. See FlowParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlowParticle.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {
namespace particles {

using levels::Level;
using tiles::DungeonTilemap;
using watabou::noosa::Gizmo;
using watabou::noosa::particles::Emitter;
using watabou::utils::PointF;
using watabou::utils::Random;

namespace {

// Java's anonymous Emitter.Factory (:32-38).
class FlowFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		FlowParticle* particle = nullptr;
		if (member) {
			particle = static_cast<FlowParticle*>(member.get());
		} else {
			spd::Ref<FlowParticle> fresh = spd::makeRef<FlowParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->reset(x, y);
	}
};

}  // namespace

Emitter::Factory* FlowParticle::FACTORY = new FlowFactory();

// Java: public FlowParticle() (:40-46)
FlowParticle::FlowParticle() {
	lifespan = 0.6f;
	acc.set(0, 32);
	angularSpeed = Random::Float(-360, +360);
}

// Java: public void reset( float x, float y ) (:48-60)
void FlowParticle::reset(float x, float y) {
	revive();

	left = lifespan;

	this->x = x;
	this->y = y;

	am = 0;
	size(0);
	speed.set(0);
}

// Java: @Override public void update() (:62-65)
void FlowParticle::update() {
	PixelParticle::update();

	float p = left / lifespan;
	am = (p < 0.5f ? p : 1 - p) * 0.6f;
	size((1 - p) * 4);
}

// Java: public Flow( int pos ) (:71-80)
FlowParticle::Flow::Flow(int pos) {
	pos_ = pos;

	PointF p = DungeonTilemap::tileToWorld(pos);
	this->pos(p.x, p.y + DungeonTilemap::SIZE - 1, DungeonTilemap::SIZE, 0);

	pour(FACTORY, 0.05f);
}

// Java: @Override public void update() (:82-85)
void FlowParticle::Flow::update() {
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
