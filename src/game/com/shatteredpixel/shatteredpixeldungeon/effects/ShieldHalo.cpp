// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.ShieldHalo.
// See ShieldHalo.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/ShieldHalo.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/PointF.h"

#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using watabou::noosa::Game;

// Java: public ShieldHalo( CharSprite sprite ) (:31-47)
ShieldHalo::ShieldHalo(actors::sprites::CharSprite* sprite)
    : Halo(sprite != nullptr
               ? static_cast<float>(
                     std::sqrt(std::pow(sprite->widthScaled() / 2.0f, 2) +
                               std::pow(sprite->heightScaled() / 2.0f, 2)))
               : 0.0f,
           0xBBAACC, 1.0f) {
	// Java: super( sqrt( pow(sprite.width()/2, 2) + pow(sprite.height()/2, 2) ),
	//              0xBBAACC, 1f );
	// Headless (no sprite) the radius is 0, like Java's NPE-free null case.
	am = -0.33f;
	aa = +0.33f;

	target = sprite;

	phase = 1;
}

// Java: @Override public void update() (:49-66)
void ShieldHalo::update() {
	Halo::update();

	if (phase < 1) {
		if ((phase -= Game::elapsed) <= 0) {
			killAndErase();
		} else {
			scale.set((2 - phase) * radius_ / RADIUS);
			am = phase * (-1);
			aa = phase * (+1);
		}
	}

	if (target != nullptr) {
		// Java: if (visible = target.visible) { PointF p = target.center();
		//                                   point( p.x, p.y ); }
		visible = target->visible;
		if (visible) {
			watabou::utils::PointF p = target->center();
			point(p.x, p.y);
		}
	}
}

// Java: @Override public void draw() (:68-73)
void ShieldHalo::draw() {
	// Java: Blending.setLightMode(); super.draw(); Blending.setNormalMode();
	watabou::noosa::Renderer* renderer = Game::renderer();
	if (renderer != nullptr) renderer->setLightMode();
	Halo::draw();
	if (renderer != nullptr) renderer->setNormalMode();
}

// Java: public void putOut() (:75-77)
void ShieldHalo::putOut() {
	phase = 0.999f;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
