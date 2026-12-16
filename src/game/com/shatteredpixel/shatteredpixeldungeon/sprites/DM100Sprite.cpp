// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.DM100Sprite.
// See DM100Sprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DM100Sprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public DM100Sprite() (:32-56)
DM100Sprite::DM100Sprite() : DM100Sprite(0) {}

// C++ stand-in for Java's constructor calling the virtual texOffset().
DM100Sprite::DM100Sprite(int texOffset) {
	const int c = texOffset;

	// Java: texture( Assets.Sprites.DM100 );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::DM100, 16, 14);

	idle_ = headless::animation(1, true, frames, {0 + c, 1 + c});

	run_ = headless::animation(12, true, frames, {6 + c, 7 + c, 8 + c, 9 + c});

	attack_ = headless::animation(12, false, frames, {2 + c, 3 + c, 4 + c, 0 + c});

	zap_ = headless::animation(8, false, frames, {5 + c, 5 + c, 1 + c});

	die_ = headless::animation(12, false, frames,
	                          {10 + c, 11 + c, 12 + c, 13 + c, 14 + c, 15 + c});

	play(idle_);
}

// Java: protected int texOffset() (:58-60)
int DM100Sprite::texOffset() {
	return 0;
}

// Java: public void zap(int pos) (:63-94)
void DM100Sprite::zap(int pos) {
	// Java: Char enemy = Actor.findChar(pos);
	//       PointF origin = center(); ... eye offset ...
	//       parent.add(new Lightning(origin, ..., callback { ch.next(); }));
	//       Sample.INSTANCE.play( Assets.Sounds.LIGHTNING );
	// Lightning and Sample are unported, so the bolt and its callback are
	// dropped; the animation half below is kept.
	(void)pos;
	CharSprite::zap(ch->pos);
	flash();
}

// Java: @Override public void die() (:96-100)
void DM100Sprite::die() {
	// Java: emitter().burst( Speck.factory( Speck.WOOL ), 5 );
	// Speck and the emitter pool are unported.
	MobSprite::die();
}

// Java: @Override public void onComplete(Animation anim) (:102-109)
void DM100Sprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		idle();
	}
	MobSprite::onComplete(anim);
}

// Java: @Override public int blood() (:111-114)
int DM100Sprite::blood() {
	return 0xFFFFFF88;
}

// Java: public static class Vault extends DM100Sprite (:117-124)
DM100Sprite::Vault::Vault() : DM100Sprite(16) {}

int DM100Sprite::Vault::texOffset() {
	return 16;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
