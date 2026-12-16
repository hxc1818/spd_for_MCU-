// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.RotLasherSprite.
// See RotLasherSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RotLasherSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

RotLasherSprite::RotLasherSprite() {
	// Java: texture( Assets.Sprites.ROT_LASH ); 
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::ROT_LASH, 12, 16);

	idle_ = headless::animation(0, true, frames, {0});

	run_ = headless::animation(0, true, frames, {0});

	attack_ = headless::animation(24, false, frames, {0, 1, 2, 2, 1});

	die_ = headless::animation(12, false, frames, {3, 4, 5, 6});

	play(idle_);
}

int RotLasherSprite::blood() {
	return 0xff88cc44;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
