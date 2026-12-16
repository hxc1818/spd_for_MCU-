// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.TormentedSpiritSprite.
// See TormentedSpiritSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/TormentedSpiritSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public TormentedSpiritSprite() (:29-44)
TormentedSpiritSprite::TormentedSpiritSprite() {
	const int c = 9;

	// Java: texture( Assets.Sprites.WRAITH );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::WRAITH, 14, 15);

	idle_ = headless::animation(5, true, frames, {c + 0, c + 1});

	run_ = headless::animation(10, true, frames, {c + 0, c + 1});

	attack_ = headless::animation(10, false, frames, {c + 0, c + 2, c + 3});

	die_ = headless::animation(8, false, frames,
	                          {c + 0, c + 4, c + 5, c + 6, c + 7});

	play(idle_);
}

// Java: @Override public int blood() (:48-51)
int TormentedSpiritSprite::blood() {
	return 0x88BB0000;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
