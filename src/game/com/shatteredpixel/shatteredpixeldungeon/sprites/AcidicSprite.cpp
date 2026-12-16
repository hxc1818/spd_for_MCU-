// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.AcidicSprite.
// See AcidicSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/AcidicSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public AcidicSprite() (:29-51)
AcidicSprite::AcidicSprite() : ScorpioSprite() {
	// Java: texture( Assets.Sprites.SCORPIO );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::SCORPIO, 17, 17);

	idle_ = headless::animation(
	    12, true, frames,
	    {15, 15, 15, 15, 15, 15, 15, 15, 16, 17, 16, 17, 16, 17});

	run_ = headless::animation(4, true, frames, {20, 21});

	attack_ = headless::animation(15, false, frames, {15, 18, 19});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(12, false, frames, {15, 22, 23, 24, 25});

	play(idle_);
}

// Java: @Override public int blood() (:53-56)
int AcidicSprite::blood() {
	return 0xFF66FF22;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
