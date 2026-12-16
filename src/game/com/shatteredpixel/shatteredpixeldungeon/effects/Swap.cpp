// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Swap.
// See Swap.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Swap.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/noosa/Game.h"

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
using watabou::utils::PointF;

// Java: public Swap( Char ch1, Char ch2 ) (:44-59)
Swap::Swap(const spd::Ref<Char>& ch1, const spd::Ref<Char>& ch2)
    : ch1(ch1), ch2(ch2) {
	SPD_ASSERT(Dungeon::level != nullptr, "Swap: no Dungeon.level");
	delay = static_cast<float>(Dungeon::level->distance(ch1->pos, ch2->pos)) *
	        0.1f;

	// Java: eff1 = new Effect( ch1.sprite, ch1.pos, ch2.pos );
	//       eff2 = new Effect( ch2.sprite, ch2.pos, ch1.pos );
	//       Sample.INSTANCE.play( Assets.Sounds.TELEPORT );
	if (ch1->sprite != nullptr || ch2->sprite != nullptr) {
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "Swap: CharSprite is not ported (Swap.java:53-56)");
	}
	// Audio (Sample) is not ported.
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
			spd::throwJavaException(
			    "UnsupportedOperationException",
			    "Swap: Dungeon.observe/GameScene.updateFog are not ported "
			    "(Swap.java:83-86)");
		}
	}
	return false;
}

// Java: private void finish( Effect eff ) (:66-89)
void Swap::finish(Effect* eff) {
	if (eff == eff1.get()) {
		eff1 = nullptr;
	}
	if (eff == eff2.get()) {
		eff2 = nullptr;
	}

	if (eff1 == nullptr && eff2 == nullptr) {
		actors::Actor::remove(shared_from_this());
		next();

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
			spd::throwJavaException(
			    "UnsupportedOperationException",
			    "Swap::finish: Dungeon.observe/GameScene.updateFog are not "
			    "ported (Swap.java:83-86)");
		}
	}
}

// Java: public Effect( CharSprite sprite, int from, int to ) (:97-115)
Swap::Effect::Effect(Swap& owner, actors::sprites::CharSprite* sprite, int from,
                     int to)
    : Visual(0, 0, 0, 0), owner(&owner), sprite(sprite) {
	if (sprite != nullptr) {
		// Java:
		//   point( sprite.worldToCamera( from ) );
		//   end = sprite.worldToCamera( to );
		//   speed.set( 2*(end.x-x)/delay, 2*(end.y-y)/delay );
		//   acc.set( -speed.x/delay, -speed.y/delay );
		//   sprite.parent.add( this );
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "Swap::Effect: CharSprite is not ported (Swap.java:101-109)");
	}
	// Headless: no coordinates and no parent; the Effect never updates.

	passed = 0;
}

// Java: @Override public void update() (:117-137)
void Swap::Effect::update() {
	if (sprite == nullptr) {
		return;
	}
	Visual::update();
	spd::throwJavaException(
	    "UnsupportedOperationException",
	    "Swap::Effect::update: CharSprite is not ported (Swap.java:121-135)");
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
