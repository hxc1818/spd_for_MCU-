// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Pushing
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Pushing.java
//
// WHAT THIS IS: the knock-back visual. A VFX-priority Actor slides a
// character's sprite from one cell to another, then fires an optional
// callback and resumes the turn.
//
// PORT NOTES / SEAMS
//   * act() and the Effect inner class are real: the sprite is marked visible
//     on a hero-FOV cell, the Effect slides it with speed/acc over DELAY and
//     then points it at the destination. CharSprite is ported (Waves 39/42/43).
//   * Camera.main.panFollow( ch.sprite, 20f ) is wired like
//     DangerIndicator::onClick: the sprite's parent Group owns it, so the
//     owning spd::Ref<Visual> is recovered from the group by address (the
//     raw Char::sprite back-reference cannot own). Headless (no camera, no
//     parent) it is skipped.
//   * The completion hook calls the public GameScene::sortMobSprites()
//     (Wave 64 gave it Java's public static shape); it no-ops without a live
//     scene, exactly like Java's `if (scene != null)`.
//   * OWNERSHIP: Java's inner Effect holds its outer Pushing implicitly, so
//     the animation keeps it alive after act() removes it from the scheduler.
//     shared_ptr cannot express that both ways, so the port inverts the edge
//     (the Bomb::Fuse rule): the parent Group owns the Effect, Effect::owner is
//     a Ref<Pushing>, and Pushing::effect is a non-owning pointer back. The
//     Effect releases owner when the animation completes.
//   * Actor::remove takes a Ref, so Pushing derives from
//     std::enable_shared_from_this and must be created with spd::makeRef.
#pragma once

#include <memory>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

// CharSprite is forward-declared inside the actors namespace by Char.h, and
// these classes hold exactly Char::sprite, so they spell the same type.
namespace effects {

class Pushing : public actors::Actor,
                public std::enable_shared_from_this<Pushing> {
public:
	// Java: public Pushing( Char ch, int from, int to ) (:44-57)
	Pushing(const spd::Ref<actors::Char>& ch, int from, int to);
	// Java: public Pushing( Char ch, int from, int to, Callback callback )
	// (:59-62)
	Pushing(const spd::Ref<actors::Char>& ch, int from, int to,
	        const spd::Ref<watabou::utils::Callback>& callback);

	// Java: public static boolean pushingExistsForChar(Char ch) (:82-91)
	static bool pushingExistsForChar(actors::Char& ch);

	// Bundlable: the dotted Java name (no default constructor exists, so
	// Pushing is not in the class registry -- it is a transient visual actor).
	const char* javaClassName() const override;

protected:
	// Java: @Override protected boolean act() (:64-80)
	bool act() override;

private:
	// Java: public class Effect extends Visual (:93-145)
	class Effect;

	// Java: private CharSprite sprite; private int from; private int to; (:29-31)
	actors::sprites::CharSprite* sprite = nullptr;
	int from = 0;
	int to = 0;

	// Java: private Effect effect; private Char ch; (:33-34)
	// Non-owning: the sprite's Group owns the Effect (see OWNERSHIP above).
	Effect* effect = nullptr;
	spd::Ref<actors::Char> ch;

	// Java: private Callback callback; (:36)
	spd::Ref<watabou::utils::Callback> callback;
};

// Java: public class Effect extends Visual (:93-145).
class Pushing::Effect : public watabou::noosa::Visual {
public:
	explicit Effect(Pushing& owner);

	void update() override;

private:
	// Java: private static final float DELAY = 0.15f; (:95)
	static constexpr float DELAY = 0.15f;

	// Java's implicit outer reference, made explicit and owning (see the
	// header's OWNERSHIP note); released when the animation completes.
	spd::Ref<Pushing> owner;
	// Java: private PointF end; (:97)
	watabou::utils::PointF end;
	// Java: private float delay; (:99)
	float delay = 0;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
