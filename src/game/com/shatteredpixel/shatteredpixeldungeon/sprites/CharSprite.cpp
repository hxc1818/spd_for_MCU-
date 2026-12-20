// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.CharSprite.
// See CharSprite.h for the port notes and the Java line ranges.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/DarkBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/EmoIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Flare.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/GlowBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/IceBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/ShieldHalo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/TorchHalo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlameParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SnowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CharHealthIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Renderer.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// Java dereferences Dungeon.level directly in place()/turnTo()/move()/
// jump()/worldToCamera() (CharSprite.java:186-187, :230, :287-288, :297). A
// null level is Java's NullPointerException; the port refuses loudly instead
// of dereferencing a null Ref.
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: Dungeon.level is null (Java NPE'd in CharSprite)", where);
	}
	return *Dungeon::level;
}

// Java reads Dungeon.level.water[cell] (:230, :818). The port's BoolArray has
// no bounds check, so an out-of-range cell is refused as Java's
// ArrayIndexOutOfBoundsException instead of reading out of bounds.
bool waterAt(levels::Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.water.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: water[%d] of %d", where, cell,
			static_cast<int>(level.water.size()));
	}
	return level.water[static_cast<size_t>(cell)] != 0;
}

// Java: for (State s : State.values()) in kill() (:757-759).
const CharSprite::State kAllStates[] = {
	CharSprite::State::BURNING,     CharSprite::State::LEVITATING,
	CharSprite::State::INVISIBLE,   CharSprite::State::PARALYSED,
	CharSprite::State::FROZEN,      CharSprite::State::ILLUMINATED,
	CharSprite::State::CHILLED,     CharSprite::State::DARKENED,
	CharSprite::State::MARKED,      CharSprite::State::HEALING,
	CharSprite::State::SHIELDED,    CharSprite::State::HEARTS,
	CharSprite::State::GLOWING,     CharSprite::State::AURA,
};

}  // namespace

// Java: public CharSprite() (:133-136)
CharSprite::CharSprite() {
	listener = this;
}

// Port-only: texture( assetName ) + new TextureFilm( texture, w, h ). See the
// header; the fallback keeps the frame geometry exact without a sheet.
watabou::noosa::TextureFilm CharSprite::sheet(const char* assetName,
                                             int frameWidth, int frameHeight) {
	setTexture(watabou::noosa::Texture::get(assetName));
	if (texture != nullptr) {
		return watabou::noosa::TextureFilm(texture, frameWidth, frameHeight);
	}
	return headless::film(frameWidth, frameHeight);
}

// Java: @Override public void play(Animation anim) (:138-144)
void CharSprite::play(const spd::Ref<Animation>& anim) {
	// Shouldn't interrupt the dying animation.
	if (curAnim == nullptr || curAnim != die_) {
		MovieClip::play(anim);
	}
}

// Java: public void link(Char ch) (:146-166)
void CharSprite::link(Char& ch) {
	linkVisuals(ch);

	this->ch = &ch;
	ch.sprite = this;

	place(ch.pos);
	turnTo(ch.pos, watabou::utils::Random::Int(
	                   requireLevel("CharSprite::link").length()));
	renderShadow = true;

	if (Dungeon::heroChar() != &ch) {
		// Java: if (health == null) health = new CharHealthIndicator(ch);
		//       else health.target(ch);
		// The constructor's GameScene.add(this) cannot run from a C++
		// constructor (no Ref to itself yet), so link() adds it after.
		if (health == nullptr) {
			health = spd::makeRef<ui::CharHealthIndicator>(&ch);
			scenes::GameScene::add(health);
		} else {
			health->target(&ch);
		}
	}

	ch.updateSpriteState();
}

// Java: @Override public void destroy() (:168-174)
void CharSprite::destroy() {
	MovieClip::destroy();
	if (ch != nullptr && ch->sprite == this) {
		ch->sprite = nullptr;
	}
}

// Java: public void linkVisuals(Char ch) (:176-179) -- do nothing by default.
void CharSprite::linkVisuals(Char& ch) {
	(void)ch;
}

// Java: public PointF worldToCamera(int cell) (:181-189)
watabou::utils::PointF CharSprite::worldToCamera(int cell) {
	const int csize = tiles::DungeonTilemap::SIZE;
	levels::Level& level = requireLevel("CharSprite::worldToCamera");

	// Java: width()/height() are Visual's scaled getters, not the raw fields.
	return watabou::utils::PointF(
		scenes::PixelScene::align(
			watabou::noosa::Camera::main.get(),
			(static_cast<float>(cell % level.width()) + 0.5f) * csize -
				widthScaled() * 0.5f),
		scenes::PixelScene::align(
			watabou::noosa::Camera::main.get(),
			(static_cast<float>(cell / level.width()) + 1.0f) * csize -
				heightScaled() - csize * perspectiveRaise));
}

// Java: public void place(int cell) (:191-193)
void CharSprite::place(int cell) {
	// Visual::point takes a non-const PointF&, so the temporary needs a name.
	watabou::utils::PointF p = worldToCamera(cell);
	point(p);
}

// Java: public void showStatus(int color, String text, Object... args)
// (:195-197). Java's varargs are folded at the call site in the port.
void CharSprite::showStatus(int color, const spd::String& text) {
	showStatusWithIcon(color, text, effects::FloatingText::NO_ICON);
}

// Java: public void showStatusWithIcon(int color, String text, int icon,
// Object... args) (:199-213)
void CharSprite::showStatusWithIcon(int color, const spd::String& text,
                                   int icon) {
	if (!visible) {
		return;
	}
	// Java formats `text` with the varargs here; the port callers pass the
	// final text (Messages.format is available for those that need it).
	const watabou::utils::PointF center = destinationCenter();
	const float x = center.x;
	const float y = center.y - heightScaled() / 2.0f;
	const int pos = tiles::DungeonTilemap::worldToTile(
	    x, y + heightScaled(), requireLevel("CharSprite::showStatus").width());
	if (ch != nullptr) {
		effects::FloatingText::show(x, y, pos, std::string(text.c_str()),
		                            color, icon, true);
	} else {
		effects::FloatingText::show(x, y, -1, std::string(text.c_str()),
		                            color, icon, true);
	}
}

// Java: public void idle() (:215-217)
void CharSprite::idle() {
	play(idle_);
}

// Java: public void move(int from, int to) (:219-234)
void CharSprite::move(int from, int to) {
	turnTo(from, to);

	play(run_);

	spd::Ref<watabou::noosa::tweeners::PosTweener> newMotion =
		spd::makeRef<watabou::noosa::tweeners::PosTweener>(
			this, worldToCamera(to), moveInterval);
	newMotion->listener = this;

	if (parent == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CharSprite::move(): parent is null (Java NPE'd at parent.add, "
			"CharSprite.java:226)");
	}
	parent->add(newMotion);

	// Release the previous completed motion only now: nothing is updating it.
	retiredTweener_ = nullptr;
	motion = newMotion;

	isMoving = true;

	if (visible) {
		levels::Level& level = requireLevel("CharSprite::move");
		if (waterAt(level, from, "CharSprite::move") && ch != nullptr &&
		    !ch->flying) {
			scenes::GameScene::ripple(from);
		}
	}
}

// Java: public static void setMoveInterval(float interval) (:236-238)
void CharSprite::setMoveInterval(float interval) {
	moveInterval = interval;
}

// Java: public PointF destinationCenter() (:240-248)
watabou::utils::PointF CharSprite::destinationCenter() {
	if (motion != nullptr && motion->elapsed >= 0) {
		return watabou::utils::PointF(motion->end.x + widthScaled() / 2.0f,
		                              motion->end.y + heightScaled() / 2.0f);
	}
	return center();
}

// Java: public void interruptMotion() (:250-254)
void CharSprite::interruptMotion() {
	if (motion != nullptr) {
		motion->stop(false);
	}
}

// Java: public void attack(int cell) (:256-258)
void CharSprite::attack(int cell) {
	attack(cell, nullptr);
}

// Java: public synchronized void attack(int cell, Callback callback)
// (:260-264). No locks in the single-threaded port.
void CharSprite::attack(int cell,
                        const spd::Ref<watabou::utils::Callback>& callback) {
	animCallback = callback;
	if (ch == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CharSprite::attack(): ch is null (Java NPE'd at ch.pos, "
			"CharSprite.java:262)");
	}
	turnTo(ch->pos, cell);
	play(attack_);
}

// Java: public void operate(int cell) (:266-268)
void CharSprite::operate(int cell) {
	operate(cell, nullptr);
}

// Java: public synchronized void operate(int cell, Callback callback)
// (:270-274)
void CharSprite::operate(int cell,
                         const spd::Ref<watabou::utils::Callback>& callback) {
	animCallback = callback;
	if (ch == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CharSprite::operate(): ch is null (Java NPE'd at ch.pos, "
			"CharSprite.java:272)");
	}
	turnTo(ch->pos, cell);
	play(operate_);
}

// Java: public void zap(int cell) (:276-278)
void CharSprite::zap(int cell) {
	zap(cell, nullptr);
}

// Java: public synchronized void zap(int cell, Callback callback) (:280-284)
void CharSprite::zap(int cell,
                     const spd::Ref<watabou::utils::Callback>& callback) {
	animCallback = callback;
	if (ch == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CharSprite::zap(): ch is null (Java NPE'd at ch.pos, "
			"CharSprite.java:282)");
	}
	turnTo(ch->pos, cell);
	play(zap_);
}

// Java: public void turnTo(int from, int to) (:286-294)
void CharSprite::turnTo(int from, int to) {
	const int levelWidth = requireLevel("CharSprite::turnTo").width();
	if (levelWidth == 0) {
		// Java: `% 0` throws ArithmeticException; C++ integer division by zero
		// is undefined, so refuse explicitly.
		spd::throwJavaException("ArithmeticException",
		                        "CharSprite::turnTo(): level width is 0");
	}
	const int fx = from % levelWidth;
	const int tx = to % levelWidth;
	if (tx > fx) {
		flipHorizontal = false;
	} else if (tx < fx) {
		flipHorizontal = true;
	}
}

// Java: private static class JumpTweener extends Tweener (:866-891).
class CharSprite::JumpTweener : public watabou::noosa::tweeners::Tweener {
public:
	JumpTweener(CharSprite* visual, const watabou::utils::PointF& pos,
	            float jumpHeight, float time)
	    : Tweener(visual, time),
	      visual(visual),
	      start(visual->point()),
	      end(pos),
	      height(jumpHeight) {}

	CharSprite* visual = nullptr;
	watabou::utils::PointF start;
	watabou::utils::PointF end;
	float height = 0;

protected:
	void updateValues(float progress) override {
		// Java: float hVal = -height * 4 * progress * (1 - progress);
		const float hVal = -height * 4 * progress * (1.0f - progress);
		watabou::utils::PointF p =
			watabou::utils::PointF::inter(start, end, progress);
		p.offset(0, hVal);
		visual->point(p);
		// Java: visual.shadowOffset = 0.25f - hVal*0.8f;
		visual->shadowOffset = 0.25f - hVal * 0.8f;
	}
};

// Java: public void jump(int from, int to, Callback callback) (:296-299)
void CharSprite::jump(int from, int to,
                      const spd::Ref<watabou::utils::Callback>& callback) {
	const float distance = std::max(
		1.0f, requireLevel("CharSprite::jump").trueDistance(from, to));
	jump(from, to, distance * 2.0f, distance * 0.1f, callback);
}

// Java: public void jump(int from, int to, float height, float duration,
// Callback callback) (:301-309)
void CharSprite::jump(int from, int to, float height, float duration,
                      const spd::Ref<watabou::utils::Callback>& callback) {
	jumpCallback = callback;

	jumpTweener =
		spd::makeRef<JumpTweener>(this, worldToCamera(to), height, duration);
	jumpTweener->listener = this;

	if (parent == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CharSprite::jump(): parent is null (Java NPE'd at parent.add, "
			"CharSprite.java:306)");
	}
	parent->add(jumpTweener);

	turnTo(from, to);
}

// Java: public void die() (:311-321)
void CharSprite::die() {
	sleeping = false;
	processStateRemoval(State::PARALYSED);
	play(die_);

	hideEmo();

	if (health != nullptr) {
		health->killAndErase();
	}
}

// Java: public Emitter emitter() (:323-327)
watabou::noosa::particles::Emitter* CharSprite::emitter() {
	watabou::noosa::particles::Emitter* emitter = scenes::GameScene::emitter();
	if (emitter != nullptr) emitter->pos(this);
	return emitter;
}

// Java: public Emitter centerEmitter() (:329-333)
watabou::noosa::particles::Emitter* CharSprite::centerEmitter() {
	watabou::noosa::particles::Emitter* emitter = scenes::GameScene::emitter();
	if (emitter != nullptr) {
		watabou::utils::PointF p = center();
		emitter->pos(p);
	}
	return emitter;
}

// Java: public Emitter bottomEmitter() (:335-339)
watabou::noosa::particles::Emitter* CharSprite::bottomEmitter() {
	watabou::noosa::particles::Emitter* emitter = scenes::GameScene::emitter();
	if (emitter != nullptr) emitter->pos(x, y + height, width, 0);
	return emitter;
}

// Java: public void burst(final int color, int n) (:341-345)
void CharSprite::burst(int color, int n) {
	if (visible) {
		effects::Splash::at(center(), color, n);
	}
}

// Java: public void bloodBurstA(PointF from, int damage) (:347-353)
void CharSprite::bloodBurstA(const watabou::utils::PointF& from, int damage) {
	if (visible) {
		if (ch == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CharSprite::bloodBurstA(): ch is null (Java NPE'd at ch.HT, "
				"CharSprite.java:350)");
		}
		const watabou::utils::PointF c = center();
		// Java: (int)Math.min( 9 * Math.sqrt( (double)damage / ch.HT ), 9 ).
		// A negative damage or zero HT yields NaN/Infinity in Java; the cast of
		// NaN would be UB in C++, so the Java results (0 and 9) are spelled out.
		const double ratio =
		    static_cast<double>(damage) / static_cast<double>(ch->HT);
		double count = 9.0 * std::sqrt(ratio);
		if (!(count == count)) {
			count = 0.0;  // NaN -> (int)NaN == 0 in Java
		}
		count = std::min(count, 9.0);
		const int n = static_cast<int>(count);
		effects::Splash::at(
			c, watabou::utils::PointF::angle(from, c),
			watabou::utils::PointF::PI / 2, blood(), n);
	}
}

// Java: public int blood() (:355-357)
int CharSprite::blood() {
	return 0xFFBB0000;
}

// Java: public void flash() (:359-362)
void CharSprite::flash() {
	ra = ba = ga = 1.0f;
	flashTime = FLASH_INTERVAL;
}

// Java: public void add(State state) (:366-376)
void CharSprite::add(State state) {
	// Instant as it just changes an animation property read later.
	if (state == State::PARALYSED) {
		paused = true;
	} else {
		// Java synchronizes on State.class; single-threaded port, no lock.
		stateRemovals.erase(state);
		stateAdditions.insert(state);
	}
}

// Java: public void aura(int color, int nRays) (:382-386)
void CharSprite::aura(int color, int nRays) {
	add(State::AURA);
	auraColor = color;
	auraRays = nRays;
}

// Java: protected void processStateAddition(State state) (:388-468)
void CharSprite::processStateAddition(State state) {
	switch (state) {
	case State::BURNING:
		if (burning != nullptr) burning->on = false;
		burning = emitter();
		if (burning != nullptr) {
			burning->pour(effects::particles::FlameParticle::FACTORY, 0.06f);
			if (visible) {
				watabou::noosa::Sample::instance().play(
				    Assets::Sounds::BURNING);
			}
		}
		break;
	case State::LEVITATING:
		if (levitation != nullptr) levitation->on = false;
		levitation = emitter();
		if (levitation != nullptr) {
			levitation->pour(effects::Speck::factory(effects::Speck::JET), 0.02f);
		}
		break;
	case State::INVISIBLE: {
		if (invisible != nullptr) {
			invisible->killAndErase();
		}
		invisible = spd::makeRef<watabou::noosa::tweeners::AlphaTweener>(
			this, 0.4f, 0.4f);
		if (parent != nullptr) {
			parent->add(invisible);
		} else {
			alpha(0.4f);
		}
		break;
	}
	case State::PARALYSED:
		paused = true;
		break;
	case State::FROZEN:
		if (iceBlock != nullptr) iceBlock->killAndErase();
		iceBlock = effects::IceBlock::freeze(this);
		break;
	case State::ILLUMINATED:
		if (light != nullptr) light->putOut();
		light = spd::makeRef<effects::TorchHalo>(this);
		scenes::GameScene::effect(light);
		break;
	case State::CHILLED:
		if (chilled != nullptr) chilled->on = false;
		chilled = emitter();
		if (chilled != nullptr) {
			chilled->pour(effects::particles::SnowParticle::FACTORY, 0.1f);
		}
		break;
	case State::DARKENED:
		if (darkBlock != nullptr) darkBlock->killAndErase();
		darkBlock = effects::DarkBlock::darken(this);
		break;
	case State::MARKED:
		if (marked != nullptr) marked->on = false;
		marked = emitter();
		if (marked != nullptr) {
			marked->pour(effects::particles::ShadowParticle::UP, 0.1f);
		}
		break;
	case State::HEALING:
		if (healing != nullptr) healing->on = false;
		healing = emitter();
		if (healing != nullptr) {
			healing->pour(effects::Speck::factory(effects::Speck::HEALING),
			              0.5f);
		}
		break;
	case State::SHIELDED:
		if (shield != nullptr) shield->killAndErase();
		shield = spd::makeRef<effects::ShieldHalo>(this);
		scenes::GameScene::effect(shield);
		break;
	case State::HEARTS:
		if (hearts != nullptr) hearts->on = false;
		hearts = emitter();
		if (hearts != nullptr) {
			hearts->pour(effects::Speck::factory(effects::Speck::HEART), 0.5f);
		}
		break;
	case State::GLOWING:
		if (glowBlock != nullptr) glowBlock->killAndErase();
		glowBlock = effects::GlowBlock::lighten(this);
		break;
	case State::AURA: {
		if (aura_ != nullptr) aura_->killAndErase();
		float size = std::max(widthScaled(), heightScaled());
		size = std::max(size + 4, 16.0f);
		aura_ = spd::makeRef<effects::Flare>(auraRays, size);
		aura_->angularSpeed = 90;
		aura_->color(auraColor, true);
		aura_->visible = visible;

		if (parent != nullptr) {
			aura_->show(*parent, *this, 0);
		}
		break;
	}
	}
}

// Java: public void remove(State state) (:472-482)
void CharSprite::remove(State state) {
	// Instant as it just changes an animation property read later.
	if (state == State::PARALYSED) {
		paused = false;
	} else {
		stateAdditions.erase(state);
		stateRemovals.insert(state);
	}
}

// Java: public void clearAura() (:484-486)
void CharSprite::clearAura() {
	remove(State::AURA);
}

// Java: protected void processStateRemoval(State state) (:488-572)
void CharSprite::processStateRemoval(State state) {
	switch (state) {
	case State::BURNING:
		if (burning != nullptr) {
			burning->on = false;
			burning = nullptr;
		}
		break;
	case State::LEVITATING:
		if (levitation != nullptr) {
			levitation->on = false;
			levitation = nullptr;
		}
		break;
	case State::INVISIBLE:
		if (invisible != nullptr) {
			invisible->killAndErase();
			invisible = nullptr;
		}
		alpha(1.0f);
		break;
	case State::PARALYSED:
		paused = false;
		break;
	case State::FROZEN:
		if (iceBlock != nullptr) {
			iceBlock->melt();
			iceBlock = nullptr;
		}
		break;
	case State::ILLUMINATED:
		if (light != nullptr) {
			light->putOut();
			light->detachTarget();
			light = nullptr;
		}
		break;
	case State::CHILLED:
		if (chilled != nullptr) {
			chilled->on = false;
			chilled = nullptr;
		}
		break;
	case State::DARKENED:
		if (darkBlock != nullptr) {
			darkBlock->lighten();
			darkBlock = nullptr;
		}
		break;
	case State::MARKED:
		if (marked != nullptr) {
			marked->on = false;
			marked = nullptr;
		}
		break;
	case State::HEALING:
		if (healing != nullptr) {
			healing->on = false;
			healing = nullptr;
		}
		break;
	case State::SHIELDED:
		if (shield != nullptr) {
			// Java keeps the field until the halo fades out; the port drops it
			// after detaching (the group still owns the fading halo) so a dead
			// sprite can never be dereferenced by it.
			shield->putOut();
			shield->detachTarget();
			shield = nullptr;
		}
		break;
	case State::HEARTS:
		if (hearts != nullptr) {
			hearts->on = false;
			hearts = nullptr;
		}
		break;
	case State::GLOWING:
		if (glowBlock != nullptr) {
			glowBlock->darken();
			glowBlock = nullptr;
		}
		break;
	case State::AURA:
		if (aura_ != nullptr) {
			aura_->killAndErase();
			aura_ = nullptr;
		}
		break;
	}
}

// Java: @Override public void update() (:574-647)
void CharSprite::update() {
	if (paused && ch != nullptr && curAnim != nullptr && !curAnim->looped &&
	    !finished) {
		// Java: listener.onComplete(curAnim); finished = true;
		if (listener != nullptr) {
			listener->onComplete(*curAnim);
		}
		finished = true;
	}

	MovieClip::update();

	if (flashTime > 0 &&
	    (flashTime -= watabou::noosa::Game::elapsed) <= 0) {
		resetColor();
	}

	// Java synchronizes on State.class around both drains. The sets are
	// copied so a (virtual) process method that re-enters add()/remove()
	// cannot invalidate the iteration; Java would throw
	// ConcurrentModificationException there, the port stays defined.
	{
		const std::set<State> additions = stateAdditions;
		for (State s : additions) {
			processStateAddition(s);
		}
		stateAdditions.clear();
	}
	{
		const std::set<State> removals = stateRemovals;
		for (State s : removals) {
			processStateRemoval(s);
		}
		stateRemovals.clear();
	}

	// Java (:598-646): propagate `visible` to every live gizmo; the aura also
	// re-anchors on the sprite centre.
	if (burning != nullptr) burning->visible = visible;
	if (levitation != nullptr) levitation->visible = visible;
	if (iceBlock != nullptr) iceBlock->visible = visible;
	if (light != nullptr) light->visible = visible;
	if (chilled != nullptr) chilled->visible = visible;
	if (darkBlock != nullptr) darkBlock->visible = visible;
	if (marked != nullptr) marked->visible = visible;
	if (healing != nullptr) healing->visible = visible;
	if (hearts != nullptr) hearts->visible = visible;
	// shield fx updates its own visibility
	if (aura_ != nullptr) {
		if (aura_->parent == nullptr && parent != nullptr) {
			// Java calls aura.show(this, 0) here; show() needs the parent.
			aura_->show(*parent, *this, 0);
		}
		aura_->visible = visible;
		watabou::utils::PointF auraCenter = center();
		aura_->point(auraCenter);
	}
	if (glowBlock != nullptr) glowBlock->visible = visible;

	if (sleeping) {
		showSleep();
	} else {
		hideSleep();
	}
	if (emo != nullptr && emo->alive) {
		emo->visible = visible;
	}
}

// Java: @Override public void resetColor() (:649-655)
void CharSprite::resetColor() {
	watabou::noosa::Visual::resetColor();
	if (invisible != nullptr) {
		alpha(0.4f);
	}
}

// Java: public void showSleep() (:657-668)
void CharSprite::showSleep() {
	if (emo == nullptr || emo->kind() != effects::EmoIcon::Kind::SLEEP) {
		hideEmo();
		const spd::Ref<watabou::noosa::Image> icon = ui::get(ui::Icons::SLEEP);
		const watabou::utils::RectF iconFrame = icon->frame();
		emo = spd::makeRef<effects::EmoIcon::Sleep>(this, icon->texture,
		                                           &iconFrame);
		emo->visible = visible;
		scenes::GameScene::emoIcon(emo);
	}
	idle();
}

// Java: public void hideSleep() (:670-677)
void CharSprite::hideSleep() {
	if (emo != nullptr && emo->kind() == effects::EmoIcon::Kind::SLEEP) {
		hideEmo();
	}
}

// Java: public void showAlert() (:679-689)
void CharSprite::showAlert() {
	if (emo == nullptr || emo->kind() != effects::EmoIcon::Kind::ALERT) {
		hideEmo();
		const spd::Ref<watabou::noosa::Image> icon = ui::get(ui::Icons::ALERT);
		const watabou::utils::RectF iconFrame = icon->frame();
		emo = spd::makeRef<effects::EmoIcon::Alert>(this, icon->texture,
		                                           &iconFrame);
		emo->visible = visible;
		scenes::GameScene::emoIcon(emo);
	}
}

// Java: public void hideAlert() (:691-698)
void CharSprite::hideAlert() {
	if (emo != nullptr && emo->kind() == effects::EmoIcon::Kind::ALERT) {
		hideEmo();
	}
}

// Java: public void showInvestigate() (:700-710)
void CharSprite::showInvestigate() {
	if (emo == nullptr ||
	    emo->kind() != effects::EmoIcon::Kind::INVESTIGATE) {
		hideEmo();
		const spd::Ref<watabou::noosa::Image> icon =
			ui::get(ui::Icons::INVESTIGATE);
		const watabou::utils::RectF iconFrame = icon->frame();
		emo = spd::makeRef<effects::EmoIcon::Investigate>(this, icon->texture,
		                                                 &iconFrame);
		emo->visible = visible;
		scenes::GameScene::emoIcon(emo);
	}
}

// Java: public void hideInvestigate() (:712-719)
void CharSprite::hideInvestigate() {
	if (emo != nullptr &&
	    emo->kind() == effects::EmoIcon::Kind::INVESTIGATE) {
		hideEmo();
	}
}

// Java: public void showLost() (:721-731)
void CharSprite::showLost() {
	if (emo == nullptr || emo->kind() != effects::EmoIcon::Kind::LOST) {
		hideEmo();
		const spd::Ref<watabou::noosa::Image> icon = ui::get(ui::Icons::LOST);
		const watabou::utils::RectF iconFrame = icon->frame();
		emo = spd::makeRef<effects::EmoIcon::Lost>(this, icon->texture,
		                                          &iconFrame);
		emo->visible = visible;
		scenes::GameScene::emoIcon(emo);
	}
}

// Java: public void hideLost() (:733-740)
void CharSprite::hideLost() {
	if (emo != nullptr && emo->kind() == effects::EmoIcon::Kind::LOST) {
		hideEmo();
	}
}

// Java: public void hideEmo() (:742-749)
void CharSprite::hideEmo() {
	if (emo != nullptr) {
		emo->killAndErase();
		emo = nullptr;
	}
}

// Java: @Override public void kill() (:751-764)
void CharSprite::kill() {
	MovieClip::kill();

	hideEmo();

	for (State s : kAllStates) {
		processStateRemoval(s);
	}

	if (health != nullptr) {
		health->killAndErase();
	}
}

// Java: @Override public void draw() (:778-812)
void CharSprite::draw() {
	if (!texture) return;

	// Java's `(!dirty && buffer == null)` early-out is a GL vertex-buffer
	// cache; the software renderer keeps no such buffer (see the header).

	if (renderShadow) {
		watabou::noosa::Camera* const cam = camera();
		watabou::noosa::Renderer* const renderer =
			watabou::noosa::Game::renderer();
		if (cam != nullptr && renderer != nullptr) {
			// Java builds the shadow from the just-updated matrix inside
			// updateMatrix(); the port's Visual::updateMatrix is not virtual,
			// so refresh the matrix here and copy it
			// (CharSprite.java:766-776).
			watabou::noosa::Visual::draw();

			watabou::noosa::Transform2D shadowMatrix = matrix_;
			shadowMatrix.translate(
				(width * (1.0f - shadowWidth)) / 2.0f,
				(height * (1.0f - shadowHeight)) + shadowOffset);
			shadowMatrix.scale(shadowWidth, shadowHeight);

			// Java: script.lighting(0, 0, 0, am * .6f, 0, 0, 0, aa * .6f);
			watabou::noosa::Lighting shadowLighting;
			shadowLighting.rm = 0;
			shadowLighting.gm = 0;
			shadowLighting.bm = 0;
			shadowLighting.am = am * 0.6f;
			shadowLighting.ra = 0;
			shadowLighting.ga = 0;
			shadowLighting.ba = 0;
			shadowLighting.aa = aa * 0.6f;

			renderer->drawTexture(*texture, frame_, width, height,
			                      shadowMatrix, *cam, flipHorizontal,
			                      flipVertical, shadowLighting);
		}
	}

	MovieClip::draw();
}

// Java: @Override public void onComplete(Tweener tweener) (:814-840)
void CharSprite::onComplete(watabou::noosa::tweeners::Tweener* tweener) {
	if (tweener == jumpTweener.get()) {
		if (visible && ch != nullptr && Dungeon::level != nullptr &&
		    waterAt(requireLevel("CharSprite::onComplete"), ch->pos,
		            "CharSprite::onComplete") &&
		    !ch->flying) {
			scenes::GameScene::ripple(ch->pos);
		}
		if (jumpCallback != nullptr) {
			jumpCallback->call();
		}
		// Java: GameScene.sortMobSprites(); -- no-op without a live scene.
		scenes::GameScene::sortMobSprites();
	} else if (tweener == motion.get()) {
		isMoving = false;

		// Java's stack reference kept the tweener alive while this update()
		// ran. Here the group drops its Ref inside killAndErase(), so park it
		// in retiredTweener_ until the next move() (see the field comment).
		retiredTweener_ = motion;
		motion->killAndErase();
		motion = nullptr;

		if (ch != nullptr) {
			ch->onMotionComplete();
		}
		// Java: GameScene.sortMobSprites(); notifyAll(); -- no-op without a
		// live scene; notifyAll() has no meaning in the single-threaded port.
		scenes::GameScene::sortMobSprites();
	}
}

// Java: @Override public synchronized void onComplete(Animation anim)
// (:842-864)
void CharSprite::onComplete(Animation& anim) {
	if (animCallback != nullptr) {
		spd::Ref<watabou::utils::Callback> executing = animCallback;
		animCallback = nullptr;
		executing->call();
	} else {
		if (&anim == attack_.get()) {
			idle();
			// Java dereferences ch unconditionally; the guard keeps a sprite
			// that was never linked (tests, teardown) from crashing where the
			// port has no exception to throw.
			if (ch != nullptr) {
				ch->onAttackComplete();
			}
		} else if (&anim == operate_.get()) {
			idle();
			if (ch != nullptr) {
				ch->onOperateComplete();
			}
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
