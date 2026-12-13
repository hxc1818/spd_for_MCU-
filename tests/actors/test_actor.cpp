// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.Actor.
//
// WHAT THIS PINS, and why each section would fail if someone "improved" the
// port:
//
//  1. Bit-exact float time math. Every pinned value was produced by an
//     IEEE-754 oracle (Python struct/fmod over the exact Java expressions),
//     so the C++ must match Java BIT for BIT, not approximately: the
//     near-whole rounding branch (floor(x+0.5), positives AND negatives), the
//     boundary case (0.001f itself is NOT < 0.001f and stays), the
//     just-BELOW-a-whole time that Java deliberately leaves alone, the
//     double-widening ceil() of spendToWhole, and the FLT_MAX saturation a
//     diactivated scheduler feeds fixTime() ((int)Float.MAX_VALUE).
//  2. Scheduler selection: strictly smaller time wins regardless of
//     priority; equal time resolves by priority; equal time AND priority
//     resolves by insertion order -- THE DOCUMENTED DIVERGENCE (Actor.h).
//     Java's identity-hash scan order was never reproducible; the port pins
//     the deterministic insertion order, the same policy Random.h applies
//     to HashMap key order.
//  3. add/addDelayed/remove: the double-add no-op (no second onAdd, no id
//     allocation, no second time shift), addDelayed's max(delay, 0), the
//     re-add-after-remove re-offset (Java never resets time on remove), the
//     retained id on re-add, and remove reading the id FIELD (a never-id'd
//     actor never touches ids) while still calling onRemove.
//  4. The Char seam: the REAL actors.Char port (headless core) provides
//     asChar()/charPos()/charBuffs(); a test-local SeamChar subclass
//     completes the two pure methods (act(), javaClassName()) and
//     exercises the documented hook contract end to end (chars
//     membership, buff scheduling at add, findChar, clearTime,
//     delayChar), plus the asChar() default for plain actors. Buffs are
//     a test-local TestBuff subclass of the real actors.buffs.Buff,
//     because Char's buff set holds Buffs now. No RTTI anywhere:
//     everything goes through the hooks.
//  5. ID lifecycle: lazy allocation, clear() NOT resetting nextID (Java
//     quirk), restore's free-id takeover (two restored actors may claim the
//     same free id; registration only happens at add), collision fallback to
//     nextID++, a restored id of 0 reallocating, and
//     storeNextID/restoreNextID/resetNextID.
//  6. next()/cancelNext()/processing()/curActorPriority(), including Java's
//     parked-current quirk: a plain act()==false leaves current set
//     (Java :324 only nulls it in the hero-gone branch).
//  7. processOne()/process(), the single-threaded redesign (Actor.h), with
//     the four seams: switchingScene blocks picking, the DEFAULT hero seam
//     pauses after one act (Java with hero == null does the same, :315), a
//     wired hero seam keeps the turn going, and an actor that removes --
//     even fully destroys -- itself inside act() stays pinned through the
//     call (the port's stand-in for Java's local `acting` variable, :292).
//  8. Static fixTime(): whole-number-only pullback, the TargetedCell seam
//     receiving the same decrement, Statistics.duration growth gated on the
//     hero seam, and the all-diactivated saturation edge.
//  9. Bundle round-trip: direct store/restore, and through the class
//     registry via a registered fixture, exactly like the save layer does.
// 10. delayChar(), including the documented USE CAREFULLY hazard: it never
//     checks its argument is a Char, because Java cannot either.
//
// The fatal stubs (Actor::init, Statistics::preview) are subprocess tests in
// test_actor_fatal.cpp / test_statistics_fatal.cpp; throwJavaException
// aborts, so they cannot run in here.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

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

// Float comparisons are on RAW BITS. A decimal compare would pass with a
// value one ulp off, which is exactly the bug class the rounding rules
// exist to prevent.
int32_t bits(float f) {
    int32_t b;
    std::memcpy(&b, &f, sizeof(b));
    return b;
}

void checkBits(float got, int32_t want, const char* what) {
    ++g_checks;
    if (bits(got) != want) {
        std::fprintf(stderr, "FAIL: %s (got %#010x, want %#010x)\n", what,
                     static_cast<unsigned>(bits(got)),
                     static_cast<unsigned>(want));
        ++g_failures;
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// Test actors, inside the real actors namespace.
//
// TestActor is the plain-Actor case and exposes the protected time math with
// `using` declarations -- the C++ spelling of the reflection a Java test
// would need to call a protected method.
//
// SeamChar and TestBuff subclass the REAL Char and Buff ports (their
// headless cores landed with the buff/char batch): the seam contract that
// the pre-Char test enforced with a hand-rolled local Char class is now
// the port's own behaviour, and these two only fill in the two pure
// methods (act, javaClassName) plus the test counters. They keep the
// `using` spellings for the protected time math for the same reason
// TestActor does. Test-local class names (SeamChar/TestBuff/...) never
// match a production class name, so no test can collide with the game's
// own symbols.
// ---------------------------------------------------------------------------

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

class TestActor : public Actor {
public:
    bool actReturn = true;
    int acts = 0;
    int onAdds = 0;
    int onRemoves = 0;

    bool act() override {
        ++acts;
        return actReturn;
    }
    void onAdd() override { ++onAdds; }
    void onRemove() override { ++onRemoves; }
    const char* javaClassName() const override {
        return "com.testactor.TestActor";
    }

    using Actor::spendConstant;
    using Actor::spend;
    using Actor::postpone;
    using Actor::diactivate;
};

// The Java subclass idiom: `actPriority = MOB_PRIO;` in a constructor.
class TestMob : public TestActor {
public:
    TestMob() { actPriority_ = MOB_PRIO; }
};

class TestBlob : public TestActor {
public:
    TestBlob() { actPriority_ = BLOB_PRIO; }
};

class TestVfx : public TestActor {
public:
    TestVfx() { actPriority_ = VFX_PRIO; }
};

// A turn-taking actor for the process() sequencing test: spends exactly 1
// per act, stops after `limit` acts (returns false on the limit-th call).
class TurnActor : public TestActor {
public:
    explicit TurnActor(int32_t prio) { actPriority_ = prio; }
    int limit = 3;
    bool act() override {
        ++acts;
        spend(1.0f);
        return acts < limit;
    }
};

// How the tests set Actor::now(): the only way the game ever does, by
// scheduling a do-nothing actor at the target time and letting one step of
// the loop pick it. There is no setter to test through, by design.
class ClockActor : public TestActor {
public:
    bool act() override { return false; }
};

// The real Char port's minimal concrete subclass. Char.h keeps act() and
// javaClassName() pure on purpose (every Java subclass spells its own), so
// the test fills them in; everything else -- asChar/charPos/charBuffs and
// the whole membership/death surface -- is the port's own code under test.
class SeamChar : public Char {
public:
    int acts = 0;

    bool act() override {
        ++acts;
        return false;
    }
    const char* javaClassName() const override {
        return "com.testactor.SeamChar";
    }

    // The protected time-math exposure, same trick as TestActor. Char's
    // own spendConstant/spend are SHADOWS of Actor's (the frozen Actor.h
    // declares them non-virtual); the using-declaration here publishes
    // the SHADOW, so the gates Char adds are the ones the tests run.
    using Char::spendConstant;
    using Char::spend;
};

// A concrete Buff for the char's set: counts its hooks the way the seam
// tests need, exposes Actor's protected spendConstant for the time-math
// section (Buff does not shadow it -- only Char does).
class TestBuff : public buffs::Buff {
public:
    int acts = 0;
    int onAdds = 0;
    int onRemoves = 0;

    bool act() override {
        ++acts;
        return false;
    }
    void onAdd() override { ++onAdds; }
    void onRemove() override { ++onRemoves; }
    const char* javaClassName() const override {
        return "com.testactor.TestBuff";
    }

    using Actor::spendConstant;
};

// Registered fixture so the Bundle round-trip goes through newInstance()
// exactly like a real save would.
class SaveActor : public Actor {
public:
    bool act() override { return false; }
    const char* javaClassName() const override {
        return "com.testactor.SaveActor";
    }
};

// Removes AND destroys itself during its own act(). This is the ownership
// pin: processOne() must keep the actor alive through the call (the local
// Ref stand-in for Java's `acting` variable, Actor.java:292), and the
// hero-gone branch must have cleared current_ before the last Ref dropped,
// or current_ would dangle.
class SelfDestructActor : public TestActor {
public:
    std::weak_ptr<Actor> self_;
    ~SelfDestructActor() { ++g_destroyed; }
    bool act() override {
        Actor::remove(self_.lock());
        return true;  // must be true: only then does processOne clear current_
    }
    const char* javaClassName() const override {
        return "com.testactor.SelfDestruct";
    }

    static int g_destroyed;
};

int SelfDestructActor::g_destroyed = 0;

namespace {
const bool kSaveActorRegistered =
    SPD_REGISTER_CLASS("com.testactor.SaveActor", SaveActor);
}  // namespace

}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

namespace actors = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    actors;
using actors::Actor;
using actors::ClockActor;
using actors::SaveActor;
using actors::SeamChar;
using actors::SelfDestructActor;
using actors::TestActor;
using actors::TestBlob;
using actors::TestBuff;
using actors::TestMob;
using actors::TestVfx;
using actors::TurnActor;

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
using spdn::Statistics;

// -- seam plumbing: plain functions, because the seam types are plain
// function pointers and capturing lambdas do not convert --------------------

float g_targetedCellMin = -1.0f;
void recordTargetedCellFixTime(float min) { g_targetedCellMin = min; }

spd::Ref<Actor> g_heroActor;
spd::Ref<Actor> provideHeroActor() { return g_heroActor; }

bool heroAliveYes() { return true; }
bool switchingSceneYes() { return true; }

// Reset the scheduler AND the clock, then set now() = t by running one step
// on a throwaway actor scheduled at t. Leaves: now == t, all/chars/ids
// empty, current == null. nextID drifts by exactly one allocation, so tests
// that care call Actor::resetNextID() afterwards.
void setNow(float t) {
    Actor::clear();
    auto clock = std::make_shared<ClockActor>();
    Actor::addDelayed(clock, t);
    Actor::processOne();  // now == t, parked on the clock
    clock->next();        // unpark while the clock still exists
    Actor::remove(clock);
}

}  // namespace

int main() {
    // ------------------------------------------------------------------
    // 1. The Java constants, exactly as declared.
    // ------------------------------------------------------------------
    check(Actor::TICK == 1.0f, "TICK == 1f (Actor.java:39)");
    check(Actor::VFX_PRIO == 100, "VFX_PRIO == 100 (:48)");
    check(Actor::HERO_PRIO == 0, "HERO_PRIO == 0 (:49)");
    check(Actor::BLOB_PRIO == -10, "BLOB_PRIO == -10 (:50)");
    check(Actor::MOB_PRIO == -20, "MOB_PRIO == -20 (:51)");
    check(Actor::BUFF_PRIO == -30, "BUFF_PRIO == -30 (:52)");
    check(Actor::DEFAULT == -100, "DEFAULT == -100 (:53)");

    // ------------------------------------------------------------------
    // 2a. Bit-exact instance time math at now == 0 (a fresh clear), where
    //     cooldown() IS the actor's time. Stack actors: none of this needs
    //     scheduler membership, the math reads only the static clock.
    // ------------------------------------------------------------------
    Actor::clear();
    {
        // ten spends of 0.1f: the raw float sum is 1.0000001192092896
        // (0x3f800001), and the < .001f branch rounds it back to exactly 1.
        // This is THE float-error-repair the branch exists for.
        TestActor t;
        for (int i = 0; i < 10; i++) t.spend(0.1f);
        checkBits(t.cooldown(), 0x3f800000,
                  "10x spend(0.1f) rounds to exactly 1.0f");
    }
    {
        // three spends of 1/3f sum to exactly 1.0f with no error at all.
        TestActor t;
        for (int i = 0; i < 3; i++) t.spend(1.0f / 3.0f);
        checkBits(t.cooldown(), 0x3f800000, "3x spend(1/3f) is exactly 1.0f");
    }
    {
        // just ABOVE a whole: 2.000000238418579 rounds down to 2.
        TestActor t;
        t.spendConstant(2.000000238418579f);
        checkBits(t.cooldown(), 0x40000000,
                  "spendConstant(2.0000002384) rounds to 2.0f");
    }
    {
        // the negative branch: floor(-2.0000002384 + 0.5) = -2. Java's
        // Math.round is floor(x+0.5), NOT round-half-away-from-zero.
        TestActor t;
        t.spendConstant(-2.000000238418579f);
        checkBits(t.cooldown(), 0xc0000000,
                  "spendConstant(-2.0000002384) rounds to -2.0f");
    }
    {
        // a tiny negative spend on a fresh actor snaps to exactly 0.
        TestActor t;
        t.spendConstant(-1e-7f);
        checkBits(t.cooldown(), 0x00000000,
                  "spendConstant(-1e-7f) rounds to 0.0f");
    }
    {
        // the boundary itself: 0.001f is NOT < 0.001f, so it is kept.
        TestActor t;
        t.spendConstant(0.001f);
        checkBits(t.cooldown(), 0x3a83126f,
                  "exactly 0.001f stays unrounded (the guard is <)");
    }
    {
        // a plain fractional time is untouched.
        TestActor t;
        t.spendConstant(2.5f);
        checkBits(t.cooldown(), 0x40200000, "spendConstant(2.5f) stays 2.5f");
    }
    {
        // JUST BELOW a whole: 1.0f - 1e-7f = 0.9999998807907104, and the
        // branch never fires because abs(time % 1f) ~ 1. Java keeps the
        // error; the port keeps it too.
        TestActor t;
        t.spendConstant(1.0f);
        t.spendConstant(-1e-7f);
        checkBits(t.cooldown(), 0x3f7ffffe,
                  "a time just below a whole keeps its error (Java does not "
                  "repair downward drift)");
    }
    {
        // spendToWhole widens to double for Math.ceil, then narrows back.
        TestActor t;
        t.spendConstant(2.5f);
        t.spendToWhole();
        checkBits(t.cooldown(), 0x40400000, "spendToWhole(2.5f) -> 3.0f");
        TestActor n;
        n.spendConstant(-2.5f);
        n.spendToWhole();
        checkBits(n.cooldown(), 0xc0000000, "spendToWhole(-2.5f) -> -2.0f");
    }

    // ------------------------------------------------------------------
    // 2b. Time math that reads the clock: now == 5.
    // ------------------------------------------------------------------
    setNow(5.0f);
    checkBits(Actor::now(), 0x40a00000, "setNow leaves now() == 5.0f");
    {
        // postpone pushes forward to now + time, then applies the same
        // near-whole rounding: 5 + 2.0000002384 -> 7.0f exactly.
        TestActor t;
        t.postpone(2.000000238418579f);
        checkBits(t.cooldown(), 0x40000000,
                  "postpone(2.0000002384) at now 5 -> time 7.0f, cooldown 2");
    }
    {
        // a fractional postpone result is kept as-is.
        TestActor t;
        t.postpone(0.1f);
        checkBits(t.cooldown(), 0x3dccccc0,
                  "postpone(0.1f) at now 5 keeps 5.1f, cooldown "
                  "0.09999990463256836f");
    }
    {
        // forward-only: the actor is already past now + time, no change.
        TestActor t;
        t.spendConstant(6.0f);
        t.postpone(0.1f);  // 6.0 >= 5.1: does nothing
        checkBits(t.cooldown(), 0x3f800000,
                  "postpone never pulls an actor backward");
    }
    {
        // clearTime pulls the char AND every buff back by now. The char
        // must be Ref-owned now (the real Char::add consults
        // Actor::chars().contains(selfRefAsActor()) exactly like Java's
        // chars().contains(this)); a stack instance is outside the port's
        // ownership contract and would be refused loudly.
        auto ch = std::make_shared<SeamChar>();
        ch->spendConstant(5.0f);
        auto buff = std::make_shared<TestBuff>();
        buff->spendConstant(3.0f);
        ch->add(buff);
        ch->clearTime();
        checkBits(ch->cooldown(), 0xc0a00000,
                  "clearTime spends -now: the char's time is 0, cooldown "
                  "0 - 5 = -5.0f");
        checkBits(buff->cooldown(), 0xc0e00000,
                  "clearTime spends -now on every buff: 3 - 5 = -2, cooldown "
                  "-7.0f");
    }
    {
        // timeToNow and the instance fixTime/decrement.
        TestActor t;
        t.spendConstant(7.5f);
        t.timeToNow();
        checkBits(t.cooldown(), 0x00000000, "timeToNow() == now");
        TestActor u;
        u.spendConstant(7.5f);
        u.fixTime(2.0f);
        checkBits(u.cooldown(), 0x3f000000,
                  "instance fixTime(2.0f): 7.5 - 2 -> cooldown 0.5f");
    }
    {
        // diactivate parks at Float.MAX_VALUE; the subtraction in cooldown
        // does not move it (the ulp there is ~2^104).
        TestActor t;
        t.diactivate();
        checkBits(t.cooldown(), 0x7f7fffff,
                  "diactivate() parks at FLT_MAX (Float.MAX_VALUE, :117)");
    }

    // ------------------------------------------------------------------
    // 3. Selection: who acts next. With the default hero seam every step is
    //    exactly one act, which makes `acts` the perfect "who was picked"
    //    observable.
    // ------------------------------------------------------------------
    Actor::clear();
    {
        // strictly smaller time wins even against the highest priority.
        Actor::clear();
        auto late = std::make_shared<TestVfx>();    // VFX_PRIO, time 2.0
        auto early = std::make_shared<TestActor>();  // DEFAULT, time 1.0
        Actor::addDelayed(late, 2.0f);
        Actor::addDelayed(early, 1.0f);
        Actor::processOne();
        check(early->acts == 1 && late->acts == 0,
              "strictly smaller time beats any priority (Java :279)");
    }
    {
        // equal time: higher actPriority acts first (BLOB_PRIO > MOB_PRIO).
        Actor::clear();
        auto mob = std::make_shared<TestMob>();
        auto blob = std::make_shared<TestBlob>();
        Actor::add(mob);  // both at now (0), insertion order mob first
        Actor::add(blob);
        Actor::processOne();
        check(blob->acts == 1 && mob->acts == 0,
              "equal time: higher actPriority acts first (:280)");
    }
    {
        // equal time AND priority: THE documented divergence. Java scanned
        // in identity-hash order (never reproducible across JVM runs); the
        // compat HashSet scans in insertion order, so the first inserted
        // wins and the port is deterministic. Pinned here like Random.h
        // pins its map-order divergence.
        Actor::clear();
        auto first = std::make_shared<TestActor>();
        auto second = std::make_shared<TestActor>();
        Actor::add(first);
        Actor::add(second);
        Actor::processOne();
        check(first->acts == 1 && second->acts == 0,
              "equal time AND priority: first-inserted wins (documented "
              "insertion-order divergence, see Actor.h)");
    }
    {
        // an empty scheduler: nothing picked, nothing processing.
        Actor::clear();
        check(!Actor::processOne(), "empty scheduler: processOne is false");
        check(!Actor::processing(), "empty scheduler: not processing");
        check(Actor::curActorPriority() == Actor::HERO_PRIO,
              "curActorPriority() is HERO_PRIO when nothing is current "
              "(:258)");
    }

    // ------------------------------------------------------------------
    // 4. add / addDelayed / remove, at now == 5 so offsets are visible.
    // ------------------------------------------------------------------
    Actor::clear();
    Actor::resetNextID();
    setNow(5.0f);
    {
        auto at = std::make_shared<TestActor>();
        Actor::add(at);
        checkBits(at->cooldown(), 0x00000000,
                  "add() schedules at now (time += now)");
        check(at->onAdds == 1, "add ran onAdd once");

        auto dl = std::make_shared<TestActor>();
        Actor::addDelayed(dl, 2.5f);
        checkBits(dl->cooldown(), 0x40200000,
                  "addDelayed schedules at now + delay");

        auto neg = std::make_shared<TestActor>();
        Actor::addDelayed(neg, -3.5f);
        checkBits(neg->cooldown(), 0x00000000,
                  "negative delay clamps to now (Math.max(delay, 0), :353)");
        check(Actor::all().size() == 3, "three actors scheduled");

        // double-add: a complete no-op BEFORE anything else happens
        // (Java :358) -- no second time shift, no second onAdd, and no id
        // allocation, which the probe's sequential id proves.
        const int32_t idAt = at->id();
        const int32_t expectProbe = neg->id() + 1;
        Actor::add(at);
        check(at->onAdds == 1, "double add does not re-run onAdd");
        checkBits(at->cooldown(), 0x00000000,
                  "double add does not shift time twice");
        auto probe = std::make_shared<TestActor>();
        Actor::add(probe);
        check(probe->id() == expectProbe,
              "double add allocated no second id (nextID untouched)");

        // remove: membership gone, onRemove ran, ids entry dropped.
        Actor::remove(at);
        check(at->onRemoves == 1, "remove ran onRemove");
        check(!Actor::all().contains(at), "remove dropped all membership");
        check(Actor::findById(idAt) == nullptr, "remove dropped the id entry");

        // re-add after remove: Java offsets time AGAIN (remove never
        // reset it) and reuses the RETAINED id.
        Actor::add(at);
        checkBits(at->cooldown(), 0x40a00000,
                  "re-add offsets time again (0 + 5 + 5, Java keeps time "
                  "across remove)");
        check(at->id() == idAt, "re-add reuses the retained id");
        check(Actor::findById(idAt).get() == at.get(),
              "re-add re-registers the retained id");

        // a never-id'd actor's remove never touches ids, but onRemove
        // still runs: Java's remove has no membership check (:379-387).
        auto ghost = std::make_shared<TestActor>();
        Actor::remove(ghost);
        check(ghost->onRemoves == 1,
              "remove of a non-member still calls onRemove");
        check(Actor::findById(idAt).get() == at.get(),
              "a never-id'd remove leaves ids alone (Java reads the id "
              "FIELD, :384)");

        // an empty Ref is Java's remove(null): a no-op.
        Actor::remove(spd::Ref<Actor>());
        check(true, "remove(empty Ref) is a no-op (Java null check)");

        // clear the stage so the restore-then-add check observes ro alone.
        Actor::remove(neg);
        Actor::remove(probe);
        Actor::remove(dl);
        Actor::remove(at);

        // restore-then-add: the restored time is OFFSET by the add time.
        spd::Bundle rb;
        rb.putFloat("time", 0.5f);
        rb.putInt("id", 50);
        auto ro = std::make_shared<TestActor>();
        ro->restoreFromBundle(rb);
        Actor::add(ro);  // 0.5 + 5.0
        Actor::processOne();  // picks ro, the only actor: 5.5f
        checkBits(Actor::now(), 0x40b00000,
                  "restore-then-add offsets the restored time by now "
                  "(0.5 + 5 -> 5.5f)");
    }

    // ------------------------------------------------------------------
    // 5. The Char seam end to end, now over the REAL port: add() puts the
    //    buffs in the set without scheduling them (the char is not in
    //    chars() yet -- Java :1235), and Actor::add(char) then schedules
    //    the whole set through charBuffs().
    // ------------------------------------------------------------------
    Actor::clear();
    {
        auto ch = std::make_shared<SeamChar>();
        ch->pos = 3;
        auto b1 = std::make_shared<TestBuff>();
        auto b2 = std::make_shared<TestBuff>();
        ch->add(b1);
        ch->add(b2);
        check(Actor::all().size() == 0,
              "add(buff) on an unscheduled char joins the set only "
              "(Java :1235 gates Actor::add on chars().contains)");
        Actor::add(ch);
        check(Actor::all().size() == 3,
              "add(Char) schedules the char and every buff (:368-374)");
        check(Actor::chars().size() == 1, "the char joined chars");
        check(Actor::chars().vec().front().get() ==
                  static_cast<Actor*>(ch.get()),
              "chars() holds the char");
        check(b1->onAdds == 1 && b2->onAdds == 1,
              "buffs got their own onAdd");

        check(Actor::findChar(3) == ch.get(), "findChar by tile");
        check(Actor::findChar(4) == nullptr, "an empty tile has no char");

        // a plain actor never joins chars, whatever its default charPos.
        auto plain = std::make_shared<TestActor>();
        Actor::add(plain);
        check(Actor::chars().size() == 1,
              "plain actors never join chars (asChar() default is null)");
        check(Actor::findChar(0) == nullptr,
              "the plain actor's default pos is never consulted");

        // two chars on one tile: same divergence class as the pick above.
        // The game never produces this, and the pin documents it.
        auto c1 = std::make_shared<SeamChar>();
        c1->pos = 9;
        auto c2 = std::make_shared<SeamChar>();
        c2->pos = 9;
        Actor::add(c1);
        Actor::add(c2);
        check(Actor::findChar(9) == c1.get(),
              "two chars, one tile: first-inserted wins (documented "
              "divergence, see Actor.h)");

        // double-add of a char does not double chars either.
        Actor::add(c1);
        check(Actor::chars().size() == 3, "double add of a char is a no-op");
    }

    // ------------------------------------------------------------------
    // 6. Queries and copies.
    // ------------------------------------------------------------------
    Actor::clear();
    Actor::resetNextID();
    {
        auto q1 = std::make_shared<TestActor>();
        Actor::add(q1);  // id 1
        check(Actor::findById(1).get() == q1.get(), "findById after add");
        check(Actor::findById(2) == nullptr,
              "unknown id is an empty Ref (Java null)");
        check(Actor::findById(0) == nullptr,
              "id 0 is never registered (allocation starts at 1)");

        auto snapAll = Actor::all();
        auto snapChars = Actor::chars();
        auto extra = std::make_shared<TestActor>();
        Actor::add(extra);
        check(snapAll.size() == 1, "all() returned a copy (:411)");
        check(snapChars.size() == 0, "chars() returned a copy (:415)");
        Actor::remove(extra);
    }

    // ------------------------------------------------------------------
    // 7. ID lifecycle.
    // ------------------------------------------------------------------
    {
        // clear() does NOT reset nextID (Java :169-177 never touches it).
        Actor::clear();
        Actor::resetNextID();
        auto c1 = std::make_shared<TestActor>();
        Actor::add(c1);
        check(c1->id() == 1, "first id is 1 (:161)");
        auto c2 = std::make_shared<TestActor>();
        Actor::add(c2);
        check(c2->id() == 2, "ids allocate sequentially");
        Actor::clear();
        auto c3 = std::make_shared<TestActor>();
        Actor::add(c3);
        check(c3->id() == 3,
              "clear() does NOT reset nextID (Java quirk, pinned)");
    }
    {
        // restore: a free id is taken WITHOUT registering; two restores may
        // claim the same free id (Java :134-142, registration is add()'s
        // job) -- and the second add() of that id overwrites the first in
        // the SparseArray, which is Java's own behaviour.
        Actor::clear();
        Actor::resetNextID();
        spd::Bundle b9a;
        b9a.putFloat("time", 1.0f);
        b9a.putInt("id", 9);
        spd::Bundle b9b;
        b9b.putFloat("time", 2.0f);
        b9b.putInt("id", 9);
        auto r1 = std::make_shared<TestActor>();
        r1->restoreFromBundle(b9a);
        auto r2 = std::make_shared<TestActor>();
        r2->restoreFromBundle(b9b);
        check(r1->id() == 9 && r2->id() == 9,
              "two restores may take the same free id (unregistered until "
              "add)");

        Actor::add(r1);  // registers id 9
        check(Actor::findById(9).get() == r1.get(),
              "add registers the restored id");

        // collision with a REGISTERED id: fallback to nextID++.
        spd::Bundle b9c;
        b9c.putFloat("time", 1.0f);
        b9c.putInt("id", 9);
        auto r3 = std::make_shared<TestActor>();
        r3->restoreFromBundle(b9c);
        check(r3->id() == 1,
              "restoring a taken id falls back to nextID++ (:140)");

        // and the second free-taker overwrites the first at add().
        Actor::add(r2);
        check(Actor::findById(9).get() == r2.get(),
              "adding two actors with the same id: the SparseArray put "
              "replaces (Java's own hazard, pinned)");
    }
    {
        // a restored id of exactly 0 reallocates on first use: the guard is
        // id > 0, not id != 0 (:145).
        Actor::resetNextID();
        spd::Bundle z;
        z.putFloat("time", 1.0f);
        z.putInt("id", 0);
        auto r0 = std::make_shared<TestActor>();
        r0->restoreFromBundle(z);
        check(r0->id() == 1, "a restored id of 0 reallocates (id > 0)");
    }
    {
        // storeNextID / restoreNextID / resetNextID (:226-236).
        Actor::clear();
        Actor::resetNextID();
        spd::Bundle nb;
        Actor::storeNextID(nb);
        check(nb.getInt("nextid") == 1, "storeNextID writes \"nextid\"");
        auto n1 = std::make_shared<TestActor>();
        Actor::add(n1);
        auto n2 = std::make_shared<TestActor>();
        Actor::add(n2);
        spd::Bundle nb2;
        Actor::storeNextID(nb2);
        check(nb2.getInt("nextid") == 3,
              "nextID advanced past both allocations");

        spd::Bundle rb;
        rb.putInt("nextid", 42);
        Actor::restoreNextID(rb);
        auto n3 = std::make_shared<TestActor>();
        Actor::add(n3);
        check(n3->id() == 42, "restoreNextID installs the saved counter");

        Actor::resetNextID();
        auto n4 = std::make_shared<TestActor>();
        Actor::add(n4);
        check(n4->id() == 1, "resetNextID() restarts at 1 (:234)");
    }

    // ------------------------------------------------------------------
    // 8. next() / cancelNext() / processing() / curActorPriority().
    // ------------------------------------------------------------------
    {
        Actor::clear();
        check(!Actor::processing(), "nothing is processing");
        auto a = std::make_shared<TestMob>();
        auto b = std::make_shared<TestVfx>();

        a->cancelNext();  // current was null -> a becomes current
        check(Actor::processing(), "cancelNext sets current (:248)");
        check(Actor::curActorPriority() == Actor::MOB_PRIO,
              "curActorPriority() is the current actor's");

        b->cancelNext();  // current is NOT null -> no overwrite
        check(Actor::curActorPriority() == Actor::MOB_PRIO,
              "cancelNext never overwrites a live current (:250)");

        a->next();  // a is current -> cleared
        check(!Actor::processing(), "next() clears a matching current");
        b->next();  // b is not current -> no-op
        check(!Actor::processing(), "next() ignores a non-current actor");

        b->cancelNext();
        check(Actor::curActorPriority() == Actor::VFX_PRIO,
              "b took over after the cancel");
        b->next();

        // next() on a non-current actor must not clear a live current.
        a->cancelNext();
        b->next();
        check(Actor::processing(),
              "next() of a non-current actor leaves current alone");
        a->next();
        check(!Actor::processing(), "unparked again");
    }
    {
        // Java's parked-current quirk: a plain act()==false leaves current
        // set; only the hero-gone branch nulls it (:315-318). The port
        // preserves the distinction.
        Actor::clear();
        auto p = std::make_shared<TestActor>();
        p->actReturn = false;
        Actor::add(p);
        bool stepped = Actor::processOne();
        check(!stepped, "act()==false pauses the loop");
        check(p->acts == 1, "the act ran");
        check(Actor::processing(),
              "act()==false leaves current parked (Java :324 quirk)");
        check(Actor::curActorPriority() == p->actPriority(),
              "curActorPriority() is the parked actor's");
        p->next();
        check(!Actor::processing(), "next() unparks");
    }
    {
        // act()==true under the default hero seam: the hero-gone branch
        // clears current before returning.
        Actor::clear();
        auto t = std::make_shared<TestActor>();
        t->actReturn = true;
        Actor::add(t);
        check(Actor::processOne() == false,
              "act true + no hero: processOne returns false (Java pauses)");
        check(t->acts == 1, "the act ran");
        check(!Actor::processing(),
              "the hero-gone branch cleared current (:317)");
    }

    // ------------------------------------------------------------------
    // 9. processOne()/process() with the seams wired.
    // ------------------------------------------------------------------
    {
        // DEFAULT seams: process() performs AT MOST one act per call --
        // exactly Java with Dungeon.hero == null (:315).
        Actor::clear();
        auto x = std::make_shared<TestActor>();
        auto y = std::make_shared<TestActor>();
        Actor::add(x);
        Actor::add(y);
        Actor::process();
        check(x->acts == 1 && y->acts == 0,
              "default hero seam: one act per process() call, and the "
              "first-inserted of equal (time, priority) acts");
        Actor::process();
        check(x->acts == 2 && y->acts == 0,
              "calling process() again advances by exactly one act");
    }
    {
        // A wired hero seam keeps the turn going: earliest-first with
        // priority tiebreaks, until an act() returns false.
        Actor::clear();
        Actor::setHeroAliveCheck(&heroAliveYes);
        auto mob = std::make_shared<TurnActor>(Actor::MOB_PRIO);
        auto blob = std::make_shared<TurnActor>(Actor::BLOB_PRIO);
        Actor::add(mob);
        Actor::add(blob);
        Actor::process();
        // both at t=0: blob acts (BLOB_PRIO > MOB_PRIO), spends to 1;
        // mob acts, spends to 1; blob at t=1 acts, spends to 2; mob at 1
        // acts, spends to 2; blob at 2 acts a 3rd time -> false, parked.
        check(mob->acts == 2, "turn sequencing: mob acted twice");
        check(blob->acts == 3, "turn sequencing: blob acted three times");
        checkBits(Actor::now(), 0x40000000,
                  "the clock ended at 2.0f (blob's third act)");
        check(Actor::processing(),
              "the loop parked on the false-returning actor");
        check(Actor::curActorPriority() == Actor::BLOB_PRIO,
              "parked on the blob");
        blob->next();
        Actor::setHeroAliveCheck(nullptr);
    }
    {
        // switchingScene: the pick is skipped entirely, nobody acts.
        Actor::clear();
        auto s = std::make_shared<TestActor>();
        Actor::add(s);
        Actor::setSwitchingSceneCheck(&switchingSceneYes);
        bool r = Actor::processOne();
        check(!r && s->acts == 0 && !Actor::processing(),
              "switchingScene blocks picking (Java :272)");
        Actor::setSwitchingSceneCheck(nullptr);
        Actor::processOne();
        check(s->acts == 1, "restoring the default seam unblocks picking");
    }
    {
        // The ownership pin: an actor that removes -- even fully destroys --
        // itself inside act() is kept alive to the end of the call, like
        // Java's local `acting` variable (:292), and current_ is cleared
        // before the last Ref drops.
        Actor::clear();
        SelfDestructActor::g_destroyed = 0;
        {
            auto a = std::make_shared<SelfDestructActor>();
            a->self_ = a;
            Actor::add(a);
            a.reset();  // the scheduler's Ref is the only owner now
            bool r = Actor::processOne();
            check(!r, "self-removal + default hero: the step ends the call");
            check(SelfDestructActor::g_destroyed == 1,
                  "the self-removing actor was destroyed after act() "
                  "returned, pinned alive through the call");
        }
        check(!Actor::processing(),
              "current_ was cleared before the actor died (no dangling "
              "current)");
        check(Actor::all().isEmpty(),
              "the self-removing actor left the scheduler");
    }

    // ------------------------------------------------------------------
    // 10. Static fixTime() with the TargetedCell and hero seams wired.
    // ------------------------------------------------------------------
    {
        // Empty scheduler: a complete no-op, the recorder never fires.
        Actor::clear();
        g_targetedCellMin = -1.0f;
        Statistics::duration = 7.0f;
        Actor::fixTime();
        check(g_targetedCellMin == -1.0f,
              "fixTime on an empty scheduler does nothing (:181)");
        check(Statistics::duration == 7.0f,
              "no hero accounting on an empty scheduler");
    }
    {
        // The normal pullback: whole numbers only, the TargetedCell seam
        // gets the same decrement, duration grows only for a scheduled
        // hero, and now comes back by the same amount.
        Actor::clear();
        auto hero = std::make_shared<TestActor>();
        auto mob = std::make_shared<TestActor>();
        Actor::addDelayed(hero, 7.5f);
        Actor::addDelayed(mob, 10.5f);
        g_heroActor = hero;
        Actor::setHeroProvider(&provideHeroActor);
        Actor::setTargetedCellFixTime(&recordTargetedCellFixTime);
        Statistics::duration = 100.0f;
        g_targetedCellMin = -1.0f;

        Actor::fixTime();
        checkBits(g_targetedCellMin, 0x40e00000,
                  "the pullback is whole-number only: (int)7.5f -> 7.0f");
        checkBits(Actor::now(), 0xc0e00000, "now came back by the same 7");
        check(Statistics::duration == 107.0f,
              "duration grew by min for a scheduled hero (:198-200)");
        Actor::processOne();  // earliest is the hero at 7.5 - 7 = 0.5
        checkBits(Actor::now(), 0x3f000000,
                  "the hero's time was pulled back to 0.5f");

        // a hero that is NOT scheduled never grows duration.
        Actor::clear();
        auto outsider = std::make_shared<TestActor>();
        g_heroActor = outsider;  // provided, but never added
        auto m = std::make_shared<TestActor>();
        Actor::addDelayed(m, 3.0f);
        Statistics::duration = 50.0f;
        Actor::fixTime();
        check(Statistics::duration == 50.0f,
              "hero provided but not in all: duration untouched");

        // the DEFAULT hero seam (no hero at all) never grows duration.
        Actor::setHeroProvider(nullptr);
        Statistics::duration = 60.0f;
        Actor::fixTime();
        check(Statistics::duration == 60.0f,
              "default hero seam (Java: Dungeon.hero == null): duration "
              "untouched");
        Actor::setTargetedCellFixTime(nullptr);
        g_heroActor = nullptr;
    }
    {
        // Truncation, not rounding: a scheduler whose earliest actor sits at
        // 2.7f pulls back by exactly 2, and the residual is preserved
        // bit-exactly (2.7f - 2.0f = 0.7000000476837158f).
        Actor::clear();
        Actor::resetNextID();
        auto m = std::make_shared<TestActor>();
        Actor::addDelayed(m, 2.7f);
        Actor::setTargetedCellFixTime(&recordTargetedCellFixTime);
        g_targetedCellMin = -1.0f;
        Actor::fixTime();
        checkBits(g_targetedCellMin, 0x40000000,
                  "min = (int)2.7f truncates to 2.0f (:192)");
        Actor::processOne();
        checkBits(Actor::now(), 0x3f333334,
                  "the residual time is bit-exact: 2.7f - 2.0f");
        Actor::setTargetedCellFixTime(nullptr);
    }
    {
        // The all-diactivated edge: min is Float.MAX_VALUE, the (int) cast
        // saturates to Integer.MAX_VALUE and widens back to 2147483648.0f.
        // Times do not move (they are FLT_MAX), now goes to -2147483648.0f,
        // and the seams still fire.
        Actor::clear();
        auto d1 = std::make_shared<TestActor>();
        auto d2 = std::make_shared<TestActor>();
        d1->diactivate();
        d2->diactivate();
        Actor::add(d1);
        Actor::add(d2);
        Actor::setTargetedCellFixTime(&recordTargetedCellFixTime);
        g_heroActor = d1;
        Actor::setHeroProvider(&provideHeroActor);
        Statistics::duration = 0.0f;
        g_targetedCellMin = -1.0f;

        Actor::fixTime();
        checkBits(g_targetedCellMin, 0x4f000000,
                  "all-diactivated: min saturates to 2147483648.0f (Java's "
                  "saturating (int) cast)");
        checkBits(Actor::now(), 0xcf000000,
                  "now went back by 2147483648.0f");
        checkBits(Statistics::duration, 0x4f000000,
                  "duration grew by the saturated min");
        Actor::processOne();  // picks d1: time is STILL FLT_MAX
        checkBits(Actor::now(), 0x7f7fffff,
                  "FLT_MAX - 2147483648.0f is still FLT_MAX, bit-exactly");

        Actor::setTargetedCellFixTime(nullptr);
        Actor::setHeroProvider(nullptr);
        g_heroActor = nullptr;
    }

    // ------------------------------------------------------------------
    // 11. Bundle round-trip: direct, and through the class registry.
    // ------------------------------------------------------------------
    {
        // direct: the save keys are exactly "time" and "id".
        Actor::clear();
        Actor::resetNextID();
        TestActor t;
        t.spendConstant(2.5f);
        spd::Bundle sb;
        t.storeInBundle(sb);
        check(sb.contains("time") && sb.contains("id"),
              "Actor stores under \"time\" and \"id\" (:124-125)");
        check(sb.getFloat("time") == 2.5f, "time round-trips");
        check(sb.getInt("id") == 0,
              "an id that was never asked for stores as the field value 0");
        TestActor u;
        u.restoreFromBundle(sb);
        checkBits(u.cooldown(), 0x40200000, "restore read the time back");
        check(u.id() == 1,
              "a restored id of 0 reallocates from nextID (:145)");

        // through the registry, the way a real save loads an actor.
        auto sv = std::make_shared<SaveActor>();
        spd::Bundle svin;
        svin.putFloat("time", 3.5f);
        svin.putInt("id", 77);
        sv->restoreFromBundle(svin);
        spd::Bundle out;
        out.putBundlable("member", sv.get());
        spd::Bundlable* loaded = out.get("member");
        check(loaded != nullptr &&
                  std::strcmp(loaded->javaClassName(),
                              "com.testactor.SaveActor") == 0,
              "the registry constructed the fixture by class name");
        auto* sa = static_cast<SaveActor*>(loaded);
        checkBits(sa->cooldown(), 0x40600000,
                  "the registry-loaded actor's time is 3.5f");
        check(sa->id() == 77, "its id survived the round-trip");
        delete loaded;
    }

    // ------------------------------------------------------------------
    // 12. delayChar: the char AND every buff spend exactly the time, and
    //     the same rounding applies. USE CAREFULLY (Java :390-391): it
    //     cannot check its argument is a Char, so it works on plain actors
    //     too -- pinned so nobody "fixes" it into a divergence.
    // ------------------------------------------------------------------
    Actor::clear();
    {
        auto ch = std::make_shared<SeamChar>();
        ch->spendConstant(0.5f);
        auto buff = std::make_shared<TestBuff>();
        ch->add(buff);
        Actor::delayChar(ch, 0.5f);
        checkBits(ch->cooldown(), 0x3f800000,
                  "delayChar spends on the char: 0.5 + 0.5 -> 1.0f");
        checkBits(buff->cooldown(), 0x3f000000,
                  "delayChar spends the same on every buff: 0.5f");

        auto plain = std::make_shared<TestActor>();
        Actor::delayChar(plain, 2.5f);
        checkBits(plain->cooldown(), 0x40200000,
                  "delayChar on a non-Char still spends (Java cannot check "
                  "either; pinned divergence-free)");
    }

    // ------------------------------------------------------------------
    // 13. Seam defaults sweep: nullptr restores every documented default.
    // ------------------------------------------------------------------
    Actor::setSwitchingSceneCheck(nullptr);
    Actor::setTargetedCellFixTime(nullptr);
    Actor::setHeroProvider(nullptr);
    Actor::setHeroAliveCheck(nullptr);
    Actor::clear();
    {
        auto s = std::make_shared<TestActor>();
        Actor::add(s);
        Statistics::duration = 11.0f;
        bool r = Actor::processOne();
        check(!r && s->acts == 1 && !Actor::processing(),
              "all default seams: one act, then the loop pauses");
        Actor::fixTime();
        check(Statistics::duration == 11.0f,
              "default hero provider: fixTime never touches duration");
    }

    if (g_failures == 0) {
        std::printf("test_actor: all %d checks passed\n", g_checks);
        return 0;
    }
    std::printf("test_actor: %d of %d checks FAILED\n", g_failures, g_checks);
    return 1;
}
