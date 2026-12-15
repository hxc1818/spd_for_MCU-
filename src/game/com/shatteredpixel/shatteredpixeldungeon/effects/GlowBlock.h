// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.GlowBlock
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   GlowBlock.java
//
// WHAT THIS IS: a pulsing golden overlay attached to a character sprite
// (buffs that make the char glow). The tint strength wavers between 0.4 and
// 0.6 once per second; darken() restores the colour and removes itself.
//
// UNPORTED DEPENDENCY: sprites.CharSprite is not ported -- same policy as
// DarkBlock (loud refusal when a sprite exists, no-op headless).
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Gizmo.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace sprites { class CharSprite; }

namespace effects {

class GlowBlock : public watabou::noosa::Gizmo {
public:
	// Java: public GlowBlock(CharSprite target ) (:31-37)
	explicit GlowBlock(sprites::CharSprite* targetSprite);

	// Java: @Override public void update() (:39-47)
	void update() override;

	// Java: public void darken() (:49-54)
	void darken();

	// Java: public static GlowBlock lighten(CharSprite sprite ) (:56-63)
	static spd::Ref<GlowBlock> lighten(sprites::CharSprite* sprite);

private:
	// Java: private CharSprite target; (:27)
	sprites::CharSprite* target = nullptr;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
