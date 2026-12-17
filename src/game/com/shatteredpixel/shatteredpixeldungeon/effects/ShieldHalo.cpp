// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.ShieldHalo.
// See ShieldHalo.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/ShieldHalo.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/PointF.h"

#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using watabou::noosa::Bitmap;
using watabou::noosa::Game;
using watabou::noosa::Texture;

namespace {

// Same Halo texture generator as TorchHalo.cpp (see there): a transparent
// square with a soft white radial glow, white at alpha 0x08.
spd::Ref<Texture> makeHaloTexture() {
	const int radius = ShieldHalo::RADIUS;
	const int size = 2 * radius + 1;
	auto bitmap = spd::makeRef<Bitmap>(size, size, 0x00000000u);

	const uint32_t glow = 0x08FFFFFFu;
	for (int i = 0; i < radius; i += 2) {
		const int r = radius - i;
		const int r2 = r * r;
		for (int y = -r; y <= r; y++) {
			for (int x = -r; x <= r; x++) {
				if (x * x + y * y <= r2) {
					bitmap->set(radius + x, radius + y, glow);
				}
			}
		}
	}
	return spd::makeRef<Texture>(bitmap);
}

}  // namespace

// Java: public ShieldHalo( CharSprite sprite ) (:31-47)
ShieldHalo::ShieldHalo(actors::sprites::CharSprite* sprite) : Image(makeHaloTexture()) {
	// Java: super( sqrt( pow(sprite.width()/2, 2) + pow(sprite.height()/2, 2) ),
	//              0xBBAACC, 1f );
	// Headless (no sprite) the radius is 0, like Java's NPE-free null case.
	float haloRadius = 0.0f;
	if (sprite != nullptr) {
		haloRadius = static_cast<float>(
		    std::sqrt(std::pow(sprite->widthScaled() / 2.0f, 2) +
		              std::pow(sprite->heightScaled() / 2.0f, 2)));
	}
	hardlight(0xBBAACC);
	brightness = 1.0f;
	alpha(brightness);
	radius(haloRadius);

	am = -0.33f;
	aa = +0.33f;

	target = sprite;

	phase = 1;
}

// Java Halo.radius( float value ): scale.set( (this.radius = value) / RADIUS )
void ShieldHalo::radius(float value) {
	radius_ = value;
	scale.set(radius_ / RADIUS);
}

// Java: @Override public void update() (:49-66)
void ShieldHalo::update() {
	Image::update();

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
			point(p);
		}
	}
}

// Java: @Override public void draw() (:68-73)
void ShieldHalo::draw() {
	// Java: Blending.setLightMode(); super.draw(); Blending.setNormalMode();
	watabou::noosa::Renderer* renderer = Game::renderer();
	if (renderer != nullptr) renderer->setLightMode();
	Image::draw();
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
