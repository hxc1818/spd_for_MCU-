// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.SentrySprite.
// See SentrySprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SentrySprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cmath>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Beam.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SentryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public SentrySprite() (:44-58). C++ stand-in for the texOffset()
// virtual call in the Java constructor.
SentrySprite::SentrySprite(int texOffset) {
	// Java: texture( Assets.Sprites.SENTRY );

	// Java: idle = new Animation(1, true);
	//       int ofs = texOffset();
	//       idle.frames(texture.uvRect(ofs*8, 0, (ofs+1)*8, 15));
	// The headless 8x15 film's cell `ofs` is exactly that rectangle.
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::SENTRY, 8, 15);
	idle_ = headless::animation(1, true, frames, {texOffset});

	run_ = headless::clone(idle_);
	attack_ = headless::clone(idle_);
	charging = headless::clone(idle_);
	die_ = headless::clone(idle_);
	zap_ = headless::clone(idle_);

	play(idle_);
}

// Java: @Override public void zap( int pos ) (:60-72)
void SentrySprite::zap(int pos) {
	idle();
	flash();

	watabou::noosa::particles::Emitter* const emitterPtr = emitter();
	if (emitterPtr != nullptr) {
		emitterPtr->burst(effects::MagicMissile::WardParticle::UP, 2);
	}

	// Java adds the beam to parent unconditionally; a headless sprite has no
	// parent, so the add is guarded (Java NPE'd there).
	if (parent != nullptr) {
		Char* const target = Actor::findChar(pos);
		if (target != nullptr) {
			// Java dereferences .sprite.center() unconditionally.
			if (target->sprite == nullptr) {
				spd::throwJavaException(
				    "NullPointerException",
				    "SentrySprite::zap(): Actor.findChar(pos).sprite is null "
				    "(Java NPE'd at .center(), SentrySprite.java:67)");
			}
			parent->add(spd::makeRef<effects::Beam::DeathRay>(
			    center(), target->sprite->center()));
		} else {
			parent->add(spd::makeRef<effects::Beam::DeathRay>(
			    center(), tiles::DungeonTilemap::raisedTileCenterToWorld(pos)));
		}
	}

	// Java: Sample.INSTANCE.play( Assets.Sounds.RAY );
	watabou::noosa::Sample::instance().play(Assets::Sounds::RAY);
	// Java: ((SentryRoom.Sentry)ch).onZapComplete();
	if (ch == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "SentrySprite::zap(): ch is null (Java NPE'd at the Sentry cast, "
		    "SentrySprite.java:71)");
	}
	if (std::strcmp(ch->javaClassName(),
	                "com.shatteredpixel.shatteredpixeldungeon.levels.rooms."
	                "special.SentryRoom$Sentry") != 0) {
		spd::throwJavaException(
		    "ClassCastException",
		    "SentrySprite::zap(): \"%s\" is not a SentryRoom.Sentry (Java's "
		    "cast would throw)",
		    ch->javaClassName());
	}
	static_cast<levels::rooms::special::SentryRoom::Sentry*>(ch)
	    ->onZapComplete();
}

// Java: @Override public void link(Char ch) (:74-83)
void SentrySprite::link(Char& ch) {
	CharSprite::link(ch);

	chargeParticles = CharSprite::centerEmitter();
	if (chargeParticles != nullptr) {
		chargeParticles->autoKill = false;
		chargeParticles->pour(effects::MagicMissile::MagicParticle::ATTRACTING,
		                      0.05f);
		chargeParticles->on = curAnim == charging;
	}
}

// Java: @Override public void die() (:85-91)
void SentrySprite::die() {
	MobSprite::die();
	if (chargeParticles != nullptr) {
		chargeParticles->on = false;
	}
}

// Java: @Override public void kill() (:93-99)
void SentrySprite::kill() {
	MobSprite::kill();
	if (chargeParticles != nullptr) {
		chargeParticles->killAndErase();
	}
}

// Java: public void charge() (:101-104)
void SentrySprite::charge() {
	play(charging);
	// Java: if (visible && ch != null) Sample.INSTANCE.play(Assets.Sounds.CHARGEUP);
	if (visible && ch != nullptr) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::CHARGEUP);
	}
}

// Java: @Override public void play(Animation anim) (:106-110)
void SentrySprite::play(const spd::Ref<Animation>& anim) {
	if (chargeParticles != nullptr) {
		chargeParticles->on = anim == charging;
	}
	CharSprite::play(anim);
}

// Java: @Override public void place(int cell) (:114-118)
void SentrySprite::place(int cell) {
	CharSprite::place(cell);
	baseY = y;
}

// Java: @Override public void turnTo(int from, int to) (:120-123) -- do
// nothing.
void SentrySprite::turnTo(int from, int to) {
	(void)from;
	(void)to;
}

// Java: @Override public void update() (:125-138)
void SentrySprite::update() {
	MobSprite::update();
	if (chargeParticles != nullptr) {
		chargeParticles->pos(center());
		chargeParticles->visible = visible;
	}

	if (!paused) {
		if (std::isnan(baseY)) {
			baseY = y;
		}
		// Java: (float)Math.sin(Game.timeTotal).
		const float wave = static_cast<float>(std::sin(watabou::noosa::Game::timeTotal));
		y = baseY + wave;
		shadowOffset = 0.25f - 0.8f * wave;
	}
}

// Java: public static class Red (:140-145).
SentrySprite::Red::Red() : SentrySprite(0) {}

int SentrySprite::Red::texOffset() {
	return 0;
}

// Java: public static class VaultScan (:147-153).
SentrySprite::VaultScan::VaultScan() : SentrySprite(1) {}

int SentrySprite::VaultScan::texOffset() {
	return 1;
}

// Java: public static class VaultLaser (:155-160).
SentrySprite::VaultLaser::VaultLaser() : SentrySprite(2) {}

int SentrySprite::VaultLaser::texOffset() {
	return 2;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
