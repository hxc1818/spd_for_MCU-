// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.DM200Sprite.
// See DM200Sprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DM200Sprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public DM200Sprite() (:30-53)
DM200Sprite::DM200Sprite() : DM200Sprite(0) {}

// C++ stand-in for Java's constructor calling the virtual texOffset().
DM200Sprite::DM200Sprite(int texOffset) {
	const int c = texOffset;

	// Java: texture( Assets.Sprites.DM200 );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::DM200, 21, 18);

	idle_ = headless::animation(10, true, frames, {c + 0, c + 1});

	run_ = headless::animation(10, true, frames, {c + 2, c + 3});

	attack_ = headless::animation(15, false, frames, {c + 4, c + 5, c + 6});

	zap_ = headless::animation(15, false, frames, {c + 7, c + 8, c + 8, c + 7});

	die_ = headless::animation(8, false, frames, {c + 9, c + 10, c + 11});

	play(idle_);
}

// Java: protected int texOffset() (:55-57)
int DM200Sprite::texOffset() {
	return 0;
}

// Java: public void zap(int cell) (:62-78)
void DM200Sprite::zap(int cell) {
	CharSprite::zap(cell);

	// Java: MagicMissile.boltFromChar(parent, MagicMissile.SPECK + Speck.TOXIC,
	//       this, cell, callback { ((DM200) ch).onZapComplete(); });
	//       Sample.INSTANCE.play( Assets.Sounds.GAS );
	//       GLog.w(Messages.get(DM200.class, "vent"));
	// MagicMissile, Sample, Messages and GLog are unported.
}

// Java: @Override public void place(int cell) (:80-85)
void DM200Sprite::place(int cell) {
	if (parent != nullptr) {
		parent->bringToFront(this);
	}
	CharSprite::place(cell);
}

// Java: @Override public void die() (:87-91)
void DM200Sprite::die() {
	// Java: emitter().burst( Speck.factory( Speck.WOOL ), 8 ); -- unported.
	MobSprite::die();
}

// Java: @Override public void onComplete(Animation anim) (:93-100)
void DM200Sprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		idle();
	}
	MobSprite::onComplete(anim);
}

// Java: @Override public int blood() (:102-105)
int DM200Sprite::blood() {
	return 0xFFFFFF88;
}

// Java: public static class Vault extends DM200Sprite (:107-114)
DM200Sprite::Vault::Vault() : DM200Sprite(24) {}

int DM200Sprite::Vault::texOffset() {
	return 24;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
