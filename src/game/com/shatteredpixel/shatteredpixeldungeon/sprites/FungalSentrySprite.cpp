// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.FungalSentrySprite.
// See FungalSentrySprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FungalSentrySprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/utils/Callback.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// Java's anonymous Callback in onComplete(): ch.onAttackComplete().
class SentryAttackCallback : public watabou::utils::Callback {
public:
	explicit SentryAttackCallback(Char* ch) : ch_(ch) {}

	void call() override {
		if (ch_ != nullptr) {
			ch_->onAttackComplete();
		}
	}

private:
	Char* ch_;
};

}  // namespace

// Java: public FungalSentrySprite() (:26-46)
FungalSentrySprite::FungalSentrySprite() {
	// Java: texture( Assets.Sprites.FUNGAL_SENTRY );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::FUNGAL_SENTRY, 18, 18);

	idle_ = headless::animation(0, true, frames, {0});

	run_ = headless::animation(0, true, frames, {0});

	attack_ = headless::animation(24, false, frames, {0});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(12, false, frames, {0});

	play(idle_);
}

// Java: @Override public void attack(int cell) (:49-58)
void FungalSentrySprite::attack(int cell) {
	if (!Dungeon::level->adjacent(cell, ch->pos)) {
		cellToAttack = cell;
		zap(cell);
	} else {
		MobSprite::attack(cell);
	}
}

// Java: @Override public void onComplete(Animation anim) (:60-73)
void FungalSentrySprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		idle();
		// Java: MagicMissile.boltFromChar(parent, MagicMissile.POISON, this,
		//       cellToAttack, callback { ch.onAttackComplete(); });
		if (parent == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "FungalSentrySprite::onComplete(): parent is null (Java NPE'd "
			    "at MagicMissile.boltFromChar, FungalSentrySprite.java:78)");
		}
		effects::MagicMissile::boltFromChar(
		    *parent, effects::MagicMissile::POISON, this, cellToAttack,
		    spd::makeRef<SentryAttackCallback>(ch));
	} else {
		MobSprite::onComplete(anim);
	}
}

// Java: @Override public void turnTo(int from, int to) (:75-78) -- do nothing.
void FungalSentrySprite::turnTo(int from, int to) {
	(void)from;
	(void)to;
}

// Java: @Override public int blood() (:80-83)
int FungalSentrySprite::blood() {
	return 0xFF88CC44;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
