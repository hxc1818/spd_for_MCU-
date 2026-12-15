// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Pushing.
// See Pushing.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Pushing.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/noosa/Game.h"

#include <cstring>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::Actor;
using actors::Char;
using levels::Level;
using watabou::noosa::Game;
using watabou::utils::Callback;
using watabou::utils::PointF;

namespace {
constexpr const char* kPushingClassName =
    "com.shatteredpixel.shatteredpixeldungeon.effects.Pushing";
}  // namespace

// Java: public Pushing( Char ch, int from, int to ) (:44-57)
Pushing::Pushing(const spd::Ref<Char>& ch, int from, int to) : ch(ch) {
	// Java's instance initialiser: { actPriority = VFX_PRIO+10; }
	actPriority_ = VFX_PRIO + 10;

	sprite = ch->sprite;
	this->from = from;
	this->to = to;
	callback = nullptr;

	if (Dungeon::hero != nullptr &&
	    ch.get() == static_cast<Char*>(Dungeon::hero.get())) {
		// Java: Camera.main.panFollow( ch.sprite, 20f );
		if (ch->sprite != nullptr) {
			spd::throwJavaException(
			    "UnsupportedOperationException",
			    "Pushing: CharSprite is not ported (Pushing.java:52)");
		}
	}
}

// Java: public Pushing( Char ch, int from, int to, Callback callback )
// (:59-62)
Pushing::Pushing(const spd::Ref<Char>& ch, int from, int to,
                 const spd::Ref<Callback>& callback)
    : Pushing(ch, from, to) {
	this->callback = callback;
}

// Java: @Override protected boolean act() (:64-80)
bool Pushing::act() {
	Actor::remove(shared_from_this());

	if (sprite != nullptr) {
		// Java:
		//   if (sprite.parent != null) {
		//     if (Dungeon.level.heroFOV[from] || Dungeon.level.heroFOV[to])
		//       sprite.visible = true;
		//     if (effect == null) new Effect();
		//   } else return true;
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "Pushing::act: CharSprite is not ported (Pushing.java:68-74)");
	}
	return true;

	// Java's trailing loop (all pushing effects act simultaneously) is only
	// reached with a sprite Effect, which is refused above.
}

// Java: public static boolean pushingExistsForChar(Char ch) (:82-91)
bool Pushing::pushingExistsForChar(Char& ch) {
	for (const spd::Ref<Actor>& actor : Actor::all()) {
		if (actor == nullptr || actor->javaClassName() == nullptr) {
			continue;
		}
		if (std::strcmp(actor->javaClassName(), kPushingClassName) == 0) {
			// The class name is exact, so the downcast is the Java cast.
			Pushing* pushing = static_cast<Pushing*>(actor.get());
			if (pushing->ch.get() == &ch) {
				return true;
			}
		}
	}
	return false;
}

// Java: public Effect() (:101-119)
Pushing::Effect::Effect(Pushing& owner)
    : Visual(0, 0, 0, 0), owner(&owner) {
	if (owner.sprite != nullptr) {
		// Java:
		//   point( sprite.worldToCamera( from ) );
		//   end = sprite.worldToCamera( to );
		//   speed.set( 2*(end.x-x)/DELAY, 2*(end.y-y)/DELAY );
		//   acc.set( -speed.x/DELAY, -speed.y/DELAY );
		//   if (sprite.parent != null) sprite.parent.add( this );
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "Pushing::Effect: CharSprite is not ported (Pushing.java:105-113)");
	}
	delay = 0;
}

// Java: @Override public void update() (:121-143)
void Pushing::Effect::update() {
	if (owner->sprite == nullptr) {
		return;
	}
	Visual::update();
	spd::throwJavaException(
	    "UnsupportedOperationException",
	    "Pushing::Effect::update: CharSprite is not ported "
	    "(Pushing.java:125-141)");
}

const char* Pushing::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.effects.Pushing";
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
