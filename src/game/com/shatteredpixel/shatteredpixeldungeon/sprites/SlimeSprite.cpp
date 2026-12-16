// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.SlimeSprite.
// See SlimeSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SlimeSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

SlimeSprite::SlimeSprite() {
	// Java: texture( Assets.Sprites.SLIME ); 
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::SLIME, 14, 12);

	idle_ = headless::animation(3, true, frames, {0, 1, 1, 0});

	run_ = headless::animation(10, true, frames, {0, 2, 3, 3, 2, 0});

	attack_ = headless::animation(15, false, frames, {2, 3, 4, 6, 5});

	die_ = headless::animation(10, false, frames, {0, 5, 6, 7});

	play(idle_);
}

int SlimeSprite::blood() {
	return 0xff88cc44;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
