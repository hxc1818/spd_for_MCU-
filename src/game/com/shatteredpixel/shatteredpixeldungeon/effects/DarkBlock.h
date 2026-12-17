// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.DarkBlock
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   DarkBlock.java
//
// WHAT THIS IS: a per-frame darkening overlay attached to a character sprite
// (used by the darkness/doom effects). While active it forces the sprite's
// brightness to 0.4; lighten() restores the colour and removes itself.
//
// CharSprite exists now: update() tints the target sprite, lighten() clears the
// tint and removes the block, and darken() attaches the block to the sprite's
// parent group exactly like Java (a null target stays a headless no-op).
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

class DarkBlock : public watabou::noosa::Gizmo {
public:
	// Java: public DarkBlock( CharSprite target ) (:31-37)
	explicit DarkBlock(actors::sprites::CharSprite* targetSprite);

	// Java: @Override public void update() (:39-46)
	void update() override;

	// Java: public void lighten() (:48-53)
	void lighten();

	// Java: public static DarkBlock darken( CharSprite sprite ) (:55-62)
	static spd::Ref<DarkBlock> darken(actors::sprites::CharSprite* sprite);

private:
	// Java: private CharSprite target; (:27)
	actors::sprites::CharSprite* target = nullptr;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
