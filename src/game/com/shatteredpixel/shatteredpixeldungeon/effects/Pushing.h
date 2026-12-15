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
// PORT NOTES / UNPORTED DEPENDENCIES
//   * CharSprite is not ported. act() keeps Java's structure: remove from the
//     scheduler, then if there is no sprite return true. A real sprite
//     refuses loudly (parent/visibility/coordinates are sprite members).
//   * Camera.main.panFollow for the hero and GameScene.sortMobSprites() are
//     likewise sprite/scene tails, guarded by the same refusal.
//   * The Effect inner class is only reachable through a sprite; it keeps the
//     ported DELAY/motion fields and refuses when a sprite exists.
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
	spd::Ref<Effect> effect;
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

	Pushing* owner;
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
