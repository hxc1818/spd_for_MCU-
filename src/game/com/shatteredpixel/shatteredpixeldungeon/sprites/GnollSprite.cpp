// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GnollSprite.
// See GnollSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollSprite.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public GnollSprite() (:28-47)
GnollSprite::GnollSprite() {
	// Java: texture( Assets.Sprites.GNOLL ); -- TODO(Assets).
	const watabou::noosa::TextureFilm frames = headless::film(12, 15);

	idle_ = headless::animation(2, true, frames, {0, 0, 0, 1, 0, 0, 1, 1});

	run_ = headless::animation(12, true, frames, {4, 5, 6, 7});

	attack_ = headless::animation(12, false, frames, {2, 3, 0});

	die_ = headless::animation(12, false, frames, {8, 9, 10});

	play(idle_);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
