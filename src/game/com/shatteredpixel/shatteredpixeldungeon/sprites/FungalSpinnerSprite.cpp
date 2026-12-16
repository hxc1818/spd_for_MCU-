// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.FungalSpinnerSprite.
// See FungalSpinnerSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FungalSpinnerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public FungalSpinnerSprite() (:26-47)
FungalSpinnerSprite::FungalSpinnerSprite() {
	perspectiveRaise = 0.0f;

	// Java: texture( Assets.Sprites.FUNGAL_SPINNER );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::FUNGAL_SPINNER, 16, 16);

	idle_ = headless::animation(10, true, frames, {0, 0, 0, 0, 0, 1, 0, 1});

	run_ = headless::animation(15, true, frames, {0, 2, 0, 3});

	attack_ = headless::animation(12, false, frames, {0, 4, 5, 0});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(12, false, frames, {6, 7, 8, 9});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:49-59)
void FungalSpinnerSprite::link(Char& ch) {
	MobSprite::link(ch);
	if (parent != nullptr) {
		parent->sendToBack(this);
		// Java: if (aura != null) parent.sendToBack(aura); -- CharSprite has
		// no aura field in this port (the Aura gizmo is unported).
	}
	renderShadow = false;
}

// Java: public void zap(int cell) (:61-75)
void FungalSpinnerSprite::zap(int cell) {
	CharSprite::zap(cell);
	// Java: MagicMissile.boltFromChar(parent, MagicMissile.FOLIAGE, this,
	// cell, callback { ((Spinner)ch).shootWeb(); });
	//       Sample.INSTANCE.play( Assets.Sounds.MISS );
	// MagicMissile and Sample are unported; the completion callback belongs to
	// the bolt, so the web is not thrown from here.
}

// Java: @Override public void onComplete(MovieClip.Animation anim) (:77-82)
void FungalSpinnerSprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		play(run_);
	}
	MobSprite::onComplete(anim);
}

// Java: @Override public int blood() (:84-87)
int FungalSpinnerSprite::blood() {
	return 0xFF88CC44;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
