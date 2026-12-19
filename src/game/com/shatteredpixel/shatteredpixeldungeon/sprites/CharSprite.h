// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.CharSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   CharSprite.java (892 lines)
//
// WHAT THIS IS: the character-sprite foundation every actor sprite derives
// from: the six animation slots (idle/run/attack/operate/zap/die), the link to
// the Char it represents, movement and jump tweeners, the add()/remove() State
// queue with its per-state effects, flash(), and the shadow pass in draw().
//
// PORTED IN FULL (Java line ranges):
//   * colour constants, the static move interval, FLASH_INTERVAL (:66-74);
//   * perspectiveRaise / shadow fields / visibleOutOfFFOV (:77-86);
//   * the State enum (:88-90) and the animation slots (:92-97);
//   * play()'s dying-animation gate (:138-144);
//   * link()/destroy()/linkVisuals() (:146-179), including the
//     CharHealthIndicator (created and added to GameScene's group);
//   * worldToCamera()/place() (:181-193);
//   * idle()/move()/setMoveInterval()/destinationCenter()/interruptMotion()
//     (:215-254);
//   * attack()/operate()/zap() (:256-284);
//   * turnTo() (:286-294);
//   * jump() and JumpTweener (:296-309, :866-891);
//   * die() (:311-321);
//   * flash() (:359-362);
//   * the State queue: add()/aura()/remove()/clearAura() and both process
//     methods (:364-386, :470-486, :488-572);
//   * update() (:574-647) including the FX visibility propagation;
//   * resetColor() (:649-655);
//   * the EmoIcon family (:657-749);
//   * kill() (:751-764);
//   * draw(), including the shadow quad (:766-812).
//
// STUBBED HOOKS (each hook is a documented no-op or a guarded seam):
//   * FloatingText -- showStatus()/showStatusWithIcon() format the final text
//     (Java's varargs are folded at the call site) and go through
//     FloatingText::show, whose provider GameScene installs; with no scene the
//     call is a no-op like Java's null GameScene.status().
//   * Messages.format's varargs -- the port passes the already-formatted text.
//
// WIRED IN WAVE 43 (the sprite back-reference now exists):
//   * CharHealthIndicator -- link() creates/retargets it and GameScene owns it;
//     die()/kill() erase it.
//   * Splash -- burst()/bloodBurstA() place the splash on the scene emitter.
//   * GameScene.ripple -- move() and the jump completion call it.
//
// WIRED IN WAVE 42 (the emitter layer now exists):
//   * emitter()/centerEmitter()/bottomEmitter() ask the scene's bounded
//     emitter pool and position it on this sprite, exactly like Java.
//   * every State branch whose dependencies are ported now runs: BURNING
//     (FlameParticle + Sample), LEVITATING (Speck.JET), FROZEN (IceBlock),
//     ILLUMINATED (TorchHalo), CHILLED (SnowParticle), DARKENED (DarkBlock),
//     MARKED (ShadowParticle.UP), HEALING (Speck.HEALING), SHIELDED
//     (ShieldHalo), HEARTS (Speck.HEART), GLOWING (GlowBlock) and AURA
//     (Flare). update() propagates `visible` to every held gizmo.
//   * EmoIcon: the four icons are built from ui::Icons, added to the scene's
//     emoicon group, and tracked in `emo`.
//   * AlphaTweener for INVISIBLE IS wired (noosa/tweeners is available): the
//     state adds the tweener to the parent group, or sets alpha(0.4) when
//     there is no parent, and resetColor() re-applies the 0.4 alpha exactly
//     like Java.
//   * PARALYSED IS wired: add() pauses, remove() unpauses.
//
// NAMESPACE DEVIATION: CharSprite's Java package is
// com.shatteredpixel.shatteredpixeldungeon.sprites, a sibling of `actors`.
// Char.h and Mob.h (already ported, not owned by this batch) forward-declare
// `actors::sprites::CharSprite` and type Char::sprite with exactly that
// pointer, so the class is defined there. The files keep the Java directory
// layout. MobSprite uses the same nesting.
//
// OTHER DEVIATIONS (each pinned where it matters):
//   * play() and resetColor() SHADOW non-virtual MovieClip/Visual methods
//     (in Java everything is virtual): calls through CharSprite* behave like
//     Java, calls through MovieClip*/Visual* bind the base version. Same
//     documented pattern as DungeonTilemap::overlapsPoint.
//   * updateMatrix() is not overridden: Visual::updateMatrix is non-virtual
//     here, so draw() builds the shadow matrix itself with the same
//     translate/scale order.
//   * Java's synchronized blocks and notifyAll() have no counterpart in the
//     single-threaded port; the bodies do the same work without locks.
//   * motion/jumpTweener/invisible/animCallback are spd::Ref members (Java
//     fields are GC references). The group that receives a tweener owns it
//     too; a completed motion is retired through retiredTweener_ so it cannot
//     die inside Tweener::update (see the .cpp).
//   * `ch` is a non-owning Char*: the level/scheduler owns the char, exactly
//     like Java's reference without the GC.
//
// NAME DEVIATIONS: the animation fields idle/run/attack/operate/zap/die are
// idle_/run_/attack_/operate_/zap_/die_ because Java also has methods with
// those names (see the field comment above); the Flare field `aura` is `aura_`
// because Java also has an aura(int, int) method. Every other member keeps its
// Java spelling.
#pragma once

#include <cstdint>
#include <set>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/watabou/noosa/MovieClip.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/noosa/tweeners/AlphaTweener.h"
#include "game/com/watabou/noosa/tweeners/PosTweener.h"
#include "game/com/watabou/noosa/tweeners/Tweener.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace effects {
class DarkBlock;
class EmoIcon;
class Flare;
class GlowBlock;
class IceBlock;
class ShieldHalo;
class TorchHalo;
}  // namespace effects

namespace ui {
class CharHealthIndicator;
}  // namespace ui

namespace actors {
namespace sprites {

class CharSprite : public watabou::noosa::MovieClip,
                   public watabou::noosa::MovieClip::Listener,
                   public watabou::noosa::tweeners::Tweener::Listener {
public:
	// Java: colour constants for floating text (:66-70).
	static constexpr int DEFAULT = 0xFFFFFF;
	static constexpr int POSITIVE = 0x00FF00;
	static constexpr int NEGATIVE = 0xFF0000;
	static constexpr int WARNING = 0xFF8800;
	static constexpr int NEUTRAL = 0xFFFF00;

	// Java: public static final float DEFAULT_MOVE_INTERVAL = 0.1f; (:72)
	static constexpr float DEFAULT_MOVE_INTERVAL = 0.1f;

	// Java (:88-90).
	enum class State {
		BURNING,
		LEVITATING,
		INVISIBLE,
		PARALYSED,
		FROZEN,
		ILLUMINATED,
		CHILLED,
		DARKENED,
		MARKED,
		HEALING,
		SHIELDED,
		HEARTS,
		GLOWING,
		AURA,
	};

	CharSprite();

	// Java: @Override public void play(Animation anim) (:138-144).
	// SHADOW: MovieClip::play is non-virtual in this port; see the header.
	void play(const spd::Ref<Animation>& anim);

	// Java: public void link(Char ch) (:146-166).
	void link(Char& ch);
	void destroy() override;
	// Java: public void linkVisuals(Char ch) (:176-179) -- do nothing.
	virtual void linkVisuals(Char& ch);

	// Java: public PointF worldToCamera(int cell) (:181-189).
	watabou::utils::PointF worldToCamera(int cell);
	// Java: public void place(int cell) (:191-193).
	void place(int cell);

	// Java: public void showStatus(int, String, Object...) (:195-197) and
	// showStatusWithIcon(...) (:199-213). Java's varargs are already folded
	// into `text` by the caller; the icon id is FloatingText's. Virtual like
	// every Java method -- a headless test sprite records the calls instead
	// of pushing FloatingTexts.
	virtual void showStatus(int color, const spd::String& text);
	virtual void showStatusWithIcon(int color, const spd::String& text, int icon);

	// Java: public void idle() (:215-217).
	void idle();

	// Java: public void move(int from, int to) (:219-234).
	void move(int from, int to);
	// Java: public static void setMoveInterval(float interval) (:236-238).
	static void setMoveInterval(float interval);

	// Java: public PointF destinationCenter() (:240-248).
	watabou::utils::PointF destinationCenter();
	// Java: public void interruptMotion() (:250-254).
	void interruptMotion();

	// Java: public void attack(int) (:256-258) / attack(int, Callback)
	// (:260-264); operate (:266-274); zap (:276-284).
	void attack(int cell);
	void attack(int cell, const spd::Ref<watabou::utils::Callback>& callback);
	void operate(int cell);
	void operate(int cell, const spd::Ref<watabou::utils::Callback>& callback);
	void zap(int cell);
	void zap(int cell, const spd::Ref<watabou::utils::Callback>& callback);

	// Java: public void turnTo(int from, int to) (:286-294).
	void turnTo(int from, int to);

	// Java: public void jump(int from, int to, Callback) (:296-299) and
	// jump(int, int, float height, float duration, Callback) (:301-309).
	void jump(int from, int to, const spd::Ref<watabou::utils::Callback>& callback);
	void jump(int from, int to, float height, float duration,
	          const spd::Ref<watabou::utils::Callback>& callback);

	// Java: public void die() (:311-321). Virtual like every Java method;
	// MobSprite/HeroSprite subclasses may override the death visual.
	virtual void die();

	// Port-only: true once die() started the dying animation. The scene
	// reconcile uses it so a subclass die() with side effects is not replayed
	// after Char::die already forwarded.
	bool isDying() const { return curAnim != nullptr && curAnim == die_; }

	// Java: public Emitter emitter()/centerEmitter()/bottomEmitter()
	// (:323-339). Each borrows from the scene's bounded emitter pool and
	// positions it on this sprite (emitter), its centre (centerEmitter) or its
	// feet (bottomEmitter); nullptr when no GameScene is active.
	watabou::noosa::particles::Emitter* emitter();
	watabou::noosa::particles::Emitter* centerEmitter();
	watabou::noosa::particles::Emitter* bottomEmitter();

	// Java: public void burst(int color, int n) (:341-345).
	void burst(int color, int n);
	// Java: public void bloodBurstA(PointF from, int damage) (:347-353).
	// Virtual like every Java method: HeroSprite/MirrorSprite/SpawnerSprite
	// override it (HeroSprite's is intentionally empty: content rating).
	virtual void bloodBurstA(const watabou::utils::PointF& from, int damage);
	// Java: public int blood() (:355-357).
	int blood();

	// Java: public void flash() (:359-362).
	void flash();

	// Java: public void add(State) (:366-376), aura(int, int) (:382-386),
	// remove(State) (:472-482), clearAura() (:484-486).
	void add(State state);
	void aura(int color, int nRays);
	void remove(State state);
	void clearAura();

	void update() override;

	// Java: @Override public void resetColor() (:649-655).
	// SHADOW: Visual::resetColor is non-virtual in this port; see the header.
	void resetColor();

	// Java (:657-749). Each show*() creates the ported EmoIcon subclass from
	// the real Icons sheet and hands it to GameScene::emoIcon(); hide*()
	// erases it.
	void showSleep();
	void hideSleep();
	void showAlert();
	void hideAlert();
	void showInvestigate();
	void hideInvestigate();
	void showLost();
	void hideLost();
	void hideEmo();

	void kill() override;
	void draw() override;

	// Java: @Override public void onComplete(Tweener) (:814-840) and
	// @Override public synchronized void onComplete(Animation) (:842-864).
	void onComplete(watabou::noosa::tweeners::Tweener* tweener) override;
	void onComplete(Animation& anim) override;

	// Java: public boolean visibleOutOfFFOV = false; (:86)
	bool visibleOutOfFFOV = false;

	// Java: public Char ch; (:128). Non-owning, see the header comment.
	Char* ch = nullptr;

	// Java: protected CharHealthIndicator health; (:119). Owned while it lives
	// in the scene's healthIndicators group; the constructor cannot add itself
	// (a C++ constructor has no Ref to itself), so link() adds it.
	spd::Ref<ui::CharHealthIndicator> health;

	// Java: public volatile boolean isMoving = false; (:131). No threads in
	// the port, so the volatile qualifier is dropped.
	bool isMoving = false;

protected:
	// Port-only: the two Java lines every concrete sprite constructor starts
	// with -- `texture( <asset> )` followed by `new TextureFilm( texture, w, h )`.
	// The asset name is resolved through Texture::get (BitmapCache HAL loader),
	// so the film slices the real sheet. Headless-safe: when the sheet is not
	// available the texture stays null and the synthetic SpritesAMFrames grid
	// keeps every frame id and the exact frame size.
	watabou::noosa::TextureFilm sheet(const char* assetName, int frameWidth,
	                                 int frameHeight);

	// Java: protected float perspectiveRaise = 6 / 16f; (:77)
	float perspectiveRaise = 6 / 16.0f;

	// Java (:81-84).
	bool renderShadow = false;
	float shadowWidth = 1.2f;
	float shadowHeight = 0.25f;
	float shadowOffset = 0.25f;

	// Java (:92-99). NAME DEVIATION: Java has BOTH the Animation field and a
	// method for idle/attack/operate/zap/die; C++ cannot, so the fields carry
	// the port's trailing underscore (idle_/attack_/operate_/zap_/die_, and
	// run_ for symmetry). The methods keep Java's names.
	spd::Ref<Animation> idle_;
	spd::Ref<Animation> run_;
	spd::Ref<Animation> attack_;
	spd::Ref<Animation> operate_;
	spd::Ref<Animation> zap_;
	spd::Ref<Animation> die_;
	spd::Ref<watabou::utils::Callback> animCallback;

	// Java: protected PosTweener motion; (:101)
	spd::Ref<watabou::noosa::tweeners::PosTweener> motion;

	// Java: protected AlphaTweener invisible; (:115)
	spd::Ref<watabou::noosa::tweeners::AlphaTweener> invisible;

	// Java: protected float flashTime = 0; (:124)
	float flashTime = 0;

	// Java: protected boolean sleeping = false; (:126)
	bool sleeping = false;

	// Java (:101-118): the per-state gizmos. The scene emitter pool owns the
	// emitters (Java's references did), so they are non-owning pointers here;
	// the halos/blocks are Refs like Java's fields.
	watabou::noosa::particles::Emitter* burning = nullptr;
	watabou::noosa::particles::Emitter* chilled = nullptr;
	watabou::noosa::particles::Emitter* marked = nullptr;
	watabou::noosa::particles::Emitter* levitation = nullptr;
	watabou::noosa::particles::Emitter* healing = nullptr;
	watabou::noosa::particles::Emitter* hearts = nullptr;

	spd::Ref<effects::IceBlock> iceBlock;
	spd::Ref<effects::DarkBlock> darkBlock;
	spd::Ref<effects::GlowBlock> glowBlock;
	spd::Ref<effects::TorchHalo> light;
	spd::Ref<effects::ShieldHalo> shield;
	spd::Ref<effects::Flare> aura_;

	spd::Ref<effects::EmoIcon> emo;

	// Java: protected synchronized void processStateAddition(State)
	// (:388-468) / processStateRemoval(State) (:488-572).
	virtual void processStateAddition(State state);
	virtual void processStateRemoval(State state);

private:
	// Java: private static float moveInterval = DEFAULT_MOVE_INTERVAL; (:73)
	inline static float moveInterval = DEFAULT_MOVE_INTERVAL;
	// Java: private static final float FLASH_INTERVAL = 0.05f; (:74)
	static constexpr float FLASH_INTERVAL = 0.05f;

	// Java: private final HashSet<State> stateAdditions/stateRemovals
	// (:364, :470). std::set keeps the iteration deterministic; Java's
	// HashSet order was never specified.
	std::set<State> stateAdditions;
	std::set<State> stateRemovals;

	// Java: private int auraColor/auraRays (:378-379).
	int auraColor = 0;
	int auraRays = 0;

	// Java: private Tweener jumpTweener; private Callback jumpCallback;
	// (:121-122)
	spd::Ref<watabou::noosa::tweeners::Tweener> jumpTweener;
	spd::Ref<watabou::utils::Callback> jumpCallback;

	// Holds a motion that completed inside Tweener::update until the next
	// move()/destruction, so onComplete can erase it from the group without
	// destroying the object the running update() still uses (Java's stack
	// reference did that for free). See CharSprite.cpp.
	spd::Ref<watabou::noosa::tweeners::Tweener> retiredTweener_;

	// Java: private static class JumpTweener extends Tweener (:866-891).
	class JumpTweener;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
