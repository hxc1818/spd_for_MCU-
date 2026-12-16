// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.YogSprite.
// See YogSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/YogSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public YogSprite() (:31-45)
YogSprite::YogSprite() {
	perspectiveRaise = 5 / 16.0f;

	// Java: texture( Assets.Sprites.YOG );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::YOG, 20, 19);

	idle_ = headless::animation(10, true, frames,
	                           {0, 1, 2, 2, 1, 0, 3, 4, 4, 3, 0, 5, 6, 6, 5});

	run_ = headless::animation(12, true, frames, {0});

	attack_ = headless::animation(12, false, frames, {0});

	die_ = headless::animation(10, false, frames, {0, 7, 8, 9});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:48-52)
void YogSprite::link(Char& ch) {
	CharSprite::link(ch);
	renderShadow = false;
}

// Java: @Override public void die() (:54-60)
void YogSprite::die() {
	MobSprite::die();

	effects::Splash::at(center(), blood(), 12);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
