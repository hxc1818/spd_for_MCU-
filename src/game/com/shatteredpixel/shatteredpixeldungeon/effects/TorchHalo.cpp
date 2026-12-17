// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.TorchHalo.
// See TorchHalo.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/TorchHalo.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using watabou::noosa::Game;

// Java: public TorchHalo( CharSprite sprite ) (:32-38)
TorchHalo::TorchHalo(actors::sprites::CharSprite* sprite)
    : Halo(20, 0xFFDDCC, 0.2f) {
	// Java: super( 20, 0xFFDDCC, 0.2f ); target = sprite; am = 0;
	target = sprite;
	am = 0;
}

// Java: @Override public void update() (:40-61)
void TorchHalo::update() {
	Halo::update();

	if (phase < 0) {
		if ((phase += Game::elapsed) >= 0) {
			killAndErase();
		} else {
			scale.set((2 + phase) * radius_ / RADIUS);
			am = -phase * brightness_;
		}
	} else if (phase < 1) {
		if ((phase += 2 * Game::elapsed) >= 1) {
			phase = 1;
		}
		scale.set(phase * radius_ / RADIUS);
		am = phase * brightness_;
	}

	if (target != nullptr) {
		// Java: point( target.x + target.width() / 2,
		//              target.y + target.height() / 2 );
		// Halo::point centres the halo on that point.
		point(target->x + target->widthScaled() / 2,
		      target->y + target->heightScaled() / 2);
	}
}

// Java: @Override public void draw() (:63-68)
void TorchHalo::draw() {
	// Java: Blending.setLightMode(); super.draw(); Blending.setNormalMode();
	watabou::noosa::Renderer* renderer = Game::renderer();
	if (renderer != nullptr) renderer->setLightMode();
	Halo::draw();
	if (renderer != nullptr) renderer->setNormalMode();
}

// Java: public void putOut() (:70-72)
void TorchHalo::putOut() {
	phase = -1;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
