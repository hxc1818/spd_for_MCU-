// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.BanditSprite.
// See BanditSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/BanditSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public BanditSprite() (:28-46)
BanditSprite::BanditSprite() {
	// Java: texture( Assets.Sprites.THIEF );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::THIEF, 12, 13);

	idle_ = headless::animation(1, true, frames,
	                            {21, 21, 21, 22, 21, 21, 21, 21, 22});

	run_ = headless::animation(15, true, frames, {21, 21, 23, 24, 24, 25});

	die_ = headless::animation(10, false, frames, {25, 27, 28, 29, 30});

	attack_ = headless::animation(12, false, frames, {31, 32, 33});

	idle();
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
