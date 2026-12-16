// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.StatueSprite.
// See StatueSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/StatueSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/utils/GameMath.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public StatueSprite() (:31-48)
StatueSprite::StatueSprite() {
	// Java: texture( Assets.Sprites.STATUE );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::STATUE, 12, 15);

	idle_ = headless::animation(2, true, frames, {0, 0, 0, 0, 0, 1, 1});

	run_ = headless::animation(15, true, frames, {2, 3, 4, 5, 6, 7});

	attack_ = headless::animation(12, false, frames, {8, 9, 10});

	die_ = headless::animation(5, false, frames, {11, 12, 13, 14, 15, 15});

	play(idle_);
}

// Java: public void setArmor( int tier ) (:53-70)
void StatueSprite::setArmor(int tier) {
	const int c = tierFrames[static_cast<int>(watabou::utils::GameMath::gate(
	    0, static_cast<float>(tier), 5))];

	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::STATUE, 12, 15);

	idle_->setFrames(frames, {0 + c, 0 + c, 0 + c, 0 + c, 0 + c, 1 + c,
	                          1 + c});
	run_->setFrames(frames, {2 + c, 3 + c, 4 + c, 5 + c, 6 + c, 7 + c});
	attack_->setFrames(frames, {8 + c, 9 + c, 10 + c});
	// death animation is always armorless

	// Java: play( idle, true ); -- MovieClip's two-argument overload.
	watabou::noosa::MovieClip::play(idle_, true);
}

// Java: @Override public int blood() (:72-75)
int StatueSprite::blood() {
	return 0xFFCDCDB7;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
