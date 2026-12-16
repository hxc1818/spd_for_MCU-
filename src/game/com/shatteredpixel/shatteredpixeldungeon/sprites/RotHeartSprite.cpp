// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.RotHeartSprite.
// See RotHeartSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RotHeartSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public RotHeartSprite() (:35-57)
RotHeartSprite::RotHeartSprite() {
	perspectiveRaise = 0.2f;

	// Java: texture( Assets.Sprites.ROT_HEART );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::ROT_HEART, 16, 16);

	idle_ = headless::animation(1, true, frames, {0});

	run_ = headless::animation(1, true, frames, {0});

	attack_ = headless::animation(1, false, frames, {0});

	die_ = headless::animation(8, false, frames,
	                          {1, 2, 3, 4, 5, 6, 7, 7, 7});

	play(idle_);
}

// Java: @Override public void link( Char ch ) (:59-69)
void RotHeartSprite::link(Char& ch) {
	CharSprite::link(ch);

	renderShadow = false;

	if (cloud == nullptr) {
		cloud = emitter();
		// Java dereferences emitter() unconditionally; guarded for the
		// headless pool.
		if (cloud != nullptr) {
			cloud->pour(effects::Speck::factory(effects::Speck::TOXIC), 0.7f);
		}
	}
}

// Java: @Override public void turnTo(int from, int to) (:71-74) -- do nothing.
void RotHeartSprite::turnTo(int from, int to) {
	(void)from;
	(void)to;
}

// Java: @Override public void update() (:76-84)
void RotHeartSprite::update() {
	MobSprite::update();

	if (cloud != nullptr) {
		cloud->visible = visible;
	}
}

// Java: @Override public void die() (:86-93)
void RotHeartSprite::die() {
	MobSprite::die();

	if (cloud != nullptr) {
		cloud->on = false;
	}
}

// Java: @Override public int blood() (:95-98)
int RotHeartSprite::blood() {
	return 0xFF88CC44;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
