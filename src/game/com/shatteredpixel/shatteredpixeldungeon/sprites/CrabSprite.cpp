// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.CrabSprite.
// See CrabSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CrabSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public CrabSprite() (:28-41)
CrabSprite::CrabSprite() {
	// Java: texture( Assets.Sprites.CRAB );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::CRAB, 16, 16);

	idle_ = headless::animation(5, true, frames, {0, 1, 0, 2});

	run_ = headless::animation(15, true, frames, {3, 4, 5, 6});

	attack_ = headless::animation(12, false, frames, {7, 8, 9});

	die_ = headless::animation(12, false, frames, {10, 11, 12, 13});

	play(idle_);
}

// Java: @Override public int blood() (:42)
int CrabSprite::blood() {
	return 0xFFFFEA80;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
