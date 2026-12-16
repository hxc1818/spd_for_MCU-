// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.CausticSlimeSprite.
// See CausticSlimeSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CausticSlimeSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public CausticSlimeSprite() (:28-50)
CausticSlimeSprite::CausticSlimeSprite() {
	// Java: texture( Assets.Sprites.SLIME );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::SLIME, 14, 12);

	const int c = 9;

	idle_ = headless::animation(3, true, frames, {c + 0, c + 1, c + 1, c + 0});

	run_ = headless::animation(10, true, frames,
	                          {c + 0, c + 2, c + 3, c + 3, c + 2, c + 0});

	attack_ = headless::animation(15, false, frames,
	                              {c + 2, c + 3, c + 4, c + 6, c + 5});

	die_ = headless::animation(10, false, frames, {c + 0, c + 5, c + 6, c + 7});

	play(idle_);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
