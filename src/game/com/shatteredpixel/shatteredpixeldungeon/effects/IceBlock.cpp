// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.IceBlock.
// See IceBlock.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/IceBlock.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::sprites::CharSprite;
using watabou::noosa::Game;

// Java: public IceBlock( CharSprite target ) (:32-38)
IceBlock::IceBlock(CharSprite* targetSprite) : target(targetSprite) {
	phase = 0;
}

// Java: @Override public void update() (:40-48)
void IceBlock::update() {
	Gizmo::update();

	phase += Game::elapsed * 2;
	if (target != nullptr) {
		// Java: target.tint( 0.83f, 1.17f, 1.33f, min(phase,1) * 0.6f );
		const float strength = (phase < 1 ? phase : 1.0f) * 0.6f;
		target->tint(0.83f, 1.17f, 1.33f, strength);
	}
}

// Java: public void melt() (:50-58)
void IceBlock::melt() {
	if (target != nullptr) {
		target->resetColor();
	}

	killAndErase();

	if (visible && target != nullptr) {
		// Java: Splash.at( target.center(), 0xFFB2D6FF, 5 );
		// Splash is fully ported; with no active GameScene it returns without
		// an emitter (the headless guard lives inside Splash::at).
		Splash::at(target->center(), 0xFFB2D6FF, 5);
		watabou::noosa::Sample::instance().play(Assets::Sounds::SHATTER);
	}
}

// Java: public static IceBlock freeze( CharSprite sprite ) (:60-67)
spd::Ref<IceBlock> IceBlock::freeze(CharSprite* sprite) {
	spd::Ref<IceBlock> iceBlock = spd::makeRef<IceBlock>(sprite);
	if (sprite != nullptr && sprite->parent != nullptr) {
		sprite->parent->add(iceBlock);
	}
	return iceBlock;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
