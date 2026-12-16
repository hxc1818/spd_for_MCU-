// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.SpinnerSprite.
// See SpinnerSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpinnerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public SpinnerSprite() (:35-47)
SpinnerSprite::SpinnerSprite() {
	perspectiveRaise = 0.0f;

	// Java: texture( Assets.Sprites.SPINNER );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::SPINNER, 16, 16);

	idle_ = headless::animation(10, true, frames, {0, 0, 0, 0, 0, 1, 0, 1});

	run_ = headless::animation(15, true, frames, {0, 2, 0, 3});

	attack_ = headless::animation(12, false, frames, {0, 4, 5, 0});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(12, false, frames, {6, 7, 8, 9});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:49-59)
void SpinnerSprite::link(Char& ch) {
	CharSprite::link(ch);
	if (parent != nullptr) {
		parent->sendToBack(this);
		// Java: if (aura != null) parent.sendToBack(aura); -- CharSprite has
		// no aura field in this port (the Aura gizmo is unported).
	}
	renderShadow = false;
}

// Java: public void zap( int cell ) (:61-75)
void SpinnerSprite::zap(int cell) {
	CharSprite::zap(cell);

	// Java:
	//   MagicMissile.boltFromChar( parent, MagicMissile.MAGIC_MISSILE, this,
	//       cell, new Callback() { public void call() {
	//           ((Spinner)ch).shootWeb(); } } );
	//   Sample.INSTANCE.play( Assets.Sounds.MISS );
	// Bolt spawning is effect wiring the sprites batch does not do (see the
	// header); the ((Spinner)ch) callback and Sample ride on it.
}

// Java: @Override public void onComplete( Animation anim ) (:77-84)
void SpinnerSprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		play(run_);
	}
	MobSprite::onComplete(anim);
}

// Java: @Override public int blood() (:86-89)
int SpinnerSprite::blood() {
	return 0xFFBFE5B8;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
