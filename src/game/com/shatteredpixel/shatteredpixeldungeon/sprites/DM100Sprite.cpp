// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.DM100Sprite.
// See DM100Sprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DM100Sprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Lightning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/PointF.h"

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

namespace {

// Java's anonymous Callback in zap(): ch.next() when the bolt finishes.
class DM100ZapCallback : public watabou::utils::Callback {
public:
	explicit DM100ZapCallback(Char* ch) : ch_(ch) {}

	void call() override {
		if (ch_ != nullptr) {
			ch_->next();
		}
	}

private:
	Char* ch_;
};

}  // namespace

// Java: public void zap(int pos) (:63-94)
void DM100Sprite::zap(int pos) {
	// Java: Char enemy = Actor.findChar(pos);
	Char* const enemy = actors::Actor::findChar(pos);

	// shoot lightning from eye, not sprite center.
	watabou::utils::PointF origin = center();
	if (flipHorizontal) {
		origin.y -= 6 * scale.y;
		origin.x -= 1 * scale.x;
	} else {
		origin.y -= 8 * scale.y;
		origin.x += 1 * scale.x;
	}
	const spd::Ref<watabou::utils::Callback> callback =
	    spd::makeRef<DM100ZapCallback>(ch);
	if (parent != nullptr) {
		if (enemy != nullptr && enemy->sprite != nullptr) {
			parent->add(spd::makeRef<effects::Lightning>(
			    origin, enemy->sprite->destinationCenter(), callback));
		} else {
			parent->add(
			    spd::makeRef<effects::Lightning>(origin, pos, callback));
		}
	}
	// Java: Sample.INSTANCE.play( Assets.Sounds.LIGHTNING );
	watabou::noosa::Sample::instance().play(Assets::Sounds::LIGHTNING);

	CharSprite::zap(ch->pos);
	flash();
}

// Java: @Override public void die() (:96-100)
void DM100Sprite::die() {
	// Java: emitter().burst( Speck.factory( Speck.WOOL ), 5 );
	watabou::noosa::particles::Emitter* const emitter = this->emitter();
	if (emitter != nullptr) {
		emitter->burst(effects::Speck::factory(effects::Speck::WOOL), 5);
	}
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
