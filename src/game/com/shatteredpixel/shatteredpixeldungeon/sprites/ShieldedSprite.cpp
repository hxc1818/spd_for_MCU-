// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.ShieldedSprite.
// See ShieldedSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ShieldedSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

ShieldedSprite::ShieldedSprite() {
	// Java: texture( Assets.Sprites.BRUTE ); 
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::BRUTE, 12, 16);

	idle_ = headless::animation(2, true, frames, {21, 21, 21, 22, 21, 21, 22, 22});

	run_ = headless::animation(12, true, frames, {25, 26, 27, 28});

	attack_ = headless::animation(12, false, frames, {23, 24});

	die_ = headless::animation(12, false, frames, {29, 30, 31});

	play(idle_);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
