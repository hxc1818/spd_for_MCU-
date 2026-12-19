// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.EyeSprite.
// See EyeSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/EyeSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Eye.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Beam.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// Eye::javaClassName() returns this literal (Eye.cpp kName).
constexpr const char* kEyeName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Eye";

// Java's `(Eye) ch`: a null char NPEs, a non-Eye is a ClassCastException.
mobs::Eye* asEye(Char* ch, const char* where) {
	if (ch == nullptr) {
		spd::throwJavaException("NullPointerException", "%s: ch is null", where);
	}
	if (std::strcmp(ch->javaClassName(), kEyeName) != 0) {
		spd::throwJavaException(
		    "ClassCastException",
		    "%s: \"%s\" is not an Eye (Java's (Eye) cast would throw)", where,
		    ch->javaClassName());
	}
	return static_cast<mobs::Eye*>(ch);
}

}  // namespace

// Java: public EyeSprite() (:39-62)
EyeSprite::EyeSprite() {
	// Java: texture( Assets.Sprites.EYE );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::EYE, 16, 18);

	idle_ = headless::animation(8, true, frames, {0, 1, 2});

	charging = headless::animation(12, true, frames, {3, 4});

	run_ = headless::animation(12, true, frames, {5, 6});

	attack_ = headless::animation(8, false, frames, {4, 3});
	zap_ = headless::clone(attack_);

	die_ = headless::animation(8, false, frames, {7, 8, 9});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:64-75)
void EyeSprite::link(Char& ch) {
	CharSprite::link(ch);

	chargeParticles = CharSprite::centerEmitter();
	if (chargeParticles != nullptr) {
		chargeParticles->autoKill = false;
		// Java: chargeParticles.pour(MagicMissile.MagicParticle.ATTRACTING,
		// 0.05f);
		chargeParticles->pour(
		    effects::MagicMissile::MagicParticle::ATTRACTING, 0.05f);
		chargeParticles->on = false;
	}

	if (asEye(&ch, "EyeSprite::link")->beamCharged) {
		play(charging);
	}
}

// Java: @Override public void update() (:77-85)
void EyeSprite::update() {
	MobSprite::update();
	if (chargeParticles != nullptr) {
		chargeParticles->pos(center());
		chargeParticles->visible = visible;
	}
}

// Java: @Override public void die() (:87-93)
void EyeSprite::die() {
	MobSprite::die();
	if (chargeParticles != nullptr) {
		chargeParticles->on = false;
	}
}

// Java: @Override public void kill() (:95-101)
void EyeSprite::kill() {
	MobSprite::kill();
	if (chargeParticles != nullptr) {
		chargeParticles->killAndErase();
	}
}

// Java: public void charge(int pos) (:103-107)
void EyeSprite::charge(int pos) {
	turnTo(ch->pos, pos);
	play(charging);
	// Java: if (visible) Sample.INSTANCE.play( Assets.Sounds.CHARGEUP );
	if (visible) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::CHARGEUP);
	}
}

// Java: @Override public void play(Animation anim) (:109-113)
void EyeSprite::play(const spd::Ref<Animation>& anim) {
	if (chargeParticles != nullptr) {
		chargeParticles->on = anim == charging;
	}
	CharSprite::play(anim);
}

// Java: @Override public void zap(int pos) (:115-119)
void EyeSprite::zap(int pos) {
	zapPos = pos;
	CharSprite::zap(pos);
}

// Java: @Override public void onComplete(Animation anim) (:121-134)
void EyeSprite::onComplete(Animation& anim) {
	MobSprite::onComplete(anim);

	if (&anim == zap_.get()) {
		idle();
		// Java: if (Actor.findChar(zapPos) != null)
		//           parent.add(new Beam.DeathRay(center(),
		//               Actor.findChar(zapPos).sprite.center()));
		//       else parent.add(new Beam.DeathRay(center(),
		//           DungeonTilemap.raisedTileCenterToWorld(zapPos)));
		//       Sample.INSTANCE.play( Assets.Sounds.RAY );
		if (parent != nullptr) {
			Char* const target = actors::Actor::findChar(zapPos);
			if (target != nullptr && target->sprite != nullptr) {
				parent->add(spd::makeRef<effects::Beam::DeathRay>(
				    center(), target->sprite->center()));
			} else {
				parent->add(spd::makeRef<effects::Beam::DeathRay>(
				    center(),
				    tiles::DungeonTilemap::raisedTileCenterToWorld(zapPos)));
			}
		}
		watabou::noosa::Sample::instance().play(Assets::Sounds::RAY);
		asEye(ch, "EyeSprite::onComplete(zap)")->deathGaze();
		if (ch != nullptr) {
			ch->next();
		}
	} else if (&anim == die_.get()) {
		if (chargeParticles != nullptr) {
			chargeParticles->killAndErase();
		}
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
