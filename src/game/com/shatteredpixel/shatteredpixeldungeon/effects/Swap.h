// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Swap
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Swap.java
//
// WHAT THIS IS: the teleport-swap visual. It is an Actor that slides two
// character sprites past each other (one Effect per sprite); when both Effects
// finish, the two Char positions are exchanged and the cells re-occupied.
//
// PORT NOTES / SEAMS
//   * The constructor creates the two Effects when both chars have a linked
//     sprite in a parent group, plays Assets.Sounds.TELEPORT and lets the
//     Effects drive finish(). With the headless null sprite there is no Effect
//     to animate: act() performs the position exchange immediately -- the
//     documented headless representation of Java's post-animation finish().
//   * finish() now calls the real Dungeon::observe() + GameScene::updateFog()
//     for the hero branch.
//   * OWNERSHIP: the parent Groups own the Effects (Swap::eff1/eff2 are
//     non-owning pointers). Swap is kept alive by the Actor scheduler until
//     finish() removes it, and finish() pins itself with shared_from_this()
//     across that removal.
//   * Actor::remove takes a Ref, so Swap derives from
//     std::enable_shared_from_this and must be created with spd::makeRef
//     (same rule as Buff, see Buff.cpp).
#pragma once

#include <memory>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

// CharSprite is forward-declared inside the actors namespace by Char.h, and
// these classes hold exactly Char::sprite, so they spell the same type.
namespace effects {

class Swap : public actors::Actor,
             public std::enable_shared_from_this<Swap> {
public:
	// Java: public Swap( Char ch1, Char ch2 ) (:44-59)
	Swap(const spd::Ref<actors::Char>& ch1, const spd::Ref<actors::Char>& ch2);

	// Bundlable: the dotted Java name (no default constructor exists, so
	// Swap is not in the class registry -- it is a transient visual actor).
	const char* javaClassName() const override;

protected:
	// Java: @Override protected boolean act() (:61-64)
	bool act() override;

private:
	// Java: private class Effect extends Visual (:91-139)
	class Effect;

	// Java: private void finish( Effect eff ) (:66-89)
	void finish(Effect* eff);

	// Java: private Char ch1; private Char ch2; (:37-38)
	spd::Ref<actors::Char> ch1;
	spd::Ref<actors::Char> ch2;

	// Java: private Effect eff1; private Effect eff2; (:40-41)
	// Non-owning: the sprite's Group owns each Effect (see OWNERSHIP above).
	Effect* eff1 = nullptr;
	Effect* eff2 = nullptr;

	// Java: private float delay; (:43)
	float delay = 0;
};

// Java: private class Effect extends Visual (:91-139) -- an inner class in
// Java, so the port passes the owning Swap explicitly. Swap outlives the
// Effects (the scheduler holds it until finish()), so the pointer is safe.
class Swap::Effect : public watabou::noosa::Visual {
public:
	Effect(Swap& owner, actors::sprites::CharSprite* sprite, int from, int to);

	void update() override;

private:
	Swap* owner;
	actors::sprites::CharSprite* sprite;
	watabou::utils::PointF end;
	float passed = 0;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
