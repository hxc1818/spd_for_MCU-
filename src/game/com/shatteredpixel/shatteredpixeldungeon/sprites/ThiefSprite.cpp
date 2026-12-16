// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.ThiefSprite.
// See ThiefSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ThiefSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

ThiefSprite::ThiefSprite() {
	// Java: texture( Assets.Sprites.THIEF ); 
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::THIEF, 12, 13);

	idle_ = headless::animation(1, true, frames, {0, 0, 0, 1, 0, 0, 0, 0, 1});

	run_ = headless::animation(15, true, frames, {0, 0, 2, 3, 3, 4});

	die_ = headless::animation(10, false, frames, {5, 6, 7, 8, 9});

	attack_ = headless::animation(12, false, frames, {10, 11, 12, 0});

	idle();
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
