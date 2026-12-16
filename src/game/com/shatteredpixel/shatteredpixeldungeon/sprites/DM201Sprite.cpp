// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.DM201Sprite.
// See DM201Sprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DM201Sprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public DM201Sprite() (:30-50)
DM201Sprite::DM201Sprite() {
	// Java: texture( Assets.Sprites.DM200 );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::DM200, 21, 18);

	const int c = 12;

	idle_ = headless::animation(2, true, frames, {c + 0, c + 1});

	run_ = headless::clone(idle_);

	attack_ = headless::animation(15, false, frames, {c + 4, c + 5, c + 6});

	zap_ = headless::animation(15, false, frames, {c + 7, c + 8, c + 8, c + 7});

	die_ = headless::animation(8, false, frames, {c + 9, c + 10, c + 11});

	play(idle_);
}

// Java: @Override public void place(int cell) (:52-57)
void DM201Sprite::place(int cell) {
	if (parent != nullptr) {
		parent->bringToFront(this);
	}
	CharSprite::place(cell);
}

// Java: @Override public void die() (:59-63)
void DM201Sprite::die() {
	// Java: emitter().burst( Speck.factory( Speck.WOOL ), 8 ); -- unported.
	MobSprite::die();
}

// Java: public void zap(int cell) (:65-83)
void DM201Sprite::zap(int cell) {
	CharSprite::zap(cell);

	// Java: MagicMissile.boltFromChar(parent, MagicMissile.CORROSION, this,
	//       cell, callback { Sample...; ((DM201)ch).onZapComplete(); });
	//       Sample.INSTANCE.play( Assets.Sounds.MISS, 1f, 1.5f );
	//       GLog.w(Messages.get(DM201.class, "vent"));
	// MagicMissile, Sample, Messages and GLog are unported.
}

// Java: @Override public void onComplete(Animation anim) (:85-92)
void DM201Sprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		idle();
	}
	MobSprite::onComplete(anim);
}

// Java: @Override public int blood() (:94-97)
int DM201Sprite::blood() {
	return 0xFFFFFF88;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
