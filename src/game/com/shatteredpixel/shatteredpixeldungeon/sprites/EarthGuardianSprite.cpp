// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.EarthGuardianSprite.
// See EarthGuardianSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/EarthGuardianSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public EarthGuardianSprite() (:27-41)
EarthGuardianSprite::EarthGuardianSprite() {
	// Java: texture( Assets.Sprites.GUARDIAN );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::GUARDIAN, 12, 15);

	idle_ = headless::animation(2, true, frames, {0, 0, 0, 0, 0, 1, 1});

	run_ = headless::animation(15, true, frames, {2, 3, 4, 5, 6, 7});

	attack_ = headless::animation(12, false, frames, {8, 9, 10});

	die_ = headless::animation(5, false, frames, {11, 12, 13, 14, 15, 15});

	play(idle_);
}

// Java: @Override public int blood() (:42)
int EarthGuardianSprite::blood() {
	return 0xFF966400;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
