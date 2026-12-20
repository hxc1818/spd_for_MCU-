// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.IceBlock
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   IceBlock.java
//
// WHAT THIS IS: the icy blue tint applied to a frozen character sprite, with a
// fade-in phase; melt() clears it and (if visible) splashes.
//
// CharSprite exists now: update() tints the target, melt() restores its colour
// and removes the block, and freeze() attaches the block to the sprite's parent
// group exactly like Java. melt() also runs the ported Splash (its emitter is
// null outside a GameScene, so the headless path stays a no-op) and plays the
// ported Sample.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Gizmo.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors { namespace sprites { class CharSprite; } }

namespace effects {

class IceBlock : public watabou::noosa::Gizmo {
public:
	// Java: public IceBlock( CharSprite target ) (:32-38)
	explicit IceBlock(actors::sprites::CharSprite* targetSprite);

	// Java: @Override public void update() (:40-48)
	void update() override;

	// Java: public void melt() (:50-58)
	void melt();

	// Java: public static IceBlock freeze( CharSprite sprite ) (:60-67)
	static spd::Ref<IceBlock> freeze(actors::sprites::CharSprite* sprite);

private:
	// Java: private float phase; (:27)
	float phase = 0;

	// Java: private CharSprite target; (:29)
	actors::sprites::CharSprite* target = nullptr;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
