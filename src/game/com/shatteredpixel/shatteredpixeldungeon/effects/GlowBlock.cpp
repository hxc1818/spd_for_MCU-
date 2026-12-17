// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.GlowBlock.
// See GlowBlock.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/GlowBlock.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"

#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::sprites::CharSprite;
using watabou::noosa::Game;

// Java: public GlowBlock(CharSprite target ) (:31-37)
GlowBlock::GlowBlock(CharSprite* targetSprite) : target(targetSprite) {}

// Java: @Override public void update() (:39-47)
void GlowBlock::update() {
	Gizmo::update();

	if (target != nullptr) {
		// Java: target.tint( 1.33f, 1.33f, 0.83f,
		//   0.5f + 0.1f*(float)Math.cos(Math.PI*2*Game.timeTotal) );
		// wavers between 0.4f and 0.6f once per second
		const float strength =
			0.5f + 0.1f * static_cast<float>(
			                std::cos(3.14159265358979323846 * 2 *
			                         static_cast<double>(Game::timeTotal)));
		target->tint(1.33f, 1.33f, 0.83f, strength);
	}
}

// Java: public void darken() (:49-54)
void GlowBlock::darken() {
	if (target != nullptr) {
		target->resetColor();
	}

	killAndErase();
}

// Java: public static GlowBlock lighten(CharSprite sprite ) (:56-63)
spd::Ref<GlowBlock> GlowBlock::lighten(CharSprite* sprite) {
	spd::Ref<GlowBlock> glowBlock = spd::makeRef<GlowBlock>(sprite);
	if (sprite != nullptr && sprite->parent != nullptr) {
		sprite->parent->add(glowBlock);
	}
	return glowBlock;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
