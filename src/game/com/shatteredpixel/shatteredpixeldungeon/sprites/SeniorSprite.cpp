// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.SeniorSprite.
// See SeniorSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SeniorSprite.h"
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

// Java: public SeniorSprite() (:32-55)
SeniorSprite::SeniorSprite() {
	// Java: texture( Assets.Sprites.MONK );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::MONK, 15, 14);

	idle_ = headless::animation(6, true, frames, {18, 17, 18, 19});

	run_ = headless::animation(15, true, frames, {28, 29, 30, 31, 32, 33});

	attack_ = headless::animation(12, false, frames, {20, 21, 20, 21});

	kick = headless::animation(10, false, frames, {22, 23, 22});

	die_ = headless::animation(15, false, frames, {18, 24, 25, 25, 26, 27});

	play(idle_);
}

// Java: @Override public void attack( int cell ) (:57-63)
void SeniorSprite::attack(int cell) {
	MobSprite::attack(cell);
	if (watabou::utils::Random::Float() < 0.3f) {
		play(kick);
	}
}

// Java: @Override public void onComplete( Animation anim ) (:65-68)
void SeniorSprite::onComplete(Animation& anim) {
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
