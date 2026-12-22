// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.Actor
// (SPN v4.0.3). See Actor.h for the process() redesign, the Char seam, the
// iteration-order divergence and the ownership contract.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"

#include <cfloat>
#include <cmath>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

// ---------------------------------------------------------------------------
// Statics (:156-163).
// ---------------------------------------------------------------------------

spd::HashSet<spd::Ref<Actor>> Actor::all_;
spd::HashSet<spd::Ref<Actor>> Actor::chars_;
Actor* Actor::current_ = nullptr;
spd::game::com::watabou::utils::SparseArray<spd::Ref<Actor>> Actor::ids_;
int32_t Actor::nextID_ = 1;
float Actor::now_ = 0.0f;

// ---------------------------------------------------------------------------
// Save keys (:124-125, :224). Private in Java; file-local here.
// ---------------------------------------------------------------------------

namespace {

const char* const TIME = "time";     // :124
const char* const ID = "id";         // :125
const char* const NEXTID = "nextid";  // :224

// ---------------------------------------------------------------------------
// Java Math.round(float) as it is used at :70/:89: `this.time =
// Math.round(this.time)` assigns the int result back to a float. Math.round
// is specified as floor(x + 0.5) followed by Java's saturating float->int
// conversion. This is composed from the two compat/java_math.h rules
// (Math::floor + Math::toInt) rather than calling java_math's Math::round,
// because that one's final int cast is plain C++ and therefore undefined
// outside int range -- and a diactivated actor's time (FLT_MAX, from
// diactivate()) is exactly in range of the < .001f rounding branch, since
// abs(FLT_MAX % 1f) == 0. Java saturates to Integer.MAX_VALUE there; this
// helper does the same.
// ---------------------------------------------------------------------------

float javaRoundToFloat(float x) {
	return static_cast<float>(spd::Math::toInt(
		std::floor(static_cast<double>(x) + 0.5)));
}

// ---------------------------------------------------------------------------
// Seam defaults (see Actor.h). Anonymous-namespace globals, Random.cpp
// style. All seam installs accept nullptr to restore the default.
// ---------------------------------------------------------------------------

bool defaultSwitchingSceneCheck() { return false; }
Actor::SwitchingSceneCheck g_switchingSceneCheck = &defaultSwitchingSceneCheck;

void defaultTargetedCellFixTime(float) {}
Actor::TargetedCellFixTimeFn g_targetedCellFixTime =
	&defaultTargetedCellFixTime;

spd::Ref<Actor> defaultHeroProvider() { return nullptr; }
Actor::HeroProvider g_heroProvider = &defaultHeroProvider;

bool defaultHeroAliveCheck() { return false; }
Actor::HeroAliveCheck g_heroAliveCheck = &defaultHeroAliveCheck;

}  // namespace

void Actor::setSwitchingSceneCheck(SwitchingSceneCheck check) {
	g_switchingSceneCheck = check ? check : &defaultSwitchingSceneCheck;
}

void Actor::setTargetedCellFixTime(TargetedCellFixTimeFn fn) {
	g_targetedCellFixTime = fn ? fn : &defaultTargetedCellFixTime;
}

void Actor::setHeroProvider(HeroProvider provider) {
	g_heroProvider = provider ? provider : &defaultHeroProvider;
}

void Actor::setHeroAliveCheck(HeroAliveCheck check) {
	g_heroAliveCheck = check ? check : &defaultHeroAliveCheck;
}

// ---------------------------------------------------------------------------
// The Char seam, defaults only. The real Char overrides all three.
// ---------------------------------------------------------------------------

Char* Actor::asChar() { return nullptr; }

int32_t Actor::charPos() const { return 0; }

std::vector<spd::Ref<Actor>> Actor::charBuffs() const {
	return std::vector<spd::Ref<Actor>>();
}

// ---------------------------------------------------------------------------
// Instance time math (:64-118).
// ---------------------------------------------------------------------------

// Java: protected void spendConstant(float time) (:65)
//
//   this.time += time;
//   float ex = Math.abs(this.time % 1f);
//   if (ex < .001f) this.time = Math.round(this.time);
//
// Java's float `%` is IEEE remainder with the dividend's sign -- the same
// operation as std::fmod, bit for bit -- and Math.abs(float) is fabs. The
// rounding branch only ever fires for a time just ABOVE a whole number
// (float error accumulates upward); a time just below one keeps its error,
// which is Java behaviour and is pinned in the tests. No fast-math: the
// additions must stay IEEE-exact.
void Actor::spendConstant(float time) {
	time_ += time;
	const float ex = spd::Math::abs(std::fmod(time_, 1.0f));
	if (ex < 0.001f) {
		time_ = javaRoundToFloat(time_);
	}
}

// Java: protected void spend(float time) (:75) -- the base implementation is
// exactly spendConstant; subclasses override to influence the amount.
void Actor::spend(float time) {
	spendConstant(time);
}

// Java: public void spendToWhole() (:79) -- `time = (float)Math.ceil(time);`
// Math.ceil is double-only in Java, so the operand is widened first and the
// result narrowed back, exactly as the Java expression reads.
void Actor::spendToWhole() {
	time_ = static_cast<float>(spd::Math::ceil(static_cast<double>(time_)));
}

// Java: protected void postpone(float time) (:83) -- pushes the time forward
// to now + time, never backward, then applies the same near-whole rounding.
void Actor::postpone(float time) {
	if (time_ < now_ + time) {
		time_ = now_ + time;
		const float ex = spd::Math::abs(std::fmod(time_, 1.0f));
		if (ex < 0.001f) {
			time_ = javaRoundToFloat(time_);
		}
	}
}

// Java: public float cooldown() (:94)
float Actor::cooldown() {
	return time_ - now_;
}

// Java: public void clearTime() (:98) -- the actor itself, then (through the
// charBuffs() hook, which is empty for non-Chars -- Java guards with
// `instanceof Char`) every buff of it.
void Actor::clearTime() {
	spendConstant(-now_);
	for (const spd::Ref<Actor>& b : charBuffs()) {
		b->spendConstant(-now_);
	}
}

// Java: public void timeToNow() (:107)
void Actor::timeToNow() {
	time_ = now_;
}

// Java: public void fixTime(float) (:112)
void Actor::fixTime(float decrement) {
	time_ -= decrement;
}

// Java: protected void diactivate() (:116) -- Float.MAX_VALUE.
void Actor::diactivate() {
	time_ = FLT_MAX;
}

// Java: protected void onAdd() / onRemove() (:120-122)
void Actor::onAdd() {}
void Actor::onRemove() {}

// ---------------------------------------------------------------------------
// ids (:127-150).
// ---------------------------------------------------------------------------

void Actor::storeInBundle(spd::Bundle& bundle) const {
	bundle.putFloat(TIME, time_);
	bundle.putInt(ID, id_);
}

void Actor::restoreFromBundle(spd::Bundle& bundle) {
	time_ = bundle.getFloat(TIME);
	const int32_t incomingID = bundle.getInt(ID);
	if (findById(incomingID) == nullptr) {
		// Java: the id is unclaimed in the CURRENT registry, so take it. The
		// actor is not REGISTERED here (registration happens at add()), so
		// two restored actors can take the same free id -- Java behaves the
		// same way, and the tests pin it.
		id_ = incomingID;
	} else {
		id_ = nextID_++;
	}
}

// Java: public int id() (:144) -- lazy allocation with post-increment, and
// note an id of exactly 0 (restored as such) re-allocates, since the guard
// is `id > 0`.
int32_t Actor::id() {
	if (id_ > 0) {
		return id_;
	} else {
		return (id_ = nextID_++);
	}
}

// ---------------------------------------------------------------------------
// next()/cancelNext()/processing()/curActorPriority() (:238-260).
// ---------------------------------------------------------------------------

// Java (:238-242)
void Actor::next() {
	if (current_ == this) {
		current_ = nullptr;
	}
}

// Java (:248-252) -- only ever *restores* a null current, never overwrites
// a live one.
void Actor::cancelNext() {
	if (current_ == nullptr) {
		current_ = this;
	}
}

// Java: public static boolean processing() (:254)
bool Actor::processing() {
	return current_ != nullptr;
}

// Java: public static int curActorPriority() (:258) -- HERO_PRIO when no
// actor is current.
int32_t Actor::curActorPriority() {
	return current_ != nullptr ? current_->actPriority() : HERO_PRIO;
}

// ---------------------------------------------------------------------------
// Static clock (:165-177).
// ---------------------------------------------------------------------------

// Java: public static float now() (:165)
float Actor::now() {
	return now_;
}

// Java: public static synchronized void clear() (:169). nextID is
// deliberately untouched, as in Java.
void Actor::clear() {
	now_ = 0.0f;
	all_.clear();
	chars_.clear();
	ids_.clear();
}

// ---------------------------------------------------------------------------
// fixTime() (:179-202).
// ---------------------------------------------------------------------------

// Java: public static synchronized void fixTime() (:179)
//
//   * only ever pulls back by WHOLE numbers, so turns stay aligned;
//   * `min = (int)min` is Java's saturating float->int narrowing (an
//     all-diactivated scheduler's min is FLT_MAX and saturates to
//     Integer.MAX_VALUE, which widens back to 2147483648.0f -- preserved);
//   * TargetedCell gets the same decrement, through the seam;
//   * Statistics.duration grows by min only when the hero seam provides a
//     hero that is still scheduled (:198-201);
//   * now comes back by min.
void Actor::fixTime() {
	if (all_.isEmpty()) return;

	float min = FLT_MAX;
	for (const spd::Ref<Actor>& a : all_) {
		if (a->time_ < min) {
			min = a->time_;
		}
	}

	// Only pull everything back by whole numbers.
	min = static_cast<float>(spd::Math::toInt(min));

	for (const spd::Ref<Actor>& a : all_) {
		a->fixTime(min);
	}
	g_targetedCellFixTime(min);

	const spd::Ref<Actor> hero = g_heroProvider();
	if (hero != nullptr && all_.contains(hero)) {
		Statistics::duration += min;
	}
	now_ -= min;
}

// ---------------------------------------------------------------------------
// init() (:204-222). Seeds the scheduler from the live game: the hero, every
// mob on the current level (then each mob's restoreEnemy(), because mobs need
// to remember their targets only after every actor is added), and every blob.
//
// A null hero still refuses loudly: Java's first line is add(Dungeon.hero),
// which NPEs on actor.id(), and a silent no-op would look like a seeded
// scheduler (pinned by tests/actors/test_actor_fatal.cpp). A null level is
// guarded -- Java would NPE in the mob loop, but there is simply nothing more
// to seed.
// ---------------------------------------------------------------------------

void Actor::init() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Actor::init(): Dungeon.hero is null");
	}
	add(std::static_pointer_cast<Actor>(Dungeon::hero));

	if (Dungeon::level != nullptr) {
		for (const spd::Ref<mobs::Mob>& mob : Dungeon::level->mobs) {
			add(mob);
		}

		// mobs need to remember their targets after every actor is added
		for (const spd::Ref<mobs::Mob>& mob : Dungeon::level->mobs) {
			mob->restoreEnemy();
		}

		for (const auto& entry : Dungeon::level->blobs) {
			add(entry.value);
		}
	}

	current_ = nullptr;
}

// ---------------------------------------------------------------------------
// nextID save/restore (:224-236).
// ---------------------------------------------------------------------------

void Actor::storeNextID(spd::Bundle& bundle) {
	bundle.putInt(NEXTID, nextID_);
}

void Actor::restoreNextID(spd::Bundle& bundle) {
	nextID_ = bundle.getInt(NEXTID);
}

// Java: public static void resetNextID() (:234) -- nextID = 1.
void Actor::resetNextID() {
	nextID_ = 1;
}

// ---------------------------------------------------------------------------
// processOne()/process() -- the single-threaded redesign of Java's
// process() (:264-346). See Actor.h for what was dropped and why.
// ---------------------------------------------------------------------------

// The pick step (:276-286). Java's condition, verbatim:
//
//   if (actor.time < earliest ||
//       actor.time == earliest &&
//       (current == null || actor.actPriority() > current.actPriority()))
//       { earliest = actor.time; current = actor; }
//
// `best` below IS Java's `current` during the scan. KNOWN DETERMINISTIC
// DIVERGENCE: the scan order is the compat HashSet's insertion order where
// Java's was identity-hash order; equal time + equal priority therefore
// resolves to the first-inserted actor here, which the tests pin (see
// Actor.h's divergence note).
spd::Ref<Actor> Actor::pickCurrent() {
	spd::Ref<Actor> best;
	float earliest = FLT_MAX;
	for (const spd::Ref<Actor>& actor : all_) {
		// some actors will always go before others if time is equal.
		if (actor->time_ < earliest ||
			(actor->time_ == earliest &&
			 (best == nullptr ||
			  actor->actPriority() > best->actPriority()))) {
			earliest = actor->time_;
			best = actor;
		}
	}
	current_ = best.get();
	return best;
}

// One iteration of Java's loop, minus the thread machinery (interrupted
// flag, sprite wait, notify/wait). `acting` pins the picked actor across
// act() with a local Ref, so an actor that removes -- or even fully
// destroys -- itself during its own act() stays alive to the end of the
// call, exactly like Java's local variable (:292).
bool Actor::processOne() {
	current_ = nullptr;
	spd::Ref<Actor> acting;
	if (!g_switchingSceneCheck()) {
		acting = pickCurrent();
	}

	if (current_ != nullptr) {
		now_ = current_->time_;

		// Java (:294-306): when it is a character's turn but its sprite is
		// still moving, the actor thread waits for the motion to complete.
		// Single-threaded, the equivalent is parking the pump for the frame:
		// leave the scheduler unparked (current_ null, so processing() is
		// false) and the next frame re-picks the actor - the same actor is
		// still earliest - until the tween completes. A sprite with no
		// parent (headless) has no tween to wait for, so it never parks.
		if (actors::Char* const ch = acting->asChar()) {
			if (ch->sprite != nullptr && ch->sprite->isMoving &&
			    ch->sprite->parent != nullptr) {
				current_ = nullptr;
				return false;
			}
		}

		const bool doNext = acting->act();
		if (doNext && !g_heroAliveCheck()) {
			// Java (:315-318): the hero is gone; stop processing and clear
			// current.
			current_ = nullptr;
			return false;
		}
		return doNext;
	}
	// Java: current == null -> doNext = false -> the loop parks in wait().
	return false;
}

// Convenience loop, faithful to Java's ordering only (see Actor.h): runs
// act after act while doNext holds, and returns to the caller where Java
// blocked the thread.
void Actor::process() {
	while (processOne()) {
	}
}

// ---------------------------------------------------------------------------
// Scheduler membership (:348-388).
// ---------------------------------------------------------------------------

// Java: public static void add(Actor) (:348)
void Actor::add(const spd::Ref<Actor>& actor) {
	add(actor, now_);
}

// Java: public static void addDelayed(Actor, float) (:352)
void Actor::addDelayed(const spd::Ref<Actor>& actor, float delay) {
	add(actor, now_ + spd::Math::max(delay, 0.0f));
}

// Java: private static synchronized void add(Actor, float) (:356)
//
// Note the ORDER: the all.contains check comes first (a double-add is a
// complete no-op -- no id allocation, no time shift, no second onAdd),
// then ids/all are updated, then the actor's EXISTING time (possibly
// restored from a bundle) is offset by the add time, then onAdd, then the
// Char branch: a char joins chars and its buffs are scheduled too.
void Actor::add(const spd::Ref<Actor>& actor, float time) {
	if (all_.contains(actor)) {
		return;
	}

	ids_.put(actor->id(), actor);

	all_.add(actor);
	actor->time_ += time;
	actor->onAdd();

	if (actor->asChar() != nullptr) {
		chars_.add(actor);
		for (const spd::Ref<Actor>& buff : actor->charBuffs()) {
			add(buff);
		}
	}
}

// Java: public static synchronized void remove(Actor) (:377). The id check
// reads the FIELD (`actor.id > 0`, :384), not id() -- an actor never asked
// for an id stays unallocated, which the port preserves.
void Actor::remove(const spd::Ref<Actor>& actor) {
	if (actor != nullptr) {
		all_.remove(actor);
		chars_.remove(actor);
		actor->onRemove();

		if (actor->id_ > 0) {
			ids_.remove(actor->id_);
		}
	}
}

// ---------------------------------------------------------------------------
// delayChar (:392-397) -- via spendConstant, so the same near-whole
// rounding applies to the char and every buff.
// ---------------------------------------------------------------------------

void Actor::delayChar(const spd::Ref<Actor>& ch, float time) {
	ch->spendConstant(time);
	for (const spd::Ref<Actor>& b : ch->charBuffs()) {
		b->spendConstant(time);
	}
}

// ---------------------------------------------------------------------------
// Queries (:399-416).
// ---------------------------------------------------------------------------

// Java: public static synchronized Char findChar(int) (:399). Scan order is
// insertion order here (identity-hash order in Java) -- only observable if
// two chars share a tile, which the game never produces; see Actor.h.
Char* Actor::findChar(int32_t pos) {
	for (const spd::Ref<Actor>& ch : chars_) {
		if (ch->charPos() == pos) {
			return ch->asChar();
		}
	}
	return nullptr;
}

// Java: public static synchronized Actor findById(int) (:407)
spd::Ref<Actor> Actor::findById(int32_t id) {
	return ids_.get(id);
}

// Java: public static synchronized HashSet<Actor> all() (:411) -- a copy.
spd::HashSet<spd::Ref<Actor>> Actor::all() {
	return all_;
}

// Java: public static synchronized HashSet<Char> chars() (:415) -- a copy.
spd::HashSet<spd::Ref<Actor>> Actor::chars() {
	return chars_;
}

}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
