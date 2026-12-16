// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.MonkSprite.
// See MonkSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MonkSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public MonkSprite() (:32-55)
MonkSprite::MonkSprite() {
	// Java: texture( Assets.Sprites.MONK );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::MONK, 15, 14);

	idle_ = headless::animation(6, true, frames, {1, 0, 1, 2});

	run_ = headless::animation(15, true, frames, {11, 12, 13, 14, 15, 16});

	attack_ = headless::animation(12, false, frames, {3, 4, 3, 4});

	kick = headless::animation(10, false, frames, {5, 6, 5});

	die_ = headless::animation(15, false, frames, {1, 7, 8, 8, 9, 10});

	play(idle_);
}

// Java: @Override public void attack( int cell ) (:57-63)
void MonkSprite::attack(int cell) {
	MobSprite::attack(cell);
	if (watabou::utils::Random::Float() < 0.5f) {
		play(kick);
	}
}

// Java: @Override public void onComplete( Animation anim ) (:65-68)
void MonkSprite::onComplete(Animation& anim) {
	if (&anim == kick.get()) {
		MobSprite::onComplete(*attack_);
	} else {
		MobSprite::onComplete(anim);
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
