// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.NecromancerSprite.
// See NecromancerSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/NecromancerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Necromancer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// The Java class names of Necromancer and its only subclass
// (SpectralNecromancer), so the -fno-rtti port reproduces
// `ch instanceof Necromancer` exactly.
constexpr const char* kNecromancerName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer";
constexpr const char* kSpectralNecromancerName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
    "SpectralNecromancer";

// Java: ch instanceof Necromancer, then (Necromancer) ch. Null (and any other
// Char) gives null; Java would have thrown a CCE at the cast instead.
mobs::Necromancer* asNecromancer(Char* ch) {
	if (ch == nullptr) {
		return nullptr;
	}
	const char* const name = ch->javaClassName();
	if (std::strcmp(name, kNecromancerName) != 0 &&
	    std::strcmp(name, kSpectralNecromancerName) != 0) {
		return nullptr;
	}
	return static_cast<mobs::Necromancer*>(ch);
}

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "%s: Dungeon.level is null (Java NPE'd in NecromancerSprite)",
		    where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java: public NecromancerSprite() (:39-63)
NecromancerSprite::NecromancerSprite() {
	// Java: texture( Assets.Sprites.NECRO );
	const watabou::noosa::TextureFilm film = sheet(Assets::Sprites::NECRO, 16, 16);

	idle_ = headless::animation(1, true, film, {0, 0, 0, 1, 0, 0, 0, 0, 1});

	run_ = headless::animation(8, true, film, {0, 0, 0, 2, 3, 4});

	zap_ = headless::animation(10, false, film, {5, 6, 7, 8});

	charging = headless::animation(5, true, film, {7, 8});

	die_ = headless::animation(10, false, film, {9, 10, 11, 12});

	attack_ = headless::clone(zap_);

	idle();
}

// Java: @Override public void link(Char ch) (:65-71)
void NecromancerSprite::link(Char& ch) {
	CharSprite::link(ch);
	mobs::Necromancer* const necromancer = asNecromancer(&ch);
	if (necromancer != nullptr && necromancer->summoning) {
		zap(necromancer->summoningPos);
	}
}

// Java: @Override public void update() (:73-79)
void NecromancerSprite::update() {
	MobSprite::update();
	mobs::Necromancer* const necromancer = asNecromancer(ch);
	// Java's short-circuit only casts after the emitter check; the port also
	// skips a non-Necromancer char (Java threw CCE).
	if (summoningBones != nullptr && necromancer != nullptr &&
	    necromancer->summoningPos != -1) {
		summoningBones->visible =
		    requireLevel("NecromancerSprite::update").heroFOV
		        [necromancer->summoningPos];
	}
}

// Java: @Override public void die() (:81-87)
void NecromancerSprite::die() {
	MobSprite::die();
	if (summoningBones != nullptr) {
		summoningBones->on = false;
	}
}

// Java: @Override public void kill() (:89-95)
void NecromancerSprite::kill() {
	MobSprite::kill();
	if (summoningBones != nullptr) {
		summoningBones->on = false;
	}
}

// Java: public void cancelSummoning() (:97-101)
void NecromancerSprite::cancelSummoning() {
	if (summoningBones != nullptr) {
		summoningBones->on = false;
	}
}

// Java: public void finishSummoning() (:103-112)
void NecromancerSprite::finishSummoning() {
	if (summoningBones != nullptr) {
		if (summoningBones->visible && summoningBones->on) {
			// Java: Sample.INSTANCE.play( Assets.Sounds.BONES );
			watabou::noosa::Sample::instance().play(Assets::Sounds::BONES);
			summoningBones->burst(effects::Speck::factory(effects::Speck::RATTLE),
			                      5);
		}
		summoningBones->on = false;
	}
	idle();
}

// Java: public void charge() (:114-116)
void NecromancerSprite::charge() {
	play(charging);
}

// Java: @Override public void zap(int cell) (:118-130)
void NecromancerSprite::zap(int cell) {
	CharSprite::zap(cell);
	mobs::Necromancer* const necromancer = asNecromancer(ch);
	if (necromancer != nullptr && necromancer->summoning) {
		if (summoningBones != nullptr) {
			summoningBones->on = false;
		}
		// Java dereferences the result unconditionally; the port's emitter
		// pool can return null when no scene is active, so it is guarded.
		summoningBones = effects::CellEmitter::get(necromancer->summoningPos);
		if (summoningBones != nullptr) {
			summoningBones->pour(
			    effects::Speck::factory(effects::Speck::RATTLE), 0.2f);
			summoningBones->visible =
			    requireLevel("NecromancerSprite::zap").heroFOV
			        [necromancer->summoningPos];
		}
		// Java: if (visible || summoningBones.visible)
		//           Sample.INSTANCE.play( Assets.Sounds.CHARGEUP, 1f, 0.8f );
		// summoningBones may be null here (no scene), unlike Java's
		// CellEmitter.get, so the second operand is guarded.
		if (visible ||
		    (summoningBones != nullptr && summoningBones->visible)) {
			watabou::noosa::Sample::instance().play(Assets::Sounds::CHARGEUP,
			                                       1.0f, 0.8f);
		}
	}
}

// Java: @Override public void onComplete(Animation anim) (:132-147)
void NecromancerSprite::onComplete(Animation& anim) {
	MobSprite::onComplete(anim);
	if (&anim == zap_.get()) {
		mobs::Necromancer* const necromancer = asNecromancer(ch);
		if (necromancer != nullptr) {
			if (necromancer->summoning) {
				charge();
			} else {
				necromancer->onZapComplete();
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
