// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.Actor
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.java
//
// WHAT THIS IS: the turn scheduler. One float clock (`now`), every actor
// holds its own `time`, and the next actor to act is the one with the
// smallest time (ties broken by higher actPriority). All of that math is
// preserved bit-exactly; see Actor.cpp for the rounding rules.
//
// BEHAVIORAL REDESIGN -- process() (documented divergence, per the M1 brief):
//
//   Java runs process() (:264-346) on a dedicated thread: it picks an actor,
//   sets now = actor.time, waits on the Char's SPRITE to stop moving
//   (synchronized(sprite) + wait(), :294-306), calls act(), and when act
//   returns false it notify()s the game thread and park()s itself in wait()
//   until the scene nudges it again. The loop is killed by the public
//   keepActorThreadAlive flag (:262), which GameScene clears on destroy.
//
//   This port is single-threaded by design (same decision as Random.cpp),
//   so the thread protocol is replaced by ONE STEP PER CALL:
//
//     processOne() -- one iteration of Java's loop, minus the thread
//         machinery: pick the current actor by time/priority, set
//         now = current.time, run act(), and return Java's `doNext`
//         (true = "keep processing", false = "pause, the Java loop would
//         now be parked in wait()"). The sprite wait is dropped: with no
//         second thread there is nobody to wait for, and the visual delay
//         it produced becomes the caller's problem (the scene port).
//
//     process() -- the convenience loop, `while (processOne()) {}`, which
//         is faithful to Java's *ordering* (act after act, earliest first)
//         but returns to its caller where Java blocked the thread. With
//         the default hero seam it performs at most one act per call
//         (Java with Dungeon.hero == null does the same, :315); wire
//         setHeroAliveCheck() for the "hero is alive, keep the turn going"
//         behaviour the real game has.
//
//   Not ported at all: keepActorThreadAlive (no thread to keep alive) and the
//   `interrupted` handling. The sprite wait (:294-306) becomes a park: when
//   the picked actor is a Char whose sprite is mid-motion, processOne()
//   returns false for the frame instead of blocking a thread.
//
// KNOWN DETERMINISTIC DIVERGENCE -- iteration order (same class of hazard
// Random.h documents for HashMap key order):
//
//   Java iterates `all` (a java.util.HashSet, :156) in identity-hash order.
//   The compat HashSet (java_map.h) iterates in INSERTION order. The pick
//   loop below (:276-286 in Java) consults `current` while scanning, so when
//   two actors have EQUAL time and EQUAL actPriority the winner depends on
//   the scan order: Java's is unstable across JVM runs, the port's is
//   deterministic (first inserted wins). Java's behaviour was never
//   reproducible in the first place; the port pins the deterministic order
//   and test_actor.cpp asserts it. findChar() has the same property for two
//   chars on one tile, which the game never produces.
//
// SEAMS for unported dependencies. All are pluggable function pointers,
// installed via set*() in the Random::setErrorHandler style; passing
// nullptr restores the default. Defaults keep the class testable with no
// game state wired:
//
//   * Char -- only forward-declared below. Java's `x instanceof Char` and
//     the three Char-state reads Actor makes (pos, buffs) become virtual
//     hooks: asChar() (the instanceof), charPos() (Char.pos, Char.java:63)
//     and charBuffs() (Char.buffs(), Char.java:280, which returns a fresh
//     collection -- the hook returns by value for the same reason). The
//     real Char class overrides all three; defaults reproduce the
//     non-Char path exactly (no tile, no buffs, instanceof false). No
//     RTTI anywhere: virtual dispatch replaces dynamic_cast.
//
//   * Game.switchingScene() (noosa Game.java; a `requestedReset` flag) --
//     setSwitchingSceneCheck(), default false ("not switching").
//
//   * TargetedCell.fixTime(float) (effects/TargetedCell.java:148) --
//     setTargetedCellFixTime(), default a no-op. The Java static shifts
//     every targeted-cell visual's time by the same decrement the actors
//     got; effects are not ported.
//
//   * Dungeon.hero -- TWO seams, because Actor reads it twice for
//     different things:
//       - setHeroProvider() -- a Ref<Actor> for the hero, used by the
//         static fixTime() to decide whether Statistics.duration grows
//         (:198-201). Default: no hero.
//       - setHeroAliveCheck() -- `Dungeon.hero != null &&
//         Dungeon.hero.isAlive()`, the keep-processing condition of the
//         loop (:315). Default: false, i.e. Java's hero == null.
//
//   * Dungeon.level.mobs / .blobs / Mob.restoreEnemy -- init() (:204).
//     No seam is needed any more: Dungeon, Level, Mob and Blob are ported, so
//     init() reads the live Dungeon statics directly (guarding the headless
//     no-hero/no-level state instead of Java's NPE).
//
// OWNERSHIP: Java's scheduler holds GC references. The port's all/chars/ids
// hold spd::Ref<Actor> (shared_ptr, per compat.h: actors are Ref-owned),
// so an actor inside the scheduler is exactly as alive as it was in Java.
// `current_` is a non-owning pointer plus the pin processOne() holds
// (a local Ref) while act() runs: an actor that removes -- even destroys --
// itself during its own act() is kept alive through the call, like Java's
// local `acting` variable (:292). Destroying a *current* actor outside its
// own act() would require dropping every Ref including the scheduler's,
// i.e. remove() plus a level teardown -- and level teardown clears the
// scheduler first.
#pragma once

#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_map.h"
#include "game/com/watabou/utils/SparseArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

// Task-required forward declaration: Char is ported in a later batch. The
// asChar() hook below returns it; tests and the future Char port complete
// this declaration in their own translation units.
class Char;

class Actor : public spd::Bundlable {
public:
	// Java: public static final float TICK = 1f; (:39)
	static constexpr float TICK = 1.0f;

	// Java: protected static final int ... (:48-53). Made public here: they
	// are compile-time constants, and scheduler tests and subclass code
	// outside this namespace need the ladder. No state, no risk.
	//
	// default priority values for general actor categories; some specific
	// actors pick more specific values (e.g. a buff acting before all
	// normal buffs might have BUFF_PRIO + 1).
	static constexpr int32_t VFX_PRIO = 100;    // visual effects take priority
	static constexpr int32_t HERO_PRIO = 0;     // positive is before hero, negative after
	static constexpr int32_t BLOB_PRIO = -10;   // blobs act after hero, before mobs
	static constexpr int32_t MOB_PRIO = -20;    // mobs act between buffs and blobs
	static constexpr int32_t BUFF_PRIO = -30;   // buffs act last in a turn
	static constexpr int32_t DEFAULT = -100;   // if no priority is given, act after all else

	Actor() = default;
	virtual ~Actor() = default;

	// -----------------------------------------------------------------
	// SEAM: Char. See the header comment; the real Char overrides all
	// three. asChar() is the task-required instanceof hook.
	// -----------------------------------------------------------------

	// Java: `x instanceof Char` / `if (this instanceof Char)`. Char's port
	// overrides this to return `this`; the default is "not a Char".
	virtual Char* asChar();

	// Java: `((Char) x).pos` (Char.java:63, `public int pos = 0`). Only
	// members of chars() are ever asked (they all claimed asChar() != null),
	// so the default 0 is never consulted in Java-legal flows; the real
	// Char returns its pos field (whose Java default is also 0).
	virtual int32_t charPos() const;

	// Java: `((Char) x).buffs()` (Char.java:280), which builds and returns
	// a fresh LinkedHashSet. The hook returns the buffs as Actors, which is
	// the only type the scheduler can use (Buff extends Actor in Java);
	// the real Char returns its own buffs upcast.
	virtual std::vector<spd::Ref<Actor>> charBuffs() const;

	// Java: public int actPriority() { return actPriority; } (:58). Virtual
	// because Java subclasses override it (buffs.Paralysis$ParalysisResist
	// derives its priority from its target's); the scheduler calls it through
	// Actor*, so a non-virtual declaration would silently ignore the
	// override.
	virtual int32_t actPriority() const { return actPriority_; }

	// -----------------------------------------------------------------
	// Instance time math (:64-118). All of it is bit-exact; the bodies in
	// Actor.cpp document the rounding rules. Java access levels are kept
	// (spend/spendConstant/postpone/diactivate are protected), so tests
	// expose them with `using` declarations on local subclasses, the same
	// way Java tests would need reflection.
	// -----------------------------------------------------------------

	// Java: public void spendToWhole() (:79)
	void spendToWhole();

	// Java: public float cooldown() (:94)
	float cooldown();

	// Java: public void clearTime() (:98) -- shifts this actor and (for a
	// Char) every buff of it back by now, through the charBuffs() hook.
	void clearTime();

	// Java: public void timeToNow() (:107)
	void timeToNow();

	// Java: public void fixTime(float) (:112) -- used by the static fixTime()
	// when now is pulled back. NOTE: overloaded with the static fixTime()
	// below, exactly like Java.
	void fixTime(float decrement);

	// Java: public int id() (:144) -- lazily allocates from nextID.
	int32_t id();

	// Java: /*protected*/ public void next() (:238)
	void next();

	// Java: public void cancelNext() (:248) -- used to cancel a prior next()
	// so acting does not progress while something else happens.
	void cancelNext();

	// -----------------------------------------------------------------
	// Bundlable (:127-142).
	// -----------------------------------------------------------------

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;
	// javaClassName() stays PURE: -fno-rtti means no typeid, and a default
	// returning Actor's own name would silently store the WRONG class name
	// into saves for any subclass that forgot to override it. Every
	// concrete actor must spell its exact Java name.

	// -----------------------------------------------------------------
	// Static members (:152-165, 169-257, 348-416).
	// -----------------------------------------------------------------

	// Java: public static float now() (:165)
	static float now();

	// Java: public static synchronized void clear() (:169) -- clears now,
	// all, chars and ids. Does NOT touch nextID (Java doesn't either; only
	// restoreNextID/resetNextID do). Pinned by the tests.
	static void clear();

	// Java: public static synchronized void fixTime() (:179) -- pulls every
	// actor back by a whole-number amount so turns align, hands the same
	// decrement to the TargetedCellFixTime seam, grows Statistics.duration
	// when the hero seam says the hero is scheduled, and pulls now back.
	static void fixTime();

	// Java: public static void init() (:204). Seeds the scheduler from
	// Dungeon.hero, Dungeon.level.mobs (each followed by Mob.restoreEnemy())
	// and Dungeon.level.blobs, then clears `current`. A null Dungeon.hero
	// still refuses loudly (Java NPEs on add(null)); a null level is skipped.
	static void init();

	// Java: storeNextID/restoreNextID/resetNextID (:226-236)
	static void storeNextID(spd::Bundle& bundle);
	static void restoreNextID(spd::Bundle& bundle);
	static void resetNextID();

	// Java: public static boolean processing() (:254)
	static bool processing();

	// Java: public static int curActorPriority() (:258) -- HERO_PRIO when
	// nothing is current.
	static int32_t curActorPriority();

	// BEHAVIORAL REDESIGN (see the header comment): one step of Java's
	// process() loop, single-threaded. Returns Java's doNext.
	static bool processOne();

	// Convenience loop over processOne(); see the header comment for what it
	// does and does not reproduce.
	static void process();

	// Java: public static void add(Actor) (:348) -- at now.
	static void add(const spd::Ref<Actor>& actor);

	// Java: public static void addDelayed(Actor, float) (:352) -- at
	// now + max(delay, 0).
	static void addDelayed(const spd::Ref<Actor>& actor, float delay);

	// Java: public static synchronized void remove(Actor) (:377) -- a null
	// (empty) Ref is a no-op, exactly like Java's null check.
	static void remove(const spd::Ref<Actor>& actor);

	// Java: public static void delayChar(Char, float) (:392). Char is only
	// forward-declared here, so the parameter is the actor reference -- pass
	// the Char. The body is unchanged: the char and every buff of it spend
	// exactly `time` (Java's comment calls this USE CAREFULLY, and it is:
	// delayChar never checks the actor is a Char, because it cannot).
	static void delayChar(const spd::Ref<Actor>& ch, float time);

	// Java: public static synchronized Char findChar(int) (:399). Returns a
	// non-owning Char* -- valid while the actor stays in the scheduler
	// (whose chars set holds a Ref; Java's GC made the same guarantee
	// through `chars`). Null when nobody occupies the tile.
	static Char* findChar(int32_t pos);

	// Java: public static synchronized Actor findById(int) (:407). Returns
	// a Ref (Java's nullable Actor): an empty Ref is Java's null.
	static spd::Ref<Actor> findById(int32_t id);

	// Java: public static synchronized HashSet<Actor> all() (:411) -- a copy.
	// The element type is Ref<Actor> here; Java's was Actor, same objects.
	static spd::HashSet<spd::Ref<Actor>> all();

	// Java: public static synchronized HashSet<Char> chars() (:415) -- a
	// copy. Every member reported asChar() != null when added; the element
	// type is Ref<Actor> because Char is only forward-declared.
	static spd::HashSet<spd::Ref<Actor>> chars();

	// -----------------------------------------------------------------
	// SEAM: Game.switchingScene(). Default: false (not switching).
	// -----------------------------------------------------------------
	typedef bool (*SwitchingSceneCheck)();
	static void setSwitchingSceneCheck(SwitchingSceneCheck check);

	// -----------------------------------------------------------------
	// SEAM: TargetedCell.fixTime(float). Default: no-op.
	// -----------------------------------------------------------------
	typedef void (*TargetedCellFixTimeFn)(float min);
	static void setTargetedCellFixTime(TargetedCellFixTimeFn fn);

	// -----------------------------------------------------------------
	// SEAM: Dungeon.hero -- the provider for fixTime()'s duration
	// accounting. Default: no hero (Java: Dungeon.hero == null).
	// -----------------------------------------------------------------
	typedef spd::Ref<Actor> (*HeroProvider)();
	static void setHeroProvider(HeroProvider provider);

	// -----------------------------------------------------------------
	// SEAM: Dungeon.hero != null && Dungeon.hero.isAlive() -- the
	// keep-processing condition. Default: false (Java: hero null/dead, the
	// loop pauses after the current act).
	// -----------------------------------------------------------------
	typedef bool (*HeroAliveCheck)();
	static void setHeroAliveCheck(HeroAliveCheck check);

protected:
	// Java: protected abstract boolean act() (:62)
	virtual bool act() = 0;

	// Java: protected void spendConstant(float) (:65) -- spends exactly the
	// given time; near-whole results are rounded to whole (see Actor.cpp).
	void spendConstant(float time);

	// Java: protected void spend(float) (:75) -- spends time, amount can be
	// influenced (subclasses override; the base is spendConstant).
	void spend(float time);

	// Java: protected void postpone(float) (:83) -- only ever pushes the
	// actor's time FORWARD, to now + time.
	void postpone(float time);

	// Java: protected void diactivate() (:116) -- parks the actor at
	// Float.MAX_VALUE.
	void diactivate();

	// Java: protected void onAdd() / onRemove() (:120-122)
	virtual void onAdd();
	virtual void onRemove();

	// Java: protected int actPriority = DEFAULT (:56). Renamed with the
	// trailing underscore because Java also has a method named
	// actPriority() (:58) and C++ cannot have both spellings; the METHOD
	// keeps the Java name (it is the one other classes call), the field
	// gets the suffix. Subclasses assign it in constructors exactly like
	// Java's `actPriority = MOB_PRIO;`.
	int32_t actPriority_ = DEFAULT;

private:
	// Java: private float time (:41) / private int id = 0 (:43) -- renamed
	// for the same reason (Java has id() and reads `time` in saves; the
	// private spelling is unobservable outside this class).
	float time_ = 0.0f;
	int32_t id_ = 0;

	// Java: private static void add(Actor, float) (:356)
	static void add(const spd::Ref<Actor>& actor, float time);

	// The pick step of Java's process() loop (:276-286), factored out of
	// processOne(). Sets current_ and returns the picked actor's Ref so
	// processOne can pin it across act().
	static spd::Ref<Actor> pickCurrent();

	// Java: private static HashSet<Actor> all / HashSet<Char> chars (:156)
	// / volatile Actor current (:158) / SparseArray<Actor> ids (:160) /
	// int nextID = 1 (:161) / float now (:163). chars is stored as
	// Ref<Actor> (Char is incomplete here; every member claimed
	// asChar() != null on the way in). current_ is non-owning, see the
	// ownership note in the header comment.
	static spd::HashSet<spd::Ref<Actor>> all_;
	static spd::HashSet<spd::Ref<Actor>> chars_;
	static Actor* current_;
	static spd::game::com::watabou::utils::SparseArray<spd::Ref<Actor>> ids_;
	static int32_t nextID_;
	static float now_;
};

}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
