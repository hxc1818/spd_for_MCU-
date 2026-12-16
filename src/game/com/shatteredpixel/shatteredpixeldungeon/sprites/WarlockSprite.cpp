// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.WarlockSprite.
// See WarlockSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WarlockSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public WarlockSprite() (:33-48)
WarlockSprite::WarlockSprite() {
	// Java: texture( Assets.Sprites.WARLOCK );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::WARLOCK, 12, 15);

	idle_ = headless::animation(2, true, frames, {0, 0, 0, 1, 0, 0, 1, 1});

	run_ = headless::animation(15, true, frames, {0, 2, 3, 4});

	attack_ = headless::animation(12, false, frames, {0, 5, 6});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(15, false, frames, {0, 7, 8, 8, 9, 10});

	play(idle_);
}

// Java: @Override public void zap( int cell ) (:54-69)
void WarlockSprite::zap(int cell) {
	CharSprite::zap(cell);

	// Java:
	//   MagicMissile.boltFromChar( parent, MagicMissile.SHADOW, this, cell,
	//       new Callback() { public void call() {
	//           ((Warlock)ch).onZapComplete(); } } );
	//   Sample.INSTANCE.play( Assets.Sounds.ZAP );
	// Bolt spawning is effect wiring the sprites batch does not do (see the
	// header); the ((Warlock)ch) callback and Sample ride on it.
}

// Java: @Override public void onComplete( Animation anim ) (:71-78)
void WarlockSprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		idle();
	}
	MobSprite::onComplete(anim);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
