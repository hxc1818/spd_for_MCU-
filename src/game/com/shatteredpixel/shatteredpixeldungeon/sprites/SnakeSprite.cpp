// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.SnakeSprite.
// See SnakeSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SnakeSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

SnakeSprite::SnakeSprite() {
	// Java: texture( Assets.Sprites.SNAKE ); 
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::SNAKE, 12, 11);

	idle_ = headless::animation(10, true, frames, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 3, 2, 1, 1});

	run_ = headless::animation(8, true, frames, {4, 5, 6, 7});

	attack_ = headless::animation(15, false, frames, {8, 9, 10, 9, 0});

	die_ = headless::animation(10, false, frames, {11, 12, 13});

	play(idle_);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
