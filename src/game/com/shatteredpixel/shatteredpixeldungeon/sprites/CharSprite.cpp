// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.CharSprite.
// See CharSprite.h for the port notes and the Java line ranges.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"

#include <algorithm>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Renderer.h"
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
		//       else health.target(ch); -- CharHealthIndicator is unported.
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
// (:195-197). FloatingText is unported: documented no-op.
void CharSprite::showStatus(int color, const spd::String& text) {
	(void)color;
	(void)text;
}

// Java: public void showStatusWithIcon(int color, String text, int icon,
// Object... args) (:199-213). FloatingText is unported: documented no-op.
void CharSprite::showStatusWithIcon(int color, const spd::String& text,
                                   int icon) {
	(void)color;
	(void)text;
	(void)icon;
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
			// Java: GameScene.ripple(from); -- GameScene has no ripple here.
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

	// Java: if (health != null) health.killAndErase(); -- unported.
}

// Java: public Emitter emitter() (:323-327)
watabou::noosa::particles::Emitter* CharSprite::emitter() {
	// Java: Emitter emitter = GameScene.emitter();
	//       if (emitter != null) emitter.pos(this);
	// GameScene has no emitter() pool in this build, so the honest result is
	// Java's own "no emitter" branch.
	return nullptr;
}

// Java: public Emitter centerEmitter() (:329-333)
watabou::noosa::particles::Emitter* CharSprite::centerEmitter() {
	return nullptr;
}

// Java: public Emitter bottomEmitter() (:335-339)
watabou::noosa::particles::Emitter* CharSprite::bottomEmitter() {
	return nullptr;
}

// Java: public void burst(int color, int n) (:341-345). Splash is unported.
void CharSprite::burst(int color, int n) {
	(void)color;
	(void)n;
}

// Java: public void bloodBurstA(PointF from, int damage) (:347-353). Splash is
// unported, so the particle count has no consumer; the method is a no-op.
void CharSprite::bloodBurstA(const watabou::utils::PointF& from, int damage) {
	(void)from;
	(void)damage;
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
		// burning emitter + FlameParticle.FACTORY + Sample: unported.
		break;
	case State::LEVITATING:
		// levitation emitter + Speck.JET: unported.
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
		// IceBlock.freeze(this): unported.
		break;
	case State::ILLUMINATED:
		// TorchHalo + GameScene.effect: unported.
		break;
	case State::CHILLED:
		// chilled emitter + SnowParticle.FACTORY: unported.
		break;
	case State::DARKENED:
		// DarkBlock.darken(this): unported.
		break;
	case State::MARKED:
		// marked emitter + ShadowParticle.UP: unported.
		break;
	case State::HEALING:
		// healing emitter + Speck.HEALING: unported.
		break;
	case State::SHIELDED:
		// ShieldHalo + GameScene.effect: unported.
		break;
	case State::HEARTS:
		// hearts emitter + Speck.HEART: unported.
		break;
	case State::GLOWING:
		// GlowBlock.lighten(this): unported.
		break;
	case State::AURA:
		// Flare: unported. auraColor/auraRays are kept by aura() so the data
		// is ready when Flare lands.
		break;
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
		// burning emitter: unported (no field exists).
		break;
	case State::LEVITATING:
		// levitation emitter: unported.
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
		// iceBlock.melt(): unported.
		break;
	case State::ILLUMINATED:
		// light.putOut(): unported.
		break;
	case State::CHILLED:
		// chilled emitter: unported.
		break;
	case State::DARKENED:
		// darkBlock.lighten(): unported.
		break;
	case State::MARKED:
		// marked emitter: unported.
		break;
	case State::HEALING:
		// healing emitter: unported.
		break;
	case State::SHIELDED:
		// shield.putOut(): unported.
		break;
	case State::HEARTS:
		// hearts emitter: unported.
		break;
	case State::GLOWING:
		// glowBlock.darken(): unported.
		break;
	case State::AURA:
		// aura.killAndErase(): unported.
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

	// Java propagates `visible` to burning/levitation/iceBlock/light/chilled/
	// darkBlock/marked/healing/hearts/aura/glowBlock and the emo icon. None of
	// those gizmos exists here, so there is nothing to propagate.

	if (sleeping) {
		showSleep();
	} else {
		hideSleep();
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
	// Java: replaces emo with EmoIcon.Sleep (unported) and calls idle().
	idle();
}

// Java: public void hideSleep() (:670-677)
void CharSprite::hideSleep() {}

// Java: public void showAlert() (:679-689)
void CharSprite::showAlert() {}

// Java: public void hideAlert() (:691-698)
void CharSprite::hideAlert() {}

// Java: public void showInvestigate() (:700-710)
void CharSprite::showInvestigate() {}

// Java: public void hideInvestigate() (:712-719)
void CharSprite::hideInvestigate() {}

// Java: public void showLost() (:721-731)
void CharSprite::showLost() {}

// Java: public void hideLost() (:733-740)
void CharSprite::hideLost() {}

// Java: public void hideEmo() (:742-749)
void CharSprite::hideEmo() {}

// Java: @Override public void kill() (:751-764)
void CharSprite::kill() {
	MovieClip::kill();

	hideEmo();

	for (State s : kAllStates) {
		processStateRemoval(s);
	}

	// Java: if (health != null) health.killAndErase(); -- unported.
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
			// Java: GameScene.ripple(ch.pos); -- unported no-op.
		}
		if (jumpCallback != nullptr) {
			jumpCallback->call();
		}
		// Java: GameScene.sortMobSprites(); -- unported no-op.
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
		// Java: GameScene.sortMobSprites(); notifyAll(); -- no-op here.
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
