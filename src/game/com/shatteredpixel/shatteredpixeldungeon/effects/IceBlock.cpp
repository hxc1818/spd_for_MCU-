// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.IceBlock.
// See IceBlock.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/IceBlock.h"

#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using sprites::CharSprite;
using watabou::noosa::Game;

// Java: public IceBlock( CharSprite target ) (:32-38)
IceBlock::IceBlock(CharSprite* targetSprite) : target(targetSprite) {
	phase = 0;
}

// Java: @Override public void update() (:40-48)
void IceBlock::update() {
	Gizmo::update();

	if (target != nullptr) {
		// Java: phase += Game.elapsed * 2, then
		//   target.tint( 0.83f, 1.17f, 1.33f, min(phase,1) * 0.6f );
		phase += Game::elapsed * 2;
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "IceBlock::update: CharSprite is not ported (IceBlock.java:44-47)");
	} else {
		phase += Game::elapsed * 2;
	}
}

// Java: public void melt() (:50-58)
void IceBlock::melt() {
	if (target != nullptr) {
		// Java: target.resetColor(); then Splash.at( target.center(), ... )
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "IceBlock::melt: CharSprite is not ported (IceBlock.java:52)");
	}

	killAndErase();

	// Java: if (visible) { Splash.at( target.center(), 0xFFB2D6FF, 5 );
	//                      Sample.INSTANCE.play( Assets.Sounds.SHATTER ); }
	// Headless there is no target centre, and Sample is not ported.
}

// Java: public static IceBlock freeze( CharSprite sprite ) (:60-67)
spd::Ref<IceBlock> IceBlock::freeze(CharSprite* sprite) {
	spd::Ref<IceBlock> iceBlock = spd::makeRef<IceBlock>(sprite);
	if (sprite != nullptr) {
		// Java: if (sprite.parent != null) sprite.parent.add( iceBlock );
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "IceBlock::freeze: CharSprite is not ported (IceBlock.java:63)");
	}
	return iceBlock;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
