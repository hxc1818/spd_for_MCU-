// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.particles
// .LeafParticle. See LeafParticle.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/LeafParticle.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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

using levels::Level;
using watabou::noosa::Gizmo;
using watabou::noosa::particles::Emitter;
using watabou::utils::ColorMath;
using watabou::utils::Random;

namespace {

// Java's anonymous Emitter.Factory GENERAL (:33-40).
class LeafGeneralFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		LeafParticle* particle = nullptr;
		if (member) {
			particle = static_cast<LeafParticle*>(member.get());
		} else {
			spd::Ref<LeafParticle> fresh = spd::makeRef<LeafParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		particle->color(ColorMath::random(0x004400, 0x88CC44));
		particle->reset(x, y);
	}
};

// Java's anonymous Emitter.Factory LEVEL_SPECIFIC (:42-49).
class LeafLevelSpecificFactory : public Emitter::Factory {
public:
	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		spd::Ref<Gizmo> member = emitter.recycle();
		LeafParticle* particle = nullptr;
		if (member) {
			particle = static_cast<LeafParticle*>(member.get());
		} else {
			spd::Ref<LeafParticle> fresh = spd::makeRef<LeafParticle>();
			emitter.add(fresh);
			particle = fresh.get();
		}
		// Java: Dungeon.level.color1/color2. A missing level would NPE in
		// Java; the ported Level is only absent outside a run, where the
		// factory is never reached -- assert the wiring instead.
		SPD_ASSERT(Dungeon::level != nullptr,
		           "LeafParticle: no Dungeon.level");
		particle->color(ColorMath::random(Dungeon::level->color1,
		                                 Dungeon::level->color2));
		particle->reset(x, y);
	}
};

}  // namespace

Emitter::Factory* LeafParticle::GENERAL = new LeafGeneralFactory();
Emitter::Factory* LeafParticle::LEVEL_SPECIFIC = new LeafLevelSpecificFactory();

// Java: public LeafParticle() (:51-55)
LeafParticle::LeafParticle() {
	lifespan = 1.2f;
	acc.set(0, 25);
}

// Java: public void reset( float x, float y ) (:57-67)
void LeafParticle::reset(float x, float y) {
	revive();

	this->x = x;
	this->y = y;

	speed.set(Random::Float(-8, +8), -20);

	left = lifespan;
	size_ = Random::Float(2, 3);
}

}  // namespace particles
}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
