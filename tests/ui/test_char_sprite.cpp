// Tests for the SPD sprites CharSprite / MobSprite foundation port.
//
// WHAT THIS PINS
//  1. Construction defaults: no animation, no linked char, shadow off, the
//     6/16 perspective raise, listener wired to the sprite itself.
//  2. Frame selection through MovieClip: play() shows frame 0, update()
//     advances by Game.elapsed, a looped animation wraps, a non-looped one
//     clamps on its last frame and finishes.
//  3. onComplete(Animation): an animCallback runs exactly once and is
//     cleared; attack/operate return to idle and call back into Char.
//  4. play()'s gate: the death animation cannot be interrupted.
//  5. The State queue: PARALYSED pauses/resumes immediately, INVISIBLE fades
//     to alpha 0.4 and back, the unported state hooks are safe no-ops, aura
//     data is accepted, kill() drains everything.
//  6. update()'s paused path force-completes a non-looped animation.
//  7. link()/destroy(): the Char <-> sprite round trip, renderShadow, the
//     worldToCamera placement (level width, tile size, perspective raise),
//     turnTo() facing and updateSpriteState() delivery.
//  8. move(): the PosTweener joins the parent group, isMoving is set, and
//     completion clears it, retires the tweener and calls
//     Char.onMotionComplete().
//  9. jump(): the parabolic offset and shadow offset.
// 10. flash(): additive channels set, then reset after FLASH_INTERVAL.
// 11. MobSprite: sleeping follows Mob.state (and death wins), the death
//     animation queues a fade that kills the sprite, fall() spins/shrinks and
//     drops.
// 12. The sprite hooks (status text, burst, emitter accessors, emo icons) are
//     safe on a linked sprite with a level but no scene.

#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/RectF.h"

using spd::Ref;
using spd::makeRef;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::mobs::Mob;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::CharSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::MobSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::watabou::noosa::Camera;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Group;
using spd::game::com::watabou::noosa::MovieClip;
using spd::game::com::watabou::utils::Callback;
using spd::game::com::watabou::utils::PointF;
using spd::game::com::watabou::utils::RectF;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// Minimal concrete Level: setSize() fills every array the sprite maths reads
// (width/length/water). build/createMobs/createItems are all the abstract
// Level contract needs.
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.CharSpriteLevel";
	}
};

// A Char whose sprite callbacks only count: Char's real bodies schedule the
// actor, which this test does not run.
class TestChar : public Char {
public:
	int attackCompletions = 0;
	int operateCompletions = 0;
	int motionCompletions = 0;

	bool act() override { return false; }
	const char* javaClassName() const override {
		return "com.spdtest.CharSpriteChar";
	}
	void onAttackComplete() override { attackCompletions++; }
	void onOperateComplete() override { operateCompletions++; }
	void onMotionComplete() override { motionCompletions++; }
};

// Exposes the protected animation slots and MovieClip state.
class TestSprite : public CharSprite {
public:
	void setIdle(const Ref<MovieClip::Animation>& a) { idle_ = a; }
	void setRun(const Ref<MovieClip::Animation>& a) { run_ = a; }
	void setAttack(const Ref<MovieClip::Animation>& a) { attack_ = a; }
	void setOperate(const Ref<MovieClip::Animation>& a) { operate_ = a; }
	void setDie(const Ref<MovieClip::Animation>& a) { die_ = a; }
	void setAnimCallback(const Ref<Callback>& cb) { animCallback = cb; }

	Ref<MovieClip::Animation> current() const { return curAnim; }
	int currentFrame() const { return curFrame; }
	bool finishedNow() const { return finished; }
	bool isPaused() const { return paused; }
	bool shadowEnabled() const { return renderShadow; }
	float raiseValue() const { return perspectiveRaise; }
	float shadowOffsetValue() const { return shadowOffset; }
	bool listenerIsSelf() const { return listener == this; }
};

class CountingCallback : public Callback {
public:
	explicit CountingCallback(int& count) : count_(&count) {}
	void call() override { ++(*count_); }

private:
	int* count_;
};

class TestMob : public Mob {
public:
	const char* javaClassName() const override {
		return "com.spdtest.CharSpriteMob";
	}
};

class TestMobSprite : public MobSprite {
public:
	void setDie(const Ref<MovieClip::Animation>& a) { die_ = a; }
	bool isSleeping() const { return sleeping; }
};

Ref<TestLevel> installLevel(int width, int height) {
	Ref<TestLevel> level = makeRef<TestLevel>();
	level->setSize(width, height);
	Dungeon::level = level;
	return level;
}

Ref<MovieClip::Animation> makeAnim(int fps, bool looped,
                                  std::initializer_list<RectF> frames) {
	Ref<MovieClip::Animation> anim = makeRef<MovieClip::Animation>(fps, looped);
	anim->setFrames(std::vector<RectF>(frames));
	return anim;
}

}  // namespace

int main() {
	// The headless defaults the placement maths relies on.
	Camera::main = nullptr;
	PixelScene::defaultZoom = 1.0f;
	Game::elapsed = 0.0f;

	// ------------------------------------------- 1: construction defaults
	{
		Ref<TestSprite> sprite = makeRef<TestSprite>();
		check(sprite->ch == nullptr, "no char linked initially");
		check(!sprite->isMoving, "not moving initially");
		check(!sprite->visibleOutOfFFOV, "visibleOutOfFFOV defaults to false");
		check(!sprite->shadowEnabled(), "the shadow is off until link()");
		checkNear(sprite->raiseValue(), 0.375f,
		          "perspectiveRaise is 6/16 pixels");
		check(sprite->current() == nullptr, "no animation is playing");
		check(sprite->listenerIsSelf(),
		      "the MovieClip listener is the sprite itself");
	}

	// ------------------------------------------- 2: frame selection
	{
		Ref<TestSprite> sprite = makeRef<TestSprite>();
		Ref<MovieClip::Animation> idleAnim = makeAnim(
			2, true, {RectF(0.0f, 0.0f, 0.5f, 1.0f),
			          RectF(0.5f, 0.0f, 1.0f, 1.0f)});
		sprite->setIdle(idleAnim);
		sprite->idle();
		check(sprite->current() == idleAnim, "idle() plays the idle animation");
		check(sprite->currentFrame() == 0, "the first frame is shown");
		checkNear(sprite->frame().left, 0.0f, "frame 0 uses the first RectF");

		Game::elapsed = 0.6f;
		sprite->update();
		check(sprite->currentFrame() == 1, "one delay advances one frame");
		checkNear(sprite->frame().left, 0.5f, "frame 1 uses the second RectF");

		sprite->update();  // 0.1 + 0.6 > 0.5: wraps because looped
		check(sprite->currentFrame() == 0, "a looped animation wraps to 0");

		// A non-looped animation clamps on its last frame and finishes.
		Ref<MovieClip::Animation> once = makeAnim(
			2, false, {RectF(0.0f, 0.0f, 0.5f, 1.0f),
			           RectF(0.5f, 0.0f, 1.0f, 1.0f)});
		sprite->play(once);
		Game::elapsed = 0.6f;
		sprite->update();
		check(sprite->currentFrame() == 1, "non-looped reaches frame 1");
		check(!sprite->finishedNow(), "not finished until the clamp");
		sprite->update();
		check(sprite->currentFrame() == 1, "non-looped clamps on the last frame");
		check(sprite->finishedNow(), "the clamp sets finished");
	}

	// -------------------------------- 3: animCallback and attack/operate
	{
		Ref<TestLevel> level = installLevel(11, 11);
		Ref<TestChar> ch = makeRef<TestChar>();

		Ref<TestSprite> sprite = makeRef<TestSprite>();
		sprite->link(*ch);

		int calls = 0;
		Ref<MovieClip::Animation> once =
			makeAnim(1, false, {RectF(0.0f, 0.0f, 1.0f, 1.0f)});
		sprite->setAnimCallback(makeRef<CountingCallback>(calls));
		sprite->play(once);
		Game::elapsed = 1.5f;
		sprite->update();
		check(calls == 1, "the animCallback runs on completion");
		sprite->update();
		check(calls == 1, "the animCallback is cleared after running");

		Ref<MovieClip::Animation> idleAnim =
			makeAnim(1, true, {RectF(0.0f, 0.0f, 1.0f, 1.0f)});
		Ref<MovieClip::Animation> attackAnim =
			makeAnim(1, false, {RectF(0.0f, 0.0f, 1.0f, 1.0f)});
		Ref<MovieClip::Animation> operateAnim =
			makeAnim(1, false, {RectF(0.0f, 0.0f, 1.0f, 1.0f)});
		sprite->setIdle(idleAnim);
		sprite->setAttack(attackAnim);
		sprite->setOperate(operateAnim);

		sprite->attack(1);
		check(sprite->current() == attackAnim, "attack() plays the attack slot");
		Game::elapsed = 1.5f;
		sprite->update();
		check(ch->attackCompletions == 1,
		      "the attack completion calls Char.onAttackComplete");
		check(sprite->current() == idleAnim,
		      "the attack completion returns to idle");

		sprite->operate(1);
		sprite->update();
		check(ch->operateCompletions == 1,
		      "the operate completion calls Char.onOperateComplete");
		check(sprite->current() == idleAnim,
		      "the operate completion returns to idle");

		// destroy() unlinks the char.
		check(ch->sprite == sprite.get(), "link() set Char.sprite");
		sprite->destroy();
		check(ch->sprite == nullptr, "destroy() cleared Char.sprite");
		Dungeon::level = nullptr;
		(void)level;
	}

	// ------------------------------------------- 4: the dying animation
	{
		Ref<TestSprite> sprite = makeRef<TestSprite>();
		Ref<MovieClip::Animation> dieAnim =
			makeAnim(1, false, {RectF(0.0f, 0.0f, 1.0f, 1.0f)});
		Ref<MovieClip::Animation> idleAnim =
			makeAnim(1, true, {RectF(0.0f, 0.0f, 1.0f, 1.0f)});
		sprite->setDie(dieAnim);
		sprite->setIdle(idleAnim);

		sprite->add(CharSprite::State::PARALYSED);
		check(sprite->isPaused(), "PARALYSED pauses immediately");
		sprite->die();
		check(!sprite->isPaused(), "die() clears PARALYSED");
		check(sprite->current() == dieAnim, "die() plays the death animation");
		sprite->idle();
		check(sprite->current() == dieAnim,
		      "play() cannot interrupt the death animation");

		sprite->remove(CharSprite::State::PARALYSED);
		check(!sprite->isPaused(), "PARALYSED removal unpauses");
	}

	// ------------------------------------------- 5: the State queue
	{
		Ref<TestSprite> sprite = makeRef<TestSprite>();

		sprite->add(CharSprite::State::INVISIBLE);
		sprite->update();  // no parent: the alpha is applied directly
		checkNear(sprite->alpha(), 0.4f,
		          "INVISIBLE fades to 0.4 without a parent");
		sprite->remove(CharSprite::State::INVISIBLE);
		sprite->update();
		checkNear(sprite->alpha(), 1.0f, "INVISIBLE removal restores alpha 1");

		// The unported effect states are safe no-ops.
		sprite->add(CharSprite::State::BURNING);
		sprite->add(CharSprite::State::CHILLED);
		sprite->add(CharSprite::State::FROZEN);
		sprite->add(CharSprite::State::DARKENED);
		sprite->add(CharSprite::State::GLOWING);
		sprite->update();
		sprite->remove(CharSprite::State::BURNING);
		sprite->remove(CharSprite::State::CHILLED);
		sprite->remove(CharSprite::State::FROZEN);
		sprite->remove(CharSprite::State::DARKENED);
		sprite->remove(CharSprite::State::GLOWING);
		sprite->update();
		check(true, "the unported state hooks are safe no-ops");

		sprite->aura(0xFF0000, 12);
		sprite->update();
		sprite->clearAura();
		sprite->update();
		check(true, "aura data is accepted and cleared safely");

		// INVISIBLE with a parent puts the AlphaTweener in the group.
		Ref<Group> group = makeRef<Group>();
		Ref<TestSprite> parented = makeRef<TestSprite>();
		group->add(parented);
		parented->add(CharSprite::State::INVISIBLE);
		parented->update();
		check(group->length == 2, "the alpha tweener joins the parent group");
		parented->remove(CharSprite::State::INVISIBLE);
		parented->update();
		checkNear(parented->alpha(), 1.0f, "removal restores alpha in a group");
		check(group->get(1) == nullptr, "the alpha tweener was erased");

		sprite->kill();
		check(!sprite->exists && !sprite->alive, "kill() marks the sprite dead");
	}

	// ------------------------------------------- 6: the paused path
	{
		Ref<TestChar> ch = makeRef<TestChar>();
		Ref<TestSprite> sprite = makeRef<TestSprite>();
		sprite->ch = ch.get();  // enough for the paused force-complete

		Ref<MovieClip::Animation> attackAnim =
			makeAnim(1, false, {RectF(0.0f, 0.0f, 1.0f, 1.0f)});
		sprite->setAttack(attackAnim);
		sprite->play(attackAnim);
		sprite->add(CharSprite::State::PARALYSED);

		Game::elapsed = 0.0f;  // the animation itself cannot advance
		sprite->update();
		check(sprite->finishedNow(),
		      "a paused non-looped animation is force-finished");
		check(ch->attackCompletions == 1,
		      "the forced completion runs the attack callback");
		sprite->remove(CharSprite::State::PARALYSED);
	}

	// --------------------------------- 7: link/placement/turnTo/flash
	{
		Ref<TestLevel> level = installLevel(11, 11);
		Ref<TestChar> ch = makeRef<TestChar>();
		ch->pos = 0;

		Ref<TestSprite> sprite = makeRef<TestSprite>();
		sprite->link(*ch);

		check(sprite->ch == ch.get(), "link() stores the char");
		check(ch->sprite == sprite.get(), "link() stores the sprite on the char");
		check(sprite->shadowEnabled(), "link() enables the shadow");
		// width/height are 0 (no texture): x = align(8) = 8,
		// y = align(16 - 0 - 16*0.375) = 10.
		checkNear(sprite->x, 8.0f, "cell 0 x from the tile size");
		checkNear(sprite->y, 10.0f, "cell 0 y includes the perspective raise");

		ch->pos = 12;  // row 1, column 1
		sprite->place(ch->pos);
		checkNear(sprite->x, 24.0f, "cell 12 x is (1 + 0.5) * 16");
		checkNear(sprite->y, 26.0f, "cell 12 y is (1 + 1) * 16 - raise");

		ch->pos = 5;  // row 0
		sprite->turnTo(5, 6);
		check(!sprite->flipHorizontal, "moving right faces right");
		sprite->turnTo(5, 4);
		check(sprite->flipHorizontal, "moving left faces left");
		sprite->turnTo(5, 16);  // 16 % 11 == 5: same column, unchanged
		check(sprite->flipHorizontal, "same column keeps the facing");

		sprite->flash();
		check(sprite->ra == 1.0f && sprite->ga == 1.0f &&
		          sprite->ba == 1.0f,
		      "flash() sets the additive channels");
		Game::elapsed = 0.06f;
		sprite->update();
		check(sprite->ra == 0.0f && sprite->ga == 0.0f &&
		          sprite->ba == 0.0f,
		      "the flash expires after FLASH_INTERVAL");

		sprite->destroy();
		check(ch->sprite == nullptr, "destroy() unlinks the char");
		Dungeon::level = nullptr;
		(void)level;
	}

	// ------------------------------------------- 8: move() and the tweener
	{
		Ref<TestLevel> level = installLevel(11, 11);
		Ref<Group> group = makeRef<Group>();
		Ref<TestSprite> sprite = makeRef<TestSprite>();
		group->add(sprite);

		Ref<TestChar> ch = makeRef<TestChar>();
		sprite->link(*ch);
		sprite->setRun(makeAnim(1, true, {RectF(0.0f, 0.0f, 1.0f, 1.0f)}));

		sprite->move(0, 1);
		check(sprite->isMoving, "move() sets isMoving");
		check(group->length == 2, "the PosTweener joins the parent group");
		checkNear(sprite->destinationCenter().x, 24.0f,
		          "destinationCenter follows the motion end");

		Game::elapsed = 0.06f;
		group->update();
		check(sprite->isMoving, "the motion is not done before its interval");

		Game::elapsed = 0.06f;
		group->update();
		check(!sprite->isMoving, "the motion completion clears isMoving");
		check(ch->motionCompletions == 1,
		      "the motion completion calls Char.onMotionComplete");
		check(group->get(1) == nullptr, "the completed motion was erased");
		checkNear(sprite->x, 24.0f, "the motion ended on the target point");

		// jump(): half way through, the visual is lifted by the parabola.
		Ref<MovieClip::Animation> idleAnim =
			makeAnim(1, true, {RectF(0.0f, 0.0f, 1.0f, 1.0f)});
		sprite->setIdle(idleAnim);
		int jumps = 0;
		sprite->jump(0, 1, makeRef<CountingCallback>(jumps));
		Game::elapsed = 0.05f;
		group->update();
		checkNear(sprite->y, 8.0f, "jump lifts the sprite at half progress");
		checkNear(sprite->shadowOffsetValue(), 1.85f,
		          "jump stretches the shadow while airborne");
		Game::elapsed = 0.06f;
		group->update();
		check(jumps == 1, "the jump callback runs on completion");
		checkNear(sprite->y, 10.0f, "the jump lands back on the tile");

		sprite->setMoveInterval(0.4f);
		sprite->move(0, 1);
		Game::elapsed = 0.15f;
		group->update();
		check(sprite->isMoving, "a larger move interval delays completion");
		Game::elapsed = 0.3f;
		group->update();
		check(!sprite->isMoving, "the custom interval completes at 0.4");
		sprite->setMoveInterval(CharSprite::DEFAULT_MOVE_INTERVAL);

		Dungeon::level = nullptr;
		(void)level;
	}

	// ------------------------------------------- 9: MobSprite
	{
		Ref<TestLevel> level = installLevel(11, 11);
		Ref<TestMob> mob = makeRef<TestMob>();
		mob->HT = 10;
		mob->HP = 10;

		Ref<TestMobSprite> sprite = makeRef<TestMobSprite>();
		sprite->link(*mob);

		mob->state = mob->SLEEPING;
		sprite->update();
		check(sprite->isSleeping(), "a sleeping mob makes the sprite sleep");

		mob->state = mob->HUNTING;
		sprite->update();
		check(!sprite->isSleeping(), "a hunting mob wakes the sprite");

		mob->HP = 0;
		mob->state = mob->SLEEPING;
		sprite->update();
		check(!sprite->isSleeping(), "a dead mob never counts as sleeping");

		// The death animation queues a fade that kills the sprite.
		Ref<Group> group = makeRef<Group>();
		Ref<TestMobSprite> fading = makeRef<TestMobSprite>();
		group->add(fading);
		Ref<MovieClip::Animation> dieAnim =
			makeAnim(1, false, {RectF(0.0f, 0.0f, 1.0f, 1.0f)});
		fading->setDie(dieAnim);
		fading->play(dieAnim);
		Game::elapsed = 1.5f;
		fading->update();
		check(group->length == 2, "the death fade joins the parent group");
		Game::elapsed = 3.5f;
		group->update();
		check(!fading->exists && !fading->alive,
		      "the fade kills the mob sprite");

		// fall(): spin, shrink and drop.
		Ref<Group> fallGroup = makeRef<Group>();
		Ref<TestMobSprite> falling = makeRef<TestMobSprite>();
		fallGroup->add(falling);
		falling->fall();
		check(falling->angularSpeed == 720.0f ||
		          falling->angularSpeed == -720.0f,
		      "fall() picks one of Java's two spins");
		checkNear(falling->am, 1.0f, "fall() starts fully opaque");
		checkNear(falling->origin.y, -8.0f,
		          "fall() pins the origin a tile above the feet");
		check(fallGroup->length == 2, "the fall tweener joins the group");

		Game::elapsed = 0.5f;
		fallGroup->update();
		check(falling->y > 0.0f, "fall() drops the sprite");
		checkNear(falling->am, 0.5f, "fall() fades by progress");

		Game::elapsed = 0.6f;
		fallGroup->update();
		check(!falling->exists && !falling->alive,
		      "the fall completion kills the sprite");

		Dungeon::level = nullptr;
		(void)level;
	}

	// ------------------------------------------- 10: sprite hooks
	//
	// showStatus() and bloodBurstA() read Dungeon.level and the linked char,
	// like Java (a null level or null ch is Java's NPE). Install both so the
	// real bodies run: there is no GameScene, so FloatingText's provider and
	// the emitter pool are absent and the calls stay safe no-ops.
	{
		Ref<TestLevel> level = installLevel(11, 11);
		Ref<TestChar> ch = makeRef<TestChar>();
		Ref<TestSprite> sprite = makeRef<TestSprite>();
		sprite->link(*ch);

		sprite->showStatus(CharSprite::POSITIVE, spd::String("hello"));
		sprite->showStatusWithIcon(CharSprite::NEGATIVE, spd::String("hurt"), 3);
		sprite->burst(0xFFFFFF, 5);
		sprite->bloodBurstA(PointF(0, 0), 7);
		check(static_cast<unsigned>(sprite->blood()) == 0xFFBB0000u,
		      "blood() is Java's dark red");
		check(sprite->emitter() == nullptr, "emitter() is null (unported)");
		check(sprite->centerEmitter() == nullptr, "centerEmitter() is null");
		check(sprite->bottomEmitter() == nullptr, "bottomEmitter() is null");
		sprite->showAlert();
		sprite->hideAlert();
		sprite->showInvestigate();
		sprite->hideInvestigate();
		sprite->showLost();
		sprite->hideLost();
		sprite->showSleep();
		sprite->hideSleep();
		sprite->hideEmo();
		check(true, "the sprite hooks are safe without a scene");

		// interruptMotion() with no motion is a no-op.
		sprite->interruptMotion();
		check(true, "interruptMotion() without a motion is safe");

		sprite->destroy();
		Dungeon::level = nullptr;
		(void)level;
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("char_sprite: all %d checks passed\n", g_checks);
	return 0;
}
