// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.WarlockSprite.
// See WarlockSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WarlockSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Warlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Callback.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// Java's anonymous Callback in zap(): ((Warlock)ch).onZapComplete().
class WarlockZapCallback : public watabou::utils::Callback {
public:
	explicit WarlockZapCallback(Char* ch) : ch_(ch) {}

	void call() override {
		if (ch_ == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "WarlockSprite zap callback: ch is null");
		}
		if (std::strcmp(
		        ch_->javaClassName(),
		        "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Warlock") !=
		    0) {
			spd::throwJavaException(
			    "ClassCastException",
			    "WarlockSprite zap callback: \"%s\" is not a Warlock "
			    "(Java's cast would throw)",
			    ch_->javaClassName());
		}
		static_cast<mobs::Warlock*>(ch_)->onZapComplete();
	}

private:
	Char* ch_;
};

}  // namespace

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

	if (parent == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "WarlockSprite::zap(): parent is null (Java NPE'd at "
		    "MagicMissile.boltFromChar, WarlockSprite.java:61)");
	}
	// Java: MagicMissile.boltFromChar( parent, MagicMissile.SHADOW, this,
	// cell, callback );
	effects::MagicMissile::boltFromChar(
	    *parent, effects::MagicMissile::SHADOW, this, cell,
	    spd::makeRef<WarlockZapCallback>(ch));
	// Java: Sample.INSTANCE.play( Assets.Sounds.ZAP );
	watabou::noosa::Sample::instance().play(Assets::Sounds::ZAP);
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
