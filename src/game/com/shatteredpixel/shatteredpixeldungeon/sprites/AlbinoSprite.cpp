// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.AlbinoSprite.
// See AlbinoSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/AlbinoSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public AlbinoSprite() (:28-46)
AlbinoSprite::AlbinoSprite() {
	// Java: texture( Assets.Sprites.RAT );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::RAT, 16, 15);

	idle_ = headless::animation(2, true, frames, {16, 16, 16, 17});

	run_ = headless::animation(10, true, frames, {22, 23, 24, 25, 26});

	attack_ = headless::animation(15, false, frames, {18, 19, 20, 21});

	die_ = headless::animation(10, false, frames, {27, 28, 29, 30});

	play(idle_);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
