// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.DarkBlock.
// See DarkBlock.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/DarkBlock.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using sprites::CharSprite;

// Java: public DarkBlock( CharSprite target ) (:31-37)
DarkBlock::DarkBlock(CharSprite* targetSprite) : target(targetSprite) {}

// Java: @Override public void update() (:39-46)
void DarkBlock::update() {
	Gizmo::update();

	if (target != nullptr) {
		// Java: target.brightness( 0.4f );
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "DarkBlock::update: CharSprite is not ported (DarkBlock.java:43)");
	}
}

// Java: public void lighten() (:48-53)
void DarkBlock::lighten() {
	if (target != nullptr) {
		// Java: target.resetColor();
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "DarkBlock::lighten: CharSprite is not ported "
		    "(DarkBlock.java:50)");
	}

	killAndErase();
}

// Java: public static DarkBlock darken( CharSprite sprite ) (:55-62)
spd::Ref<DarkBlock> DarkBlock::darken(CharSprite* sprite) {
	spd::Ref<DarkBlock> darkBlock = spd::makeRef<DarkBlock>(sprite);
	if (sprite != nullptr) {
		// Java: if (sprite.parent != null) sprite.parent.add( darkBlock );
		spd::throwJavaException(
		    "UnsupportedOperationException",
		    "DarkBlock::darken: CharSprite is not ported (DarkBlock.java:58)");
	}
	return darkBlock;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
