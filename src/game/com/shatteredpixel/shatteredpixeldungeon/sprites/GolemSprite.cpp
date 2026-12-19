// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GolemSprite.
// See GolemSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GolemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Golem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ElmoParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Callback.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// `ch instanceof Golem` without RTTI: the Golem class and its two ported
// subclasses (VaultGolem, DwarfKing$DKGolem), by dotted JVM name.
mobs::Golem* golemOf(Char* ch) {
	if (ch == nullptr) {
		return nullptr;
	}
	const char* const name = ch->javaClassName();
	if (std::strcmp(
	        name, "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Golem") ==
	        0 ||
	    std::strcmp(name,
	                "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                "quest.vault.VaultGolem") == 0 ||
	    std::strcmp(name,
	                "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                "DwarfKing$DKGolem") == 0) {
		return static_cast<mobs::Golem*>(ch);
	}
	return nullptr;
}

// Java's anonymous Callback in zap(): if (ch instanceof Golem)
// ((Golem)ch).onZapComplete().
class GolemZapCallback : public watabou::utils::Callback {
public:
	explicit GolemZapCallback(Char* ch) : ch_(ch) {}

	void call() override {
		mobs::Golem* const golem = golemOf(ch_);
		if (golem != nullptr) {
			golem->onZapComplete();
		}
	}

private:
	Char* ch_;
};

}  // namespace

// Java: public GolemSprite() (:40-59)
GolemSprite::GolemSprite() {
	// Java: texture( Assets.Sprites.GOLEM );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::GOLEM, 17, 19);

	idle_ = headless::animation(4, true, frames, {0, 1});

	run_ = headless::animation(12, true, frames, {2, 3, 4, 5});

	attack_ = headless::animation(10, false, frames, {6, 7, 8});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(15, false, frames, {9, 10, 11, 12, 13});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:61-68)
void GolemSprite::link(Char& ch) {
	MobSprite::link(ch);

	teleParticles_ = CharSprite::emitter();
	if (teleParticles_ != nullptr) {
		teleParticles_->autoKill = false;
		// Java: teleParticles.pour( ElmoParticle.FACTORY, 0.05f );
		teleParticles_->pour(effects::particles::ElmoParticle::FACTORY, 0.05f);
		teleParticles_->on = false;
	}
}

// Java: @Override public void update() (:70-77)
void GolemSprite::update() {
	MobSprite::update();
	if (teleParticles_ != nullptr) {
		teleParticles_->pos(this);
		teleParticles_->visible = visible;
	}
}

// Java: @Override public void kill() (:79-86)
void GolemSprite::kill() {
	MobSprite::kill();
	if (teleParticles_ != nullptr) {
		teleParticles_->on = false;
	}
}

// Java: public void teleParticles(boolean value) (:88-90)
void GolemSprite::teleParticles(bool value) {
	if (teleParticles_ != nullptr) {
		teleParticles_->on = value;
	}
}

// Java: @Override public synchronized void play(Animation anim,
// boolean force) (:92-95)
void GolemSprite::play(const spd::Ref<Animation>& anim, bool force) {
	if (teleParticles_ != nullptr) {
		teleParticles_->on = false;
	}
	// Java: super.play(anim, force) -- CharSprite does not override the
	// two-argument play, so this is MovieClip's.
	watabou::noosa::MovieClip::play(anim, force);
}

// Java: @Override public int blood() (:97-100)
int GolemSprite::blood() {
	return 0xFF80706c;
}

// Java: public void zap(int cell) (:102-118)
void GolemSprite::zap(int cell) {
	CharSprite::zap(cell);
	if (parent == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "GolemSprite::zap(): parent is null (Java NPE'd at "
		    "MagicMissile.boltFromChar, GolemSprite.java:110)");
	}
	// Java: MagicMissile.boltFromChar( parent, MagicMissile.ELMO, this, cell,
	//       callback );
	effects::MagicMissile::boltFromChar(
	    *parent, effects::MagicMissile::ELMO, this, cell,
	    spd::makeRef<GolemZapCallback>(ch));
	// Java: Sample.INSTANCE.play( Assets.Sounds.ZAP );
	watabou::noosa::Sample::instance().play(Assets::Sounds::ZAP);
}

// Java: @Override public void onComplete(Animation anim) (:120-131)
void GolemSprite::onComplete(Animation& anim) {
	if (&anim == die_.get() && !died) {
		died = true;
		// Java: emitter().burst( ElmoParticle.FACTORY, 4 );
		watabou::noosa::particles::Emitter* const emitter = this->emitter();
		if (emitter != nullptr) {
			emitter->burst(effects::particles::ElmoParticle::FACTORY, 4);
		}
	}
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
