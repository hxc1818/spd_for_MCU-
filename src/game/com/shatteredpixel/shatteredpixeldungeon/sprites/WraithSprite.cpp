// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.WraithSprite.
// See WraithSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WraithSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

WraithSprite::WraithSprite() {
	// Java: texture( Assets.Sprites.WRAITH ); 
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::WRAITH, 14, 15);

	idle_ = headless::animation(5, true, frames, {0, 1});

	run_ = headless::animation(10, true, frames, {0, 1});

	attack_ = headless::animation(10, false, frames, {0, 2, 3});

	die_ = headless::animation(8, false, frames, {0, 4, 5, 6, 7});

	play(idle_);
}

int WraithSprite::blood() {
	return 0x88000000;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
