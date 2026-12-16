// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.BeeSprite.
// See BeeSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/BeeSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public BeeSprite() (:28-47)
BeeSprite::BeeSprite() {
	// Java: texture( Assets.Sprites.BEE );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::BEE, 16, 16);

	idle_ = headless::animation(12, true, frames, {0, 1, 1, 0, 2, 2});

	run_ = headless::animation(15, true, frames, {0, 1, 1, 0, 2, 2});

	attack_ = headless::animation(20, false, frames, {3, 4, 5, 6});

	die_ = headless::animation(20, false, frames, {7, 8, 9, 10});

	play(idle_);
}

// Java: @Override public int blood() (:49-51)
int BeeSprite::blood() {
	return 0xffd500;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
