// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.TorchHalo.
// See TorchHalo.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/TorchHalo.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/PointF.h"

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

// Java Halo's constructor: a (2*RADIUS+1) square, transparent, with a
// soft white radial glow built from concentric circles every 2 px:
//   pixmap.setColor( 0xFFFFFF08 ); pixmap.fillCircle(...)
// Pixmap colours are RGBA8888; Bitmap stores 0xAARRGGBB (Bitmap.h), so the
// same colour (white, alpha 0x08) is 0x08FFFFFF here.
spd::Ref<Texture> makeHaloTexture() {
	const int radius = TorchHalo::RADIUS;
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

// Java: public TorchHalo( CharSprite sprite ) (:32-38)
TorchHalo::TorchHalo(actors::sprites::CharSprite* sprite) : Image(makeHaloTexture()) {
	// Java Halo( float radius, int color, float brightness ):
	//   hardlight( color ); alpha( this.brightness = brightness );
	//   radius( radius );
	hardlight(0xFFDDCC);
	brightness = 0.2f;
	alpha(brightness);
	radius(20);

	target = sprite;
	am = 0;
}

// Java Halo.radius( float value ): scale.set( (this.radius = value) / RADIUS )
void TorchHalo::radius(float value) {
	radius_ = value;
	scale.set(radius_ / RADIUS);
}

// Java: @Override public void update() (:40-61)
void TorchHalo::update() {
	Image::update();

	if (phase < 0) {
		if ((phase += Game::elapsed) >= 0) {
			killAndErase();
		} else {
			scale.set((2 + phase) * radius_ / RADIUS);
			am = -phase * brightness;
		}
	} else if (phase < 1) {
		if ((phase += 2 * Game::elapsed) >= 1) {
			phase = 1;
		}
		scale.set(phase * radius_ / RADIUS);
		am = phase * brightness;
	}

	if (target != nullptr) {
		// Java: point( target.x + target.width() / 2,
		//              target.y + target.height() / 2 );
		watabou::utils::PointF p(target->x + target->widthScaled() / 2,
		                         target->y + target->heightScaled() / 2);
		point(p);
	}
}

// Java: @Override public void draw() (:63-68)
void TorchHalo::draw() {
	// Java: Blending.setLightMode(); super.draw(); Blending.setNormalMode();
	watabou::noosa::Renderer* renderer = Game::renderer();
	if (renderer != nullptr) renderer->setLightMode();
	Image::draw();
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
