// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.KingSprite.
// See KingSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/KingSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public KingSprite() (:28-47)
KingSprite::KingSprite() {
	// Java: texture( Assets.Sprites.KING );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::KING, 16, 16);

	idle_ = headless::animation(12, true, frames,
	                            {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2});

	run_ = headless::animation(15, true, frames, {3, 4, 5, 6, 7, 8});

	attack_ = headless::animation(15, false, frames, {9, 10, 11});

	die_ = headless::animation(8, false, frames, {12, 13, 14, 15});

	play(idle_);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
