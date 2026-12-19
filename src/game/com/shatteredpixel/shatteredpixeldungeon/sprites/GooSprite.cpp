// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GooSprite.
// See GooSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GooSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/GooParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ElmoParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public GooSprite() (:44-76)
GooSprite::GooSprite() {
	// Java: texture( Assets.Sprites.GOO );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::GOO, 20, 14);

	idle_ = headless::animation(10, true, frames, {2, 1, 0, 0, 1});

	run_ = headless::animation(15, true, frames, {3, 2, 1, 2});

	pump = headless::animation(20, true, frames, {4, 3, 2, 1, 0});

	pumpAttack_ = headless::animation(20, false, frames, {4, 3, 2, 1, 0, 7});

	attack_ = headless::animation(10, false, frames, {8, 9, 10});

	die_ = headless::animation(10, false, frames, {5, 6, 7});

	play(idle_);

	spray_ = centerEmitter();
	if (spray_ != nullptr) {
		spray_->autoKill = false;
		// Java: spray.pour( GooParticle.FACTORY, 0.04f );
		spray_->pour(effects::GooParticle::FACTORY, 0.04f);
		spray_->on = false;
	}
}

// Java: @Override public void link(Char ch) (:78-84)
void GooSprite::link(Char& ch) {
	MobSprite::link(ch);
	if (ch.HP * 2 <= ch.HT) {
		spray(true);
	}
}

// Java: public void pumpUp(int warnDist) (:86-93)
void GooSprite::pumpUp(int warnDist) {
	pumpUpEmitterDist = warnDist;
	if (warnDist > 0) {
		play(pump);
		// Java: Sample.INSTANCE.play( Assets.Sounds.CHARGEUP, 1f,
		//     warnDist == 1 ? 0.8f : 1f );
		watabou::noosa::Sample::instance().play(
		    Assets::Sounds::CHARGEUP, 1.0f, warnDist == 1 ? 0.8f : 1.0f);
	}
	updateEmitters();
}

// Java: public void updateEmitters() (:95-115)
void GooSprite::updateEmitters() {
	clearEmitters();
	if (pumpUpEmitterDist > 0 && ch != nullptr) {
		lastPumpUpPos = ch->pos;
		if (ch->fieldOfView.size() !=
		    static_cast<size_t>(Dungeon::level->length())) {
			ch->fieldOfView.assign(
			    static_cast<size_t>(Dungeon::level->length()), 0);
			Dungeon::level->updateFieldOfView(*ch, ch->fieldOfView);
		}
		for (int i = 0; i < Dungeon::level->length(); i++) {
			if (ch->fieldOfView[static_cast<size_t>(i)] != 0 &&
			    Dungeon::level->distance(i, ch->pos) <= pumpUpEmitterDist &&
			    mechanics::Ballistica(
			        ch->pos, i,
			        mechanics::Ballistica::STOP_TARGET |
			            mechanics::Ballistica::STOP_SOLID |
			            mechanics::Ballistica::IGNORE_SOFT_SOLID)
			            .collisionPos == i &&
			    mechanics::Ballistica(
			        i, ch->pos,
			        mechanics::Ballistica::STOP_TARGET |
			            mechanics::Ballistica::STOP_SOLID |
			            mechanics::Ballistica::IGNORE_SOFT_SOLID)
			            .collisionPos == ch->pos) {
				// Java: Emitter e = CellEmitter.get(i);
				//       e.pour(GooParticle.FACTORY, 0.04f);
				//       pumpUpEmitters.add(e);
				// CellEmitter::get returns null when no GameScene is active
				// (CellEmitter.h's documented convention; Java would NPE on
				// the next pos()). Headless there is nothing to pour into.
				watabou::noosa::particles::Emitter* const e =
					effects::CellEmitter::get(i);
				if (e != nullptr) {
					e->pour(effects::GooParticle::FACTORY, 0.04f);
					pumpUpEmitters.push_back(e);
				}
			}
		}
	}
}

// Java: public void clearEmitters() (:117-122)
void GooSprite::clearEmitters() {
	for (watabou::noosa::particles::Emitter* e : pumpUpEmitters) {
		e->on = false;
	}
	pumpUpEmitters.clear();
}

// Java: public void triggerEmitters() (:124-131)
void GooSprite::triggerEmitters() {
	// Java: for (Emitter e : pumpUpEmitters) e.burst(ElmoParticle.FACTORY, 10);
	for (watabou::noosa::particles::Emitter* e : pumpUpEmitters) {
		e->burst(effects::particles::ElmoParticle::FACTORY, 10);
	}
	// Java: Sample.INSTANCE.play( Assets.Sounds.BURNING );
	watabou::noosa::Sample::instance().play(Assets::Sounds::BURNING);
	pumpUpEmitterDist = 0;
	pumpUpEmitters.clear();
}

// Java: public void pumpAttack() (:133)
void GooSprite::pumpAttack() {
	play(pumpAttack_);
}

// Java: @Override public void play(Animation anim) (:135-142)
void GooSprite::play(const spd::Ref<Animation>& anim) {
	if (anim != pump && anim != pumpAttack_) {
		pumpUpEmitterDist = 0;
		clearEmitters();
	}
	CharSprite::play(anim);
}

// Java: @Override public int blood() (:144-147)
int GooSprite::blood() {
	return 0xFF000000;
}

// Java: public void spray(boolean on) (:149-151)
void GooSprite::spray(bool on) {
	if (spray_ != nullptr) {
		spray_->on = on;
	}
}

// Java: @Override public void update() (:153-165)
void GooSprite::update() {
	MobSprite::update();
	if (spray_ != nullptr) {
		spray_->pos(center());
		spray_->visible = visible;
	}
	if (pumpUpEmitterDist > 0 && ch != nullptr &&
	    ch->pos != lastPumpUpPos) {
		updateEmitters();
	}
}

// Java: @Override public void onComplete(Animation anim) (:190-204)
void GooSprite::onComplete(Animation& anim) {
	MobSprite::onComplete(anim);

	if (&anim == pumpAttack_.get()) {
		triggerEmitters();
		idle();
		if (ch != nullptr) {
			ch->onAttackComplete();
		}
	} else if (&anim == die_.get()) {
		if (spray_ != nullptr) {
			spray_->killAndErase();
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
