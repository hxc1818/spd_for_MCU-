// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.BatSprite.
// See BatSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/BatSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public BatSprite() (:28-47)
BatSprite::BatSprite() {
	// Java: texture( Assets.Sprites.BAT );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::BAT, 15, 15);

	idle_ = headless::animation(8, true, frames, {0, 1});

	run_ = headless::animation(12, true, frames, {0, 1});

	attack_ = headless::animation(12, false, frames, {2, 3, 0, 1});

	die_ = headless::animation(12, false, frames, {4, 5, 6});

	play(idle_);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
