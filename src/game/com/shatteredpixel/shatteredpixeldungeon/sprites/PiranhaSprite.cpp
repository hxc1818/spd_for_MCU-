// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.PiranhaSprite.
// See PiranhaSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/PiranhaSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public PiranhaSprite() (:31-54)
PiranhaSprite::PiranhaSprite() {
	renderShadow = false;
	perspectiveRaise = 0.2f;

	// Java: texture( Assets.Sprites.PIRANHA );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::PIRANHA, 12, 16);

	idle_ = headless::animation(8, true, frames, {0, 1, 2, 1});

	run_ = headless::animation(20, true, frames, {0, 1, 2, 1});

	attack_ = headless::animation(20, false, frames,
	                              {3, 4, 5, 6, 7, 8, 9, 10, 11});

	die_ = headless::animation(4, false, frames, {12, 13, 14});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:56-60)
void PiranhaSprite::link(Char& ch) {
	CharSprite::link(ch);
	renderShadow = false;
}

// Java: @Override public void onComplete( Animation anim ) (:62-69)
void PiranhaSprite::onComplete(Animation& anim) {
	MobSprite::onComplete(anim);

	if (&anim == attack_.get()) {
		// Java: GameScene.ripple( ch.pos );
		if (ch == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "PiranhaSprite::onComplete(): ch is null (Java NPE'd at "
			    "ch.pos, PiranhaSprite.java:67)");
		}
		scenes::GameScene::ripple(ch->pos);
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
