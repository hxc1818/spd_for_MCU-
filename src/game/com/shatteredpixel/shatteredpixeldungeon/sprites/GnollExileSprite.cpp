// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GnollExileSprite.
// See GnollExileSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollExileSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public GnollExileSprite() (:26-40)
GnollExileSprite::GnollExileSprite() {
	// Java: texture( Assets.Sprites.GNOLL );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::GNOLL, 12, 15);

	const int c = 21;

	idle_ = headless::animation(2, true, frames,
	                            {0 + c, 0 + c, 0 + c, 1 + c, 0 + c, 0 + c,
	                             1 + c, 1 + c});

	run_ = headless::animation(12, true, frames, {4 + c, 5 + c, 6 + c, 7 + c});

	attack_ = headless::animation(12, false, frames, {2 + c, 3 + c, 0 + c});

	die_ = headless::animation(12, false, frames, {8 + c, 9 + c, 10 + c});

	play(idle_);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
