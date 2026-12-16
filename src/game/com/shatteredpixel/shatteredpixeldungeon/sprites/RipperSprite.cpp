// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.RipperSprite.
// See RipperSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RipperSprite.h"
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

// Java: public RipperSprite() (:37-66)
RipperSprite::RipperSprite() {
	// Java field initializer: private boolean alt = Random.Int(2) == 0;
	alt = watabou::utils::Random::Int(2) == 0;

	// Java: texture( Assets.Sprites.RIPPER );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::RIPPER, 15, 14);

	idle_ = headless::animation(4, true, frames, {1, 0, 1, 2});

	run_ = headless::animation(15, true, frames, {3, 4, 5, 6, 7, 8});

	attack_ = headless::animation(12, false, frames, {0, 9, 10, 9});

	stab = headless::animation(12, false, frames, {0, 9, 11, 9});

	prep = headless::animation(1, true, frames, {9});

	leap = headless::animation(1, true, frames, {12});

	die_ = headless::animation(15, false, frames, {1, 13, 14, 15, 16});

	play(idle_);
}

// Java: public void leapPrep( int cell ) (:68-71)
void RipperSprite::leapPrep(int cell) {
	turnTo(ch->pos, cell);
	play(prep);
}

// Java: @Override public void jump( int from, int to, float height,
// float duration, Callback callback ) (:73-77)
void RipperSprite::jump(int from, int to, float height, float duration,
                        const spd::Ref<watabou::utils::Callback>& callback) {
	CharSprite::jump(from, to, height, duration, callback);
	play(leap);
}

// Java: @Override public void attack( int cell ) (:79-86)
void RipperSprite::attack(int cell) {
	MobSprite::attack(cell);
	if (alt) {
		play(stab);
	}
	alt = !alt;
}

// Java: @Override public void onComplete( Animation anim ) (:88-91)
void RipperSprite::onComplete(Animation& anim) {
	if (&anim == stab.get()) {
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
