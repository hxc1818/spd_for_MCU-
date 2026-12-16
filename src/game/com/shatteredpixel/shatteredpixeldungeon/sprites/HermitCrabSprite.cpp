// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.HermitCrabSprite.
// See HermitCrabSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HermitCrabSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public HermitCrabSprite() (:27-42)
HermitCrabSprite::HermitCrabSprite() {
	// Java: texture( Assets.Sprites.CRAB );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::CRAB, 16, 16);

	const int c = 16;

	idle_ = headless::animation(5, true, frames, {0 + c, 1 + c, 0 + c, 2 + c});

	// Java: slower run animation.
	run_ = headless::animation(10, true, frames, {3 + c, 4 + c, 5 + c, 6 + c});

	attack_ = headless::animation(12, false, frames, {7 + c, 8 + c, 9 + c});

	die_ = headless::animation(12, false, frames, {10 + c, 11 + c, 12 + c, 13 + c});

	play(idle_);
}

// Java: @Override public int blood() (:44)
int HermitCrabSprite::blood() {
	return 0xFFFFEA80;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
