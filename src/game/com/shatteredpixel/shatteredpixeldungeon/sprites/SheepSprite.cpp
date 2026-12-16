// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.SheepSprite.
// See SheepSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SheepSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

SheepSprite::SheepSprite() {
	// Java: texture( Assets.Sprites.SHEEP ); 
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::SHEEP, 16, 15);

	idle_ = headless::animation(8, true, frames, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 0});

	die_ = headless::animation(20, false, frames, {0});

	run_ = headless::clone(idle_);

	attack_ = headless::clone(idle_);

	play(idle_);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
