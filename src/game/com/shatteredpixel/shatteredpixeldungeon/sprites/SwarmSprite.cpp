// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.SwarmSprite.
// See SwarmSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SwarmSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

SwarmSprite::SwarmSprite() {
	// Java: texture( Assets.Sprites.SWARM ); 
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::SWARM, 16, 16);

	idle_ = headless::animation(15, true, frames, {0, 1, 2, 3, 4, 5});

	run_ = headless::animation(15, true, frames, {0, 1, 2, 3, 4, 5});

	attack_ = headless::animation(20, false, frames, {6, 7, 8, 9});

	die_ = headless::animation(15, false, frames, {10, 11, 12, 13, 14});

	play(idle_);
}

int SwarmSprite::blood() {
	return 0xff8ba077;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
