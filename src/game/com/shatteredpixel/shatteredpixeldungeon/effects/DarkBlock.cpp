// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.DarkBlock.
// See DarkBlock.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/DarkBlock.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Group.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::sprites::CharSprite;

// Java: public DarkBlock( CharSprite target ) (:31-37)
DarkBlock::DarkBlock(CharSprite* targetSprite) : target(targetSprite) {}

// Java: @Override public void update() (:39-46)
void DarkBlock::update() {
	Gizmo::update();

	if (target != nullptr) {
		// Java: target.brightness( 0.4f );
		target->brightness(0.4f);
	}
}

// Java: public void lighten() (:48-53)
void DarkBlock::lighten() {
	if (target != nullptr) {
		target->resetColor();
	}

	killAndErase();
}

// Java: public static DarkBlock darken( CharSprite sprite ) (:55-62)
spd::Ref<DarkBlock> DarkBlock::darken(CharSprite* sprite) {
	spd::Ref<DarkBlock> darkBlock = spd::makeRef<DarkBlock>(sprite);
	if (sprite != nullptr && sprite->parent != nullptr) {
		sprite->parent->add(darkBlock);
	}
	return darkBlock;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
