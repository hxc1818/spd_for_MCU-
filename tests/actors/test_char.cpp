// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.Char
// (headless core).
//
// WHAT THIS PINS, and why each section would fail if someone "improved" the
// port:
//
//  1. Java field defaults and the Actor seam: pos/HT/HP/baseSpeed/
//     paralysed/rooted/flying/invisible/viewDistance/previousPos/
//     deathMarked, fieldOfView empty (Java null), Alignment::NEUTRAL (Java's
//     null default cannot be spelled in C++; Char.h pins the choice), and
//     asChar() == this / charPos() == pos / charBuffs() == the buff set.
//  2. The buff container: LinkedHashSet insertion order, the copy returned
//     by buffs(), exact-match buff(name) vs assignable buffs(name), removal
//     by instance and by class name -- over a real class hierarchy.
//  3. isCharmedBy and destroy()'s tracker loop, both through the
//     buffObject() seam that models Java's per-instance `object` field on
//     Charm/Dread/Terror/SnipersMark/talent trackers. A tracker pointing at
//     the dying char is detached; one pointing elsewhere is not.
//  4. Bundle: the exact Java keys (pos, prev_pos, HP, HT, buffs), the
//     collection written in insertion order, and restore reattaching each
//     buff to the NEW char through Char::add -- including the refusal rule
//     (an immune char drops the restored buff, exactly like Java ignoring
//     attachTo's result).
//  5. isAlive()/isActive(): HP > 0 || deathMarked, and the deathMarked
//     cache is what makes a 0-HP char count as alive.
//  6. The real Actor hooks end to end: Actor::add(Char) schedules the char
//     AND its buffs, findChar() sees charPos(), delayChar() spends the char
//     and every buff, and removing the char detaches the buffs.
//  7. destroy()/die(): HP 0, removed from the scheduler, buffs detached
//     through Char::onRemove; die() is destroy() plus the (fatal-on-match)
//     DeathMarkTracker branch.
//  8. The time-math shadows: spend(time) applies Slow's 0.5 and Speed's 2.0
//     multiplicatively, Slow SUPPRESSES the Chill branch (the Java
//     "slowed and chilled do not stack" comment made executable), and
//     spendConstant is a plain spend with no freeze/bubble attached.
//
// The fatal paths (unmanaged Char/Buff, DeathMarkTracker on die(), timeFreeze
// and Chill processTime) are subprocess tests in test_char_fatal.cpp:
// throwJavaException aborts, so they cannot run in here.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_map.h"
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

// Float comparisons are on RAW BITS (see test_actor.cpp for the rationale).
int32_t bits(float f) {
    int32_t b;
    std::memcpy(&b, &f, sizeof(b));
    return b;
}

void checkBits(float got, float want, const char* what) {
    ++g_checks;
    if (bits(got) != bits(want)) {
        std::fprintf(stderr, "FAIL: %s (got %#010x, want %#010x)\n", what,
                     static_cast<unsigned>(bits(got)),
                     static_cast<unsigned>(bits(want)));
        ++g_failures;
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// Test doubles, inside the real namespaces. Every name carries a test-only
// prefix (CharTest/CharmTracker), so nothing can collide with a production
// class -- the Char subclass really is the production actors::Char.
// ---------------------------------------------------------------------------

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

class CharTestChar : public Char {
public:
    bool act() override { return false; }
    const char* javaClassName() const override {
        return "com.spdtest.CharTestChar";
    }

    // The protected time math, published the way a Java test would need
    // reflection. Char SHADOWS Actor's spend/spendConstant (Char.h explains
    // the frozen-Actor.h divergence), so these usings expose Char's gates.
    using Char::spend;
    using Char::spendConstant;
};

namespace buffs {

class CharTestBuff : public Buff {
public:
    static constexpr const char* kName = "com.spdtest.buffs.CharTestBuff";
    int marker = 0;
    const char* javaClassName() const override { return kName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kName) == 0 || Buff::isInstanceOf(n);
    }
    void storeInBundle(spd::Bundle& bundle) const override {
        Buff::storeInBundle(bundle);
        bundle.putInt("marker", marker);
    }
    void restoreFromBundle(spd::Bundle& bundle) override {
        Buff::restoreFromBundle(bundle);
        marker = bundle.getInt("marker");
    }
};

class CharTestParentBuff : public Buff {
public:
    static constexpr const char* kName =
        "com.spdtest.buffs.CharTestParentBuff";
    const char* javaClassName() const override { return kName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kName) == 0 || Buff::isInstanceOf(n);
    }
};

class CharTestChildBuff : public CharTestParentBuff {
public:
    static constexpr const char* kName =
        "com.spdtest.buffs.CharTestChildBuff";
    const char* javaClassName() const override { return kName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kName) == 0 ||
               CharTestParentBuff::isInstanceOf(n);
    }
};

// Models an unported buff that carries Java's `public int object` field
// (Charm.java:31 and friends): the exact production class name, because
// Char::destroy/isCharmedBy query it with an EXACT buff(name) lookup.
const char* const kCharmName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";

class CharmTrackerBuff : public Buff {
public:
    const char* javaClassName() const override { return kCharmName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kCharmName) == 0 || Buff::isInstanceOf(n);
    }
    int32_t buffObject() const override { return object; }
    int32_t object = 0;
};

// --- doubles for the unported time-scale buffs the Char shadows name.
const char* const kSlowName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow";
const char* const kChillName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kSpeedName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Speed";

class SlowLikeBuff : public Buff {
public:
    const char* javaClassName() const override { return kSlowName; }
};

class ChillLikeBuff : public Buff {
public:
    const char* javaClassName() const override { return kChillName; }
};

class SpeedLikeBuff : public Buff {
public:
    const char* javaClassName() const override { return kSpeedName; }
};

// A restoration-blocking immunity source: the char that carries it refuses a
// CharTestBuff on restore (Buff::attachTo's isImmune gate).
class CharTestImmunityBuff : public Buff {
public:
    static constexpr const char* kName =
        "com.spdtest.buffs.CharTestImmunityBuff";
    CharTestImmunityBuff() { immunities_.add(spd::String(CharTestBuff::kName)); }
    const char* javaClassName() const override { return kName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kName) == 0 || Buff::isInstanceOf(n);
    }
};

namespace {

const bool kCharTestBuffRegistered =
    SPD_REGISTER_CLASS(CharTestBuff::kName, CharTestBuff);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

namespace actors = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    actors;
namespace buffs = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    actors::buffs;

using actors::Actor;
using actors::Char;
using actors::CharTestChar;
using buffs::Buff;
using buffs::CharTestBuff;
using buffs::CharTestChildBuff;
using buffs::CharTestImmunityBuff;
using buffs::CharTestParentBuff;
using buffs::CharmTrackerBuff;
using buffs::ChillLikeBuff;
using buffs::kCharmName;
using buffs::SlowLikeBuff;
using buffs::SpeedLikeBuff;

// ---------------------------------------------------------------------------
// 1. Defaults and the Actor seam.
// ---------------------------------------------------------------------------
void testDefaultsAndSeam() {
    Actor::clear();
    const auto ch = std::make_shared<CharTestChar>();
    check(ch->pos == 0, "pos default 0");
    check(ch->HT == 0 && ch->HP == 0, "HT/HP default 0");
    checkBits(ch->baseSpeed, 1.0f, "baseSpeed default 1");
    check(ch->paralysed == 0 && !ch->rooted && !ch->flying &&
              ch->invisible == 0,
          "status field defaults");
    check(ch->alignment == Char::Alignment::NEUTRAL,
          "Alignment defaults NEUTRAL (Java null; Char.h documents the choice)");
    check(ch->viewDistance == 8, "viewDistance default 8");
    check(ch->fieldOfView.empty(), "fieldOfView empty models Java's null");
    check(ch->previousPos == -1, "previousPos default -1");
    check(!ch->deathMarked, "deathMarked default false");
    check(ch->sprite == nullptr, "sprite is null headless");

    check(ch->asChar() == ch.get(), "asChar() returns this");
    ch->pos = 12;
    check(ch->charPos() == 12, "charPos() reads pos");
    check(ch->charBuffs().empty(), "charBuffs() is empty with no buffs");
}

// ---------------------------------------------------------------------------
// 2. The buff container.
// ---------------------------------------------------------------------------
void testBuffContainer() {
    Actor::clear();
    const auto ch = std::make_shared<CharTestChar>();
    const auto parent = std::make_shared<CharTestParentBuff>();
    const auto child = std::make_shared<CharTestChildBuff>();
    const auto plain = std::make_shared<CharTestBuff>();

    ch->add(parent);
    ch->add(child);
    ch->add(plain);
    ch->add(plain);  // a set: no duplicate
    check(ch->buffs().size() == 3, "adding the same instance twice is a no-op");

    // Insertion order, the compat LinkedHashSet's pinned Java semantics.
    {
        auto inOrder = ch->buffs().vec();
        check(inOrder.size() == 3 && inOrder[0] == parent &&
                  inOrder[1] == child && inOrder[2] == plain,
              "buffs() keeps insertion order");
    }

    // buff(name): EXACT class.
    check(ch->buff(CharTestChildBuff::kName) == child, "exact child query");
    check(ch->buff(CharTestParentBuff::kName) == parent, "exact parent query");
    check(ch->buff("com.spdtest.buffs.NotAttached") == nullptr,
          "unknown exact query is null");

    // buffs(name): assignable from.
    {
        const auto assignable = ch->buffs(CharTestParentBuff::kName);
        check(assignable.size() == 2, "assignable query finds parent+child");
        check(assignable.contains(parent) && assignable.contains(child),
              "assignable set holds both");
        check(ch->buffs(CharTestChildBuff::kName).size() == 1,
              "child query finds only the child");
    }

    // remove(instance), then re-add: the LinkedHashSet moves it to the end.
    ch->remove(child);
    check(ch->buff(CharTestChildBuff::kName) == nullptr, "instance removed");
    ch->add(child);
    {
        auto inOrder = ch->buffs().vec();
        check(inOrder.size() == 3 && inOrder[2] == child,
              "re-insertion appends at the end (LinkedHashSet)");
    }

    // remove(name): every assignable buff, over a snapshot.
    ch->remove(CharTestParentBuff::kName);
    check(ch->buff(CharTestParentBuff::kName) == nullptr,
          "remove(parent) removed the parent");
    check(ch->buff(CharTestChildBuff::kName) == nullptr,
          "remove(parent) removed the assignable child too");
    check(ch->buff(CharTestBuff::kName) == plain, "unrelated buff survives");
}

// ---------------------------------------------------------------------------
// 3. isCharmedBy and the destroy() tracker loop.
// ---------------------------------------------------------------------------
void testCharmAndDestroyTrackers() {
    Actor::clear();
    {
        const auto charmed = std::make_shared<CharTestChar>();
        const auto source = std::make_shared<CharTestChar>();
        const auto other = std::make_shared<CharTestChar>();
        Actor::add(charmed);  // destroy() walks chars(), so it must be there

        const auto charm = std::make_shared<CharmTrackerBuff>();
        charm->object = source->id();
        check(charm->attachTo(*charmed), "charm double attaches");

        check(charmed->isCharmedBy(*source), "charmed by the object target");
        check(!charmed->isCharmedBy(*other), "not charmed by another id");

        source->destroy();
        check(charmed->buff(kCharmName) == nullptr,
              "destroy() detached the tracker pointing at the dying char");
    }

    Actor::clear();
    {
        const auto charmed = std::make_shared<CharTestChar>();
        const auto dying = std::make_shared<CharTestChar>();
        const auto other = std::make_shared<CharTestChar>();
        Actor::add(charmed);

        const auto charm = std::make_shared<CharmTrackerBuff>();
        charm->object = other->id();
        check(charm->attachTo(*charmed), "charm double attaches");

        dying->destroy();
        check(charmed->buff(kCharmName) == charm,
              "destroy() keeps a tracker that points elsewhere");
    }
}

// ---------------------------------------------------------------------------
// 4. Bundle.
// ---------------------------------------------------------------------------
void testBundle() {
    Actor::clear();
    {
        const auto ch = std::make_shared<CharTestChar>();
        ch->pos = 5;
        ch->previousPos = 2;
        ch->HP = 3;
        ch->HT = 9;

        const auto b1 = std::make_shared<CharTestBuff>();
        b1->marker = 11;
        b1->mnemonicExtended = true;
        check(b1->attachTo(*ch), "buff 1 attaches");
        const auto b2 = std::make_shared<CharTestBuff>();
        b2->marker = 22;
        check(b2->attachTo(*ch), "buff 2 attaches");

        spd::Bundle saved;
        ch->storeInBundle(saved);
        check(saved.contains("pos"), "save key pos");
        check(saved.contains("prev_pos"), "save key prev_pos");
        check(saved.contains("HP"), "save key HP");
        check(saved.contains("HT"), "save key HT");
        check(saved.contains("buffs"), "save key buffs");

        std::string text;
        check(saved.write(text, false), "bundle writes as plain JSON");
        spd::Bundle reread;
        check(spd::Bundle::read(text, reread), "bundle reads back");

        const auto ch2 = std::make_shared<CharTestChar>();
        ch2->restoreFromBundle(reread);
        check(ch2->pos == 5 && ch2->previousPos == 2 && ch2->HP == 3 &&
                  ch2->HT == 9,
              "POS/PREV_POS/HP/HT restore");

        const auto restored = ch2->buffs(CharTestBuff::kName);
        check(restored.size() == 2, "both buffs reattached by registry name");
        {
            auto inOrder = ch2->buffs().vec();
            check(inOrder.size() == 2, "restored set size");
            check(inOrder[0]->target == ch2.get() &&
                      inOrder[1]->target == ch2.get(),
                  "each restored buff targets the NEW char");
            check(static_cast<CharTestBuff*>(inOrder[0].get())->marker == 11 &&
                      static_cast<CharTestBuff*>(inOrder[1].get())->marker == 22,
                  "restored in insertion order, fields intact");
            check(inOrder[0]->mnemonicExtended,
                  "mnemonic_extended restored on the first");
        }
    }

    // The immunity refusal: restore attaches through Char::add, and an immune
    // char refuses the buff. Java ignores attachTo's result, so the buff is
    // silently dropped -- the port does the same, never half-attaches.
    Actor::clear();
    {
        const auto ch = std::make_shared<CharTestChar>();
        const auto buff = std::make_shared<CharTestBuff>();
        buff->attachTo(*ch);
        spd::Bundle saved;
        ch->storeInBundle(saved);

        const auto ch2 = std::make_shared<CharTestChar>();
        const auto immunity = std::make_shared<CharTestImmunityBuff>();
        check(immunity->attachTo(*ch2), "immunity source attaches");
        ch2->restoreFromBundle(saved);
        check(ch2->buff(CharTestBuff::kName) == nullptr,
              "an immune char refuses the restored buff");
    }
}

// ---------------------------------------------------------------------------
// 5. isAlive/deathMarked.
// ---------------------------------------------------------------------------
void testIsAlive() {
    Actor::clear();
    const auto ch = std::make_shared<CharTestChar>();
    ch->HP = 1;
    check(ch->isAlive(), "HP > 0 is alive");
    check(ch->isActive(), "isActive mirrors isAlive");
    ch->HP = 0;
    check(!ch->isAlive(), "HP 0 and not marked is dead");
    ch->deathMarked = true;
    check(ch->isAlive(), "HP 0 but deathMarked is alive");
    check(ch->isActive(), "isActive mirrors deathMarked too");
    ch->deathMarked = false;
}

// ---------------------------------------------------------------------------
// 6. The real Actor hooks.
// ---------------------------------------------------------------------------
void testActorHooks() {
    Actor::clear();
    {
        const auto ch = std::make_shared<CharTestChar>();
        ch->pos = 42;
        const auto b1 = std::make_shared<CharTestBuff>();
        const auto b2 = std::make_shared<CharTestBuff>();
        b1->attachTo(*ch);
        b2->attachTo(*ch);
        check(Actor::all().isEmpty(),
              "buffs of an unscheduled char stay unscheduled");
        Actor::add(ch);
        check(Actor::all().size() == 3,
              "Actor::add(char) schedules the char and every buff");
        check(Actor::chars().contains(ch), "the char joins chars()");
        check(Actor::findChar(42) == ch.get(), "findChar sees charPos()");
        check(ch->charBuffs().size() == 2, "charBuffs() exposes both");

        Actor::delayChar(ch, 0.5f);
        checkBits(ch->cooldown(), 0.5f, "delayChar spends the char");
        checkBits(b1->cooldown(), 0.5f, "delayChar spends every buff too");

        Actor::remove(ch);
        check(Actor::all().isEmpty(), "removing the char detaches the buffs");
        check(ch->buffs().isEmpty(), "the char's set is empty");
        check(Actor::findChar(42) == nullptr, "findChar no longer sees it");
    }
}

// ---------------------------------------------------------------------------
// 7. destroy()/die().
// ---------------------------------------------------------------------------
void testDestroyAndDie() {
    Actor::clear();
    {
        const auto ch = std::make_shared<CharTestChar>();
        const auto b = std::make_shared<CharTestBuff>();
        b->attachTo(*ch);
        Actor::add(ch);
        ch->HP = 5;

        ch->destroy();
        check(ch->HP == 0, "destroy zeroes HP");
        check(Actor::all().isEmpty(), "destroy removes the char and buffs");
        check(Actor::chars().isEmpty(), "destroy removes it from chars()");
        check(ch->buffs().isEmpty(), "destroy detached every buff");
        check(!ch->isAlive(), "destroyed char is not alive");
    }

    Actor::clear();
    {
        const auto ch = std::make_shared<CharTestChar>();
        const auto b = std::make_shared<CharTestBuff>();
        b->attachTo(*ch);
        Actor::add(ch);
        ch->HP = 5;

        ch->die();
        check(ch->HP == 0, "die destroys (HP 0)");
        check(Actor::all().isEmpty(), "die removes the char and buffs");
        check(ch->buffs().isEmpty(), "die detached every buff");
    }
}

// ---------------------------------------------------------------------------
// 8. The time-math shadows.
// ---------------------------------------------------------------------------
void testSpendShadows() {
    Actor::clear();
    {
        const auto ch = std::make_shared<CharTestChar>();
        ch->spendConstant(0.5f);
        checkBits(ch->cooldown(), 0.5f, "spendConstant is a plain spend");

        ch->spend(1.0f);
        checkBits(ch->cooldown(), 1.5f, "spend with no scale is a plain spend");
    }

    Actor::clear();
    {
        const auto ch = std::make_shared<CharTestChar>();
        const auto slow = std::make_shared<SlowLikeBuff>();
        check(slow->attachTo(*ch), "Slow double attaches");
        ch->spend(1.0f);
        checkBits(ch->cooldown(), 2.0f, "Slow halves speed (time * 2)");

        const auto speed = std::make_shared<SpeedLikeBuff>();
        check(speed->attachTo(*ch), "Speed double attaches");
        ch->spend(1.0f);
        checkBits(ch->cooldown(), 3.0f,
                  "Slow and Speed multiply: 0.5 * 2 == 1");
    }

    // Slow suppresses the Chill branch -- the Java stacking comment. Chill is
    // ported now, so a non-suppressed branch would read the real speedFactor.
    Actor::clear();
    {
        const auto ch = std::make_shared<CharTestChar>();
        const auto slow = std::make_shared<SlowLikeBuff>();
        const auto chill = std::make_shared<ChillLikeBuff>();
        check(slow->attachTo(*ch), "Slow double attaches");
        check(chill->attachTo(*ch), "Chill double attaches");
        ch->spend(1.0f);
        checkBits(ch->cooldown(), 2.0f,
                  "Slow wins: Chill's speedFactor is never consulted");
    }
}

}  // namespace

int main() {
    testDefaultsAndSeam();
    testBuffContainer();
    testCharmAndDestroyTrackers();
    testBundle();
    testIsAlive();
    testActorHooks();
    testDestroyAndDie();
    testSpendShadows();

    if (g_failures != 0) {
        std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
        return 1;
    }
    std::printf("all %d char checks passed\n", g_checks);
    return 0;
}
