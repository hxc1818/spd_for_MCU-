// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.RatSprite.
// See RatSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

RatSprite::RatSprite() {
	// Java: texture( Assets.Sprites.RAT ); 
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::RAT, 16, 15);

	idle_ = headless::animation(2, true, frames, {0, 0, 0, 1});

	run_ = headless::animation(10, true, frames, {6, 7, 8, 9, 10});

	attack_ = headless::animation(15, false, frames, {2, 3, 4, 5, 0});

	die_ = headless::animation(10, false, frames, {11, 12, 13, 14});

	play(idle_);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
