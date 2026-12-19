// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.SpectralNecromancerSprite.
// See SpectralNecromancerSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpectralNecromancerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstddef>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Necromancer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/BArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// Necromancer::javaClassName() and its ported subclass's (SpectralNecromancer
// extends Necromancer in Java).
constexpr const char* kNecromancerName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer";
constexpr const char* kSpectralNecromancerName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
    "SpectralNecromancer";

// Java's `ch instanceof Necromancer`.
bool isNecromancer(const Char* ch) {
	if (ch == nullptr) {
		return false;
	}
	const char* const name = ch->javaClassName();
	return std::strcmp(name, kNecromancerName) == 0 ||
	       std::strcmp(name, kSpectralNecromancerName) == 0;
}

// Java's `(Necromancer) ch`: a null char NPEs, a non-Necromancer is a
// ClassCastException.
mobs::Necromancer* asNecromancer(Char* ch, const char* where) {
	if (ch == nullptr) {
		spd::throwJavaException("NullPointerException", "%s: ch is null",
		                        where);
	}
	if (!isNecromancer(ch)) {
		spd::throwJavaException(
		    "ClassCastException",
		    "%s: \"%s\" is not a Necromancer (Java's (Necromancer) cast "
		    "would throw)",
		    where, ch->javaClassName());
	}
	return static_cast<mobs::Necromancer*>(ch);
}

// Java dereferences Dungeon.level directly: a null level is its NPE.
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool flagAt(const watabou::utils::BoolArray& flags, int cell,
            const char* where) {
	if (cell < 0 || static_cast<std::size_t>(cell) >= flags.size()) {
		spd::throwJavaException(
		    "ArrayIndexOutOfBoundsException", "%s: heroFOV[%d], length %d",
		    where, cell, static_cast<int>(flags.size()));
	}
	return flags[static_cast<std::size_t>(cell)] != 0;
}

}  // namespace

// Java: public SpectralNecromancerSprite() (:39-63)
SpectralNecromancerSprite::SpectralNecromancerSprite() {
	// Java: texture( Assets.Sprites.NECRO );
	const watabou::noosa::TextureFilm film = sheet(Assets::Sprites::NECRO, 16, 16);

	const int c = 16;

	idle_ = headless::animation(1, true, film,
	                           {c + 0, c + 0, c + 0, c + 1, c + 0, c + 0,
	                            c + 0, c + 0, c + 1});

	run_ = headless::animation(8, true, film,
	                          {c + 0, c + 0, c + 0, c + 2, c + 3, c + 4});

	zap_ = headless::animation(10, false, film, {c + 5, c + 6, c + 7, c + 8});

	charging_ = headless::animation(5, true, film, {c + 7, c + 8});

	die_ = headless::animation(10, false, film, {c + 9, c + 10, c + 11, c + 12});

	attack_ = headless::clone(zap_);

	idle();
}

// Java: @Override public void link(Char ch) (:65-71)
void SpectralNecromancerSprite::link(Char& ch) {
	CharSprite::link(ch);
	if (isNecromancer(&ch)) {
		mobs::Necromancer* const necro =
		    asNecromancer(&ch, "SpectralNecromancerSprite::link");
		if (necro->summoning) {
			zap(necro->summoningPos);
		}
	}
}

// Java: @Override public void update() (:73-79)
void SpectralNecromancerSprite::update() {
	MobSprite::update();
	if (summoningParticles != nullptr) {
		mobs::Necromancer* const necro =
		    asNecromancer(ch, "SpectralNecromancerSprite::update");
		if (necro->summoningPos != -1) {
			summoningParticles->visible = flagAt(
			    requireLevel("SpectralNecromancerSprite::update").heroFOV,
			    necro->summoningPos,
			    "SpectralNecromancerSprite::update");
		}
	}
}

// Java: @Override public void die() (:81-88)
void SpectralNecromancerSprite::die() {
	MobSprite::die();
	if (summoningParticles != nullptr) {
		summoningParticles->on = false;
		summoningParticles = nullptr;
	}
}

// Java: @Override public void kill() (:90-97)
void SpectralNecromancerSprite::kill() {
	MobSprite::kill();
	if (summoningParticles != nullptr) {
		summoningParticles->on = false;
		summoningParticles = nullptr;
	}
}

// Java: public void cancelSummoning() (:99-104)
void SpectralNecromancerSprite::cancelSummoning() {
	if (summoningParticles != nullptr) {
		summoningParticles->on = false;
		summoningParticles = nullptr;
	}
}

// Java: public void finishSummoning() (:106-115)
void SpectralNecromancerSprite::finishSummoning() {
	if (summoningParticles == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "SpectralNecromancerSprite::finishSummoning(): "
		    "summoningParticles is null (Java NPE'd at .visible, "
		    "SpectralNecromancerSprite.java:107)");
	}
	if (summoningParticles->visible) {
		// Java: Sample.INSTANCE.play(Assets.Sounds.CURSED);
		watabou::noosa::Sample::instance().play(Assets::Sounds::CURSED);
		summoningParticles->burst(effects::particles::ShadowParticle::CURSE,
		                          5);
	} else {
		summoningParticles->on = false;
	}
	summoningParticles = nullptr;
	idle();
}

// Java: public void charge() (:117-119)
void SpectralNecromancerSprite::charge() {
	play(charging_);
}

// Java: @Override public void zap(int cell) (:121-133)
void SpectralNecromancerSprite::zap(int cell) {
	CharSprite::zap(cell);
	if (isNecromancer(ch)) {
		mobs::Necromancer* const necro =
		    asNecromancer(ch, "SpectralNecromancerSprite::zap");
		if (!necro->summoning) {
			return;
		}
		if (summoningParticles != nullptr) {
			summoningParticles->on = false;
		}
		summoningParticles = effects::CellEmitter::get(necro->summoningPos);
		if (summoningParticles != nullptr) {
			summoningParticles->pour(
			    effects::particles::ShadowParticle::MISSILE, 0.1f);
			summoningParticles->visible = flagAt(
			    requireLevel("SpectralNecromancerSprite::zap").heroFOV,
			    necro->summoningPos, "SpectralNecromancerSprite::zap");
			if (visible || summoningParticles->visible) {
				// Java: Sample.INSTANCE.play( Assets.Sounds.CHARGEUP, 1f,
				// 0.8f );
				watabou::noosa::Sample::instance().play(
				    Assets::Sounds::CHARGEUP, 1.0f, 0.8f);
			}
		}
	}
}

// Java: @Override public void onComplete(Animation anim) (:135-147)
void SpectralNecromancerSprite::onComplete(Animation& anim) {
	MobSprite::onComplete(anim);
	if (&anim == zap_.get()) {
		if (isNecromancer(ch)) {
			mobs::Necromancer* const necro =
			    asNecromancer(ch, "SpectralNecromancerSprite::onComplete");
			if (necro->summoning) {
				charge();
			} else {
				necro->onZapComplete();
				idle();
			}
		} else {
			idle();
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
