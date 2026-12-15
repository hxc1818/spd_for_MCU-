// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.GlowBlock.
// See GlowBlock.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/GlowBlock.h"

#include "game/com/watabou/noosa/Game.h"

#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using sprites::CharSprite;
using watabou::noosa::Game;

// Java: public GlowBlock(CharSprite target ) (:31-37)
GlowBlock::GlowBlock(CharSprite* targetSprite) : target(targetSprite) {}

// Java: @Override public void update() (:39-47)
void GlowBlock::update() {
	Gizmo::update();

	if (target != nullptr) {
		// Java: target.tint( 1.33f, 1.33f, 0.83f,
		//                    0.5f + 0.1f*(float)Math.cos(Math.PI*2*Game.timeTotal) );
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "GlowBlock::update: CharSprite is not ported (GlowBlock.java:43)");
	}
	// The Java expression itself, kept for when a sprite target exists:
	// tint strength = 0.5f + 0.1f * cos( 2*PI * Game.timeTotal ).
}

// Java: public void darken() (:49-54)
void GlowBlock::darken() {
	if (target != nullptr) {
		// Java: target.resetColor();
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "GlowBlock::darken: CharSprite is not ported (GlowBlock.java:51)");
	}

	killAndErase();
}

// Java: public static GlowBlock lighten(CharSprite sprite ) (:56-63)
spd::Ref<GlowBlock> GlowBlock::lighten(CharSprite* sprite) {
	spd::Ref<GlowBlock> glowBlock = spd::makeRef<GlowBlock>(sprite);
	if (sprite != nullptr) {
		// Java: if (sprite.parent != null) sprite.parent.add(glowBlock);
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "GlowBlock::lighten: CharSprite is not ported "
		    "(GlowBlock.java:59)");
	}
	return glowBlock;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
