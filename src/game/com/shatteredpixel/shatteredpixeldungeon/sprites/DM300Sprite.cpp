// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.DM300Sprite.
// See DM300Sprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DM300Sprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM300.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// DM300::javaClassName() returns this literal (DM300.cpp kName).
constexpr const char* kDM300Name =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM300";

// Java's `(DM300) ch`: a null char NPEs, a non-DM300 is a ClassCastException.
mobs::DM300* asDM300(Char* ch, const char* where) {
	if (ch == nullptr) {
		spd::throwJavaException("NullPointerException", "%s: ch is null", where);
	}
	if (std::strcmp(ch->javaClassName(), kDM300Name) != 0) {
		spd::throwJavaException(
		    "ClassCastException",
		    "%s: \"%s\" is not a DM300 (Java's (DM300) cast would throw)",
		    where, ch->javaClassName());
	}
	return static_cast<mobs::DM300*>(ch);
}

}  // namespace

// Java: public DM300Sprite() (:42-49)
DM300Sprite::DM300Sprite() {
	// Java: texture( Assets.Sprites.DM300 );
	updateChargeState(false);
}

// Java: public void updateChargeState(boolean enraged) (:51-82)
void DM300Sprite::updateChargeState(bool enraged) {
	if (superchargeSparks != nullptr) {
		superchargeSparks->on = enraged;
	}

	const int c = enraged ? 10 : 0;

	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::DM300, 25, 22);

	idle_ = headless::animation(enraged ? 15 : 10, true, frames,
	                            {c + 0, c + 1});

	run_ = headless::animation(enraged ? 15 : 10, true, frames,
	                          {c + 0, c + 2});

	attack_ = headless::animation(15, false, frames, {c + 3, c + 4, c + 5});

	// Java: unaffected by enrage state.
	if (charge_ == nullptr) {
		charge_ = headless::animation(4, true, frames, {0, 10});

		slam_ = headless::clone(attack_);

		zap_ = headless::animation(15, false, frames, {6, 7, 7, 6});

		die_ = headless::animation(
		    20, false, frames,
		    {0, 10, 0, 10, 0, 10, 0, 10, 0, 10, 0, 10, 0, 10, 0, 10, 0,
		     10, 0, 10});
	}

	if (curAnim != charge_) {
		play(idle_);
	}
}

// Java: public void zap(int cell) (:84-99)
void DM300Sprite::zap(int cell) {
	CharSprite::zap(cell);

	// Java: MagicMissile.boltFromChar(parent, MagicMissile.SPECK +
	//       Speck.TOXIC, this, cell, callback { ((DM300)ch)
	//       .onZapComplete(); }); Sample.INSTANCE.play( Assets.Sounds.GAS );
	// MagicMissile and Sample are unported.
}

// Java: public void charge() (:101-103)
void DM300Sprite::charge() {
	play(charge_);
}

// Java: public void slam(int cell) (:105-110)
void DM300Sprite::slam(int cell) {
	turnTo(ch->pos, cell);
	play(slam_);
	// Java: Sample.INSTANCE.play( Assets.Sounds.ROCKS ); -- unported.
	scenes::PixelScene::shake(3, 0.7f);
}

// Java: @Override public void onComplete(Animation anim) (:112-130)
void DM300Sprite::onComplete(Animation& anim) {
	if (&anim == zap_.get() || &anim == slam_.get()) {
		idle();
	}

	if (&anim == slam_.get()) {
		asDM300(ch, "DM300Sprite::onComplete(slam)")->onSlamComplete();
	}

	MobSprite::onComplete(anim);

	if (&anim == die_.get()) {
		// Java: Sample.INSTANCE.play(Assets.Sounds.BLAST);
		//       emitter().burst( BlastParticle.FACTORY, 100 );
		// Sample, BlastParticle and the emitter pool are unported.
		killAndErase();
	}
}

// Java: @Override public void place(int cell) (:132-137)
void DM300Sprite::place(int cell) {
	if (parent != nullptr) {
		parent->bringToFront(this);
	}
	CharSprite::place(cell);
}

// Java: @Override public void link(Char ch) (:139-150)
void DM300Sprite::link(Char& ch) {
	CharSprite::link(ch);

	superchargeSparks = CharSprite::emitter();
	if (superchargeSparks != nullptr) {
		superchargeSparks->autoKill = false;
		// Java: superchargeSparks.pour(SparkParticle.STATIC, 0.05f);
		// SparkParticle is unported.
		superchargeSparks->on = false;
	}

	// Java: if (ch instanceof DM300 && ((DM300) ch).isSupercharged())
	//           updateChargeState(true);
	if (std::strcmp(ch.javaClassName(), kDM300Name) == 0 &&
	    asDM300(&ch, "DM300Sprite::link")->isSupercharged()) {
		updateChargeState(true);
	}
}

// Java: @Override public void update() (:152-160)
void DM300Sprite::update() {
	MobSprite::update();
	if (superchargeSparks != nullptr) {
		superchargeSparks->visible = visible;
	}
}

// Java: @Override public void die() (:162-168)
void DM300Sprite::die() {
	MobSprite::die();
	if (superchargeSparks != nullptr) {
		superchargeSparks->on = false;
	}
}

// Java: @Override public void kill() (:170-177)
void DM300Sprite::kill() {
	MobSprite::kill();
	if (superchargeSparks != nullptr) {
		superchargeSparks->killAndErase();
	}
}

// Java: @Override public int blood() (:179-182)
int DM300Sprite::blood() {
	return 0xFFFFFF88;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
