// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.LarvaSprite.
// See LarvaSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/LarvaSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public LarvaSprite() (:26-43)
LarvaSprite::LarvaSprite() {
	// Java: texture( Assets.Sprites.LARVA );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::LARVA, 12, 8);

	idle_ = headless::animation(5, true, frames, {4, 4, 4, 4, 4, 5, 5});

	run_ = headless::animation(12, true, frames, {0, 1, 2, 3});

	attack_ = headless::animation(15, false, frames, {6, 5, 7});

	die_ = headless::animation(10, false, frames, {8});

	play(idle_);
}

// Java: @Override public int blood() (:45-48)
int LarvaSprite::blood() {
	return 0xbbcc66;
}

// Java: @Override public void die() (:50-53)
void LarvaSprite::die() {
	// Java: Splash.at( center(), blood(), 10 );
	effects::Splash::at(center(), blood(), 10);
	MobSprite::die();
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
