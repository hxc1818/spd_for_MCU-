// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Swap.
// See Swap.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Swap.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::Char;
using actors::hero::Hero;
using levels::Level;
using watabou::noosa::Game;
using watabou::noosa::Sample;
using watabou::utils::PointF;

// Java: public Swap( Char ch1, Char ch2 ) (:44-59)
Swap::Swap(const spd::Ref<Char>& ch1, const spd::Ref<Char>& ch2)
    : ch1(ch1), ch2(ch2) {
	SPD_ASSERT(Dungeon::level != nullptr, "Swap: no Dungeon.level");
	delay = static_cast<float>(Dungeon::level->distance(ch1->pos, ch2->pos)) *
	        0.1f;

	// Java: eff1 = new Effect( ch1.sprite, ch1.pos, ch2.pos );
	//       eff2 = new Effect( ch2.sprite, ch2.pos, ch1.pos );
	// Only with two live, parented sprites: the Effect's coordinates come from
	// worldToCamera and it adds itself to the sprite's parent group. Headless
	// (or half-headless) there is nothing to animate -- act() exchanges the
	// positions instead, see Swap.h.
	if (ch1->sprite != nullptr && ch2->sprite != nullptr &&
	    ch1->sprite->parent != nullptr && ch2->sprite->parent != nullptr) {
		const spd::Ref<Effect> first =
		    spd::makeRef<Effect>(*this, ch1->sprite, ch1->pos, ch2->pos);
		eff1 = first.get();
		ch1->sprite->parent->add(first);

		const spd::Ref<Effect> second =
		    spd::makeRef<Effect>(*this, ch2->sprite, ch2->pos, ch1->pos);
		eff2 = second.get();
		ch2->sprite->parent->add(second);
	}

	// Java: Sample.INSTANCE.play( Assets.Sounds.TELEPORT );
	Sample::instance().play(Assets::Sounds::TELEPORT);
}

// Java: @Override protected boolean act() (:61-64)
bool Swap::act() {
	// Java returns false; the two Effects drive finish() from their update().
	//
	// Headless representation (see Swap.h): with no sprites there are no
	// Effects, so the exchange finish() would perform is applied here.
	if (eff1 == nullptr && eff2 == nullptr) {
		int oldPos = ch1->pos;
		ch1->pos = ch2->pos;
		ch2->pos = oldPos;

		if (Dungeon::level != nullptr) {
			Dungeon::level->occupyCell(*ch1);
			Dungeon::level->occupyCell(*ch2);
		}

		// Java: if (ch1 == Dungeon.hero || ch2 == Dungeon.hero) {
		//           Dungeon.observe(); GameScene.updateFog(); }
		if (Dungeon::hero != nullptr &&
		    (ch1.get() == static_cast<Char*>(Dungeon::hero.get()) ||
		     ch2.get() == static_cast<Char*>(Dungeon::hero.get()))) {
			Dungeon::observe();
			scenes::GameScene::updateFog();
		}
	}
	return false;
}

// Java: private void finish( Effect eff ) (:66-89)
void Swap::finish(Effect* eff) {
	if (eff == eff1) {
		eff1 = nullptr;
	}
	if (eff == eff2) {
		eff2 = nullptr;
	}

	if (eff1 == nullptr && eff2 == nullptr) {
		// The scheduler's Ref is about to be dropped by remove(); pin the
		// object for the rest of this call (see Swap.h's OWNERSHIP note).
		const spd::Ref<Swap> self = shared_from_this();

		actors::Actor::remove(self);
		self->next();

		int pos = ch1->pos;
		ch1->pos = ch2->pos;
		ch2->pos = pos;

		if (Dungeon::level != nullptr) {
			Dungeon::level->occupyCell(*ch1);
			Dungeon::level->occupyCell(*ch2);
		}

		if (Dungeon::hero != nullptr &&
		    (ch1.get() == static_cast<Char*>(Dungeon::hero.get()) ||
		     ch2.get() == static_cast<Char*>(Dungeon::hero.get()))) {
			Dungeon::observe();
			scenes::GameScene::updateFog();
		}
	}
}

// Java: public Effect( CharSprite sprite, int from, int to ) (:97-115)
Swap::Effect::Effect(Swap& owner, actors::sprites::CharSprite* sprite, int from,
                     int to)
    : Visual(0, 0, 0, 0), owner(&owner), sprite(sprite) {
	// Java:
	//   point( sprite.worldToCamera( from ) );
	//   end = sprite.worldToCamera( to );
	//   speed.set( 2*(end.x-x)/delay, 2*(end.y-y)/delay );
	//   acc.set( -speed.x/delay, -speed.y/delay );
	PointF fromPoint = sprite->worldToCamera(from);
	point(fromPoint);
	end.set(sprite->worldToCamera(to));

	speed.set(2 * (end.x - x) / owner.delay, 2 * (end.y - y) / owner.delay);
	acc.set(-speed.x / owner.delay, -speed.y / owner.delay);

	passed = 0;
	// Java: sprite.parent.add( this ); -- the owning Swap adds the Effect,
	// because a member cannot hand makeRef its own Ref (see Swap.h).
}

// Java: @Override public void update() (:117-137)
void Swap::Effect::update() {
	Visual::update();

	// Java: if ((passed += Game.elapsed) < delay) { sprite.x = x; sprite.y = y; }
	if ((passed += Game::elapsed) < owner->delay) {
		sprite->x = x;
		sprite->y = y;
	} else {
		// Java: sprite.point( end ); killAndErase(); finish( this );
		sprite->point(end);
		killAndErase();
		owner->finish(this);
	}
}

const char* Swap::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.effects.Swap";
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
