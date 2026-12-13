// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff,
// FlavourBuff and CounterBuff.
//
// WHAT THIS PINS, and why each section would fail if someone "improved" the
// port:
//
//  1. Defaults. Java's field defaults and default methods: actPriority is
//     BUFF_PRIO (the instance initializer), icon() is BuffIndicator.NONE, no
//     tint/fade/text/fx, and the Messages-backed name()/desc() resolve
//     through the baked English tables (an unknown test class name resolves
//     nothing, so it is NO_TEXT_FOUND). mnemonicExtended is written ONLY
//     when true and read only when present -- a Java save with a default buff
//     has no "mnemonic_extended" key.
//  2. attach/detach. attachTo sets target, inserts into the char's set and
//     returns true; the immunity gate refuses BEFORE a target is assigned
//     (Java :69-71); detach removes from the set and the scheduler but does
//     NOT null the target (Java :84-86).
//  3. resist()/isImmune(). The char's own tables and every attached buff's
//     tables merge with HashSet dedup, a matching entry halves ONCE, and the
//     no-gear result is exactly 1.0f. The effect is matched through
//     isInstanceOf (the -fno-rtti stand-in for Class.isAssignableFrom).
//  4. Scheduler interplay. Char::add on an UNSCHEDULED char only fills the
//     set (Java :1235 gates Actor.add on chars().contains); once the char is
//     scheduled, add() schedules the buff too. Buff::act() diactivates (parks
//     at FLT_MAX) but does not remove; detach removes from both; removing the
//     char detaches every buff through Char::onRemove.
//  5. type/announced gating. announced and type are preserved state and have
//     NO effect while sprite == null (the announce block is sprite-gated in
//     Java :1237). The Cleansed gate refuses NEGATIVE buffs except
//     AllyBuff/LostInventory (Java :1222-1228); the SpectatorFreeze gate is
//     dormant headless because it also requires a sprite (Java :1230-1232).
//  6. Registry round-trip. A char with a FlavourBuff and a CounterBuff goes
//     through Bundle text, and restoreFromBundle reattaches each buff to the
//     NEW char by registry name, with mnemonic/time/count preserved
//     bit-exactly.
//  7. FlavourBuff countdown. desc() feeds dispTurns() into the message
//     formatter, dispTurns() is the base's decimalFormat over
//     visualcooldown() == cooldown()+1, iconTextDisplay() is the SATURATING
//     int cast, and act() detaches and returns true. The text is checked
//     against a REAL baked English entry (EnhancedRings, a FlavourBuff).
//  8. CounterBuff float bit-exactness. countUp/countDown are plain IEEE
//     accumulation (no rounding, no reassociation) and the count survives a
//     text bundle round-trip bit for bit.
//  9. The static factory family. append always makes a fresh instance,
//     affect reuses the EXACT class only, the duration overloads spend
//     duration*resist, prolong only ever pushes forward, count accumulates,
//     and detach(target, class) detaches assignable buffs.
// 10. The Messages surface. Real baked-English lookups through Buff's class
//     chain: an unknown test class resolves nothing (NO_TEXT_FOUND), Buff's
//     empty heromsg entry comes back as the empty String (Java's null
//     stand-in), a real buff resolves name/desc, a real heromsg resolves,
//     and the "#.##" decimalFormat probes (half-even with exact-expansion
//     ties) stay.
//
// The fatal paths (null-target detach, unmanaged instances, unknown registry
// names, refused DecimalFormat patterns, unknown format conversions) live in
// test_buff_fatal.cpp: throwJavaException aborts and cannot run in here.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/CounterBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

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

// Float comparisons are on RAW BITS: a decimal compare would accept a value
// one ulp off, which is exactly the bug the bit-exact port exists to prevent.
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

void checkStr(const spd::String& got, const char* want, const char* what) {
    ++g_checks;
    if (std::strcmp(got.c_str(), want) != 0) {
        std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
                     got.c_str(), want);
        ++g_failures;
    }
}

}  // namespace

namespace {

// The Messages namespace is needed by the test doubles below (their
// messageClass() chains), before the main alias block further down.
namespace messages = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    messages;

}  // namespace

// ---------------------------------------------------------------------------
// Test doubles, inside the real namespaces.
//
// Every name starts with a test-only prefix (BuffTest/BuffFatal/...), so no
// test class can collide with a production class -- and the Char subclass
// really is the production actors::Char, not a hand-rolled lookalike.
// ---------------------------------------------------------------------------

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

class BuffTestChar : public Char {
public:
    bool act() override { return false; }
    const char* javaClassName() const override {
        return "com.spdtest.BuffTestChar";
    }

    // The protected resistance tables are filled by subclasses in Java too
    // (a Hero's class setup); the test plays that subclass.
    void addResistance(const char* name) { resistances.add(spd::String(name)); }
    void addImmunity(const char* name) { immunities.add(spd::String(name)); }
};

namespace buffs {

// The plain Buff: no overrides beyond the required class identity.
class PlainTestBuff : public Buff {
public:
    static constexpr const char* kName = "com.spdtest.buffs.PlainTestBuff";
    const char* javaClassName() const override { return kName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kName) == 0 || Buff::isInstanceOf(n);
    }
    // The fake class name, then Buff's real chain. The baked tables do not
    // know the fake name -- that IS the miss path the test pins.
    const messages::MessageClass* messageClass() const override {
        static const messages::MessageClass chain{kName,
                                                  Buff::messageClass()};
        return &chain;
    }
};

// The flavour buff: exposes the protected time math the tests drive it with.
class FlavourTestBuff : public FlavourBuff {
public:
    static constexpr const char* kName =
        "com.spdtest.buffs.FlavourTestBuff";
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kName) == 0 || FlavourBuff::isInstanceOf(n);
    }
    const char* javaClassName() const override { return kName; }

    using Actor::postpone;
    using Actor::spend;
};

// The counter buff: registered so the bundle round-trip goes through
// newInstance() exactly like a real save, and exposes the protected time
// math for the prolong/count factory tests.
class CounterTestBuff : public CounterBuff {
public:
    static constexpr const char* kName =
        "com.spdtest.buffs.CounterTestBuff";
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kName) == 0 || CounterBuff::isInstanceOf(n);
    }
    const char* javaClassName() const override { return kName; }

    using Actor::postpone;
    using Actor::spend;
};

// A two-level hierarchy for the exact-vs-assignable queries.
class ParentTestBuff : public Buff {
public:
    static constexpr const char* kName =
        "com.spdtest.buffs.ParentTestBuff";
    const char* javaClassName() const override { return kName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kName) == 0 || Buff::isInstanceOf(n);
    }
};

class ChildTestBuff : public ParentTestBuff {
public:
    static constexpr const char* kName = "com.spdtest.buffs.ChildTestBuff";
    const char* javaClassName() const override { return kName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kName) == 0 || ParentTestBuff::isInstanceOf(n);
    }
};

// Contributes ParentTestBuff to its target's resistance table TWICE on
// purpose: the merge must dedup, so a Child effect halves exactly once.
class ResistantTestBuff : public Buff {
public:
    static constexpr const char* kName =
        "com.spdtest.buffs.ResistantTestBuff";
    ResistantTestBuff() {
        resistances_.add(spd::String(ParentTestBuff::kName));
        resistances_.add(spd::String(ParentTestBuff::kName));
    }
    const char* javaClassName() const override { return kName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kName) == 0 || Buff::isInstanceOf(n);
    }
};

class ImmuneTestBuff : public Buff {
public:
    static constexpr const char* kName = "com.spdtest.buffs.ImmuneTestBuff";
    ImmuneTestBuff() { immunities_.add(spd::String(ParentTestBuff::kName)); }
    const char* javaClassName() const override { return kName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kName) == 0 || Buff::isInstanceOf(n);
    }
};

// --- doubles for unported game classes: exact production names, because the
// --- gates they must trip are exact-class queries (Char::buff(name)).
const char* const kCleanseName =
    "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
    "PotionOfCleansing.Cleanse";
const char* const kAllyBuffName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kLostInventoryName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory";
const char* const kSpectatorFreezeName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
    "Challenge.SpectatorFreeze";

class CleanseLikeBuff : public Buff {
public:
    const char* javaClassName() const override { return kCleanseName; }
};

class AllyLikeBuff : public Buff {
public:
    static constexpr const char* kName = "com.spdtest.buffs.AllyLikeBuff";
    const char* javaClassName() const override { return kName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kAllyBuffName) == 0 ||
               std::strcmp(n, kName) == 0 || Buff::isInstanceOf(n);
    }
};

class LostInventoryLikeBuff : public Buff {
public:
    static constexpr const char* kName =
        "com.spdtest.buffs.LostInventoryLikeBuff";
    const char* javaClassName() const override { return kName; }
    bool isInstanceOf(const char* n) const override {
        return std::strcmp(n, kLostInventoryName) == 0 ||
               std::strcmp(n, kName) == 0 || Buff::isInstanceOf(n);
    }
};

class FreezeLikeBuff : public Buff {
public:
    const char* javaClassName() const override {
        return kSpectatorFreezeName;
    }
};

// --- doubles for the text layer: the baked English tables only know
// --- production class names, so each presents a real game class (and its
// --- real superclass chain) to Messages. None is registered: no save ever
// --- names them.

// EnhancedRings extends FlavourBuff in Java; its desc is the shortest real
// flavour description with a single %s, the countdown dispTurns() fills.
class EnhancedRingsLikeBuff : public FlavourBuff {
public:
    static constexpr const char* kName =
        "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.EnhancedRings";
    const char* javaClassName() const override { return kName; }
    const messages::MessageClass* messageClass() const override {
        static const messages::MessageClass chain{
            kName, FlavourBuff::messageClass()};
        return &chain;
    }
    using Actor::spend;
};

// Blindness extends FlavourBuff in Java and has a real non-empty heromsg.
class BlindnessLikeBuff : public FlavourBuff {
public:
    static constexpr const char* kName =
        "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
    const char* javaClassName() const override { return kName; }
    const messages::MessageClass* messageClass() const override {
        static const messages::MessageClass chain{
            kName, FlavourBuff::messageClass()};
        return &chain;
    }
};

namespace {

// The registry fixtures: only classes registered here can be rebuilt by
// Bundle::getCollection() during restoreFromBundle.
const bool kFlavourRegistered =
    SPD_REGISTER_CLASS(FlavourTestBuff::kName, FlavourTestBuff);
const bool kCounterRegistered =
    SPD_REGISTER_CLASS(CounterTestBuff::kName, CounterTestBuff);
const bool kPlainRegistered =
    SPD_REGISTER_CLASS(PlainTestBuff::kName, PlainTestBuff);
const bool kParentRegistered =
    SPD_REGISTER_CLASS(ParentTestBuff::kName, ParentTestBuff);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

// ---------------------------------------------------------------------------
// Aliases shared by the checks below.
// ---------------------------------------------------------------------------

namespace {

namespace actors = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    actors;
namespace buffs = spd::game::com::shatteredpixel::shatteredpixeldungeon::
    actors::buffs;
namespace ui = spd::game::com::shatteredpixel::shatteredpixeldungeon::ui;

using actors::Actor;
using actors::BuffTestChar;
using buffs::AllyLikeBuff;
using buffs::BlindnessLikeBuff;
using buffs::Buff;
using buffs::ChildTestBuff;
using buffs::CleanseLikeBuff;
using buffs::CounterBuff;
using buffs::CounterTestBuff;
using buffs::EnhancedRingsLikeBuff;
using buffs::FlavourBuff;
using buffs::FlavourTestBuff;
using buffs::FreezeLikeBuff;
using buffs::ImmuneTestBuff;
using buffs::LostInventoryLikeBuff;
using buffs::ParentTestBuff;
using buffs::PlainTestBuff;
using buffs::ResistantTestBuff;
using messages::Messages;

// ---------------------------------------------------------------------------
// 1. Defaults.
// ---------------------------------------------------------------------------
void testDefaults() {
    const auto b = std::make_shared<PlainTestBuff>();
    check(b->actPriority() == Actor::BUFF_PRIO,
          "Buff's instance initializer sets BUFF_PRIO");
    check(b->icon() == ui::BuffIndicator::NONE, "icon() default is NONE");
    check(b->iconFadePercent() == 0.0f, "iconFadePercent() default is 0");
    check(b->iconTextDisplay().isEmpty(), "iconTextDisplay() default is empty");
    check(b->buffObject() == 0, "buffObject() default is 0 (no object field)");
    check(b->target == nullptr, "target starts null");
    check(!b->announced && b->type == Buff::buffType::NEUTRAL,
          "announced false, type NEUTRAL");

    // Java's default act(): diactivate + true.
    check(b->act(), "Buff::act returns true");
    checkBits(b->cooldown(), FLT_MAX, "Buff::act diactivates (parks at max)");

    // mnemonicExtended: only written when true, only read when present.
    {
        spd::Bundle empty;
        b->restoreFromBundle(empty);
        check(!b->mnemonicExtended, "missing key restores false");
        b->storeInBundle(empty);
        check(!empty.contains("mnemonic_extended"),
              "false writes no mnemonic_extended key");
    }
    {
        b->mnemonicExtended = true;
        spd::Bundle saved;
        b->storeInBundle(saved);
        check(saved.contains("mnemonic_extended"),
              "true writes the mnemonic_extended key");
        b->mnemonicExtended = false;
        b->restoreFromBundle(saved);
        check(b->mnemonicExtended, "true restores true");
    }
}

// ---------------------------------------------------------------------------
// 2. attach/detach.
// ---------------------------------------------------------------------------
void testAttachDetach() {
    Actor::clear();
    const auto ch = std::make_shared<BuffTestChar>();
    const auto b1 = std::make_shared<PlainTestBuff>();
    check(b1->attachTo(*ch), "attachTo succeeds");
    check(b1->target == ch.get(), "attachTo sets target");
    check(ch->buff(PlainTestBuff::kName) == b1, "attachTo inserts into the set");

    // A second instance of the same class is a distinct set element (Java's
    // LinkedHashSet keys on identity, shared_ptr keys on the pointer).
    const auto b2 = std::make_shared<PlainTestBuff>();
    check(b2->attachTo(*ch), "second instance attaches too");
    check(ch->buffs().size() == 2, "both instances live in the set");

    b1->detach();
    check(ch->buff(PlainTestBuff::kName) == b2,
          "detach removed exactly b1 (b2 remains)");
    check(b1->target == ch.get(),
          "detach does NOT null target (Java :84-86)");
}

// ---------------------------------------------------------------------------
// 3. resist()/isImmune().
// ---------------------------------------------------------------------------
void testResistImmune() {
    Actor::clear();
    const auto ch = std::make_shared<BuffTestChar>();
    const auto resistant = std::make_shared<ResistantTestBuff>();
    check(resistant->attachTo(*ch), "resistant buff attaches");

    const ChildTestBuff child;
    checkBits(ch->resist(child), 0.5f,
              "duplicate resistance entries halve exactly once");
    const PlainTestBuff plain;
    checkBits(ch->resist(plain), 1.0f,
              "unrelated effect is not resisted");

    // The char's own table joins the same merge.
    ch->addResistance(ParentTestBuff::kName);
    checkBits(ch->resist(child), 0.5f,
              "char table and buff table dedup to one halving");
    ch->addResistance(PlainTestBuff::kName);
    checkBits(ch->resist(child), 0.5f, "child still only matches the parent");
    checkBits(ch->resist(plain), 0.5f, "plain now matches its own entry");

    // Immunity: same merge, but boolean.
    check(!ch->isImmune(child), "no immunity yet");
    const auto immune = std::make_shared<ImmuneTestBuff>();
    check(immune->attachTo(*ch), "immune buff attaches");
    check(ch->isImmune(child), "child is immune via the parent entry");
    check(!ch->isImmune(plain), "plain is not immune");

    ch->addImmunity(PlainTestBuff::kName);
    check(ch->isImmune(plain), "char's own immunity table is consulted");
}

// ---------------------------------------------------------------------------
// 4. Scheduler interplay.
// ---------------------------------------------------------------------------
void testSchedulerInterplay() {
    Actor::clear();
    {
        const auto ch = std::make_shared<BuffTestChar>();
        const auto b1 = std::make_shared<PlainTestBuff>();
        check(b1->attachTo(*ch), "attachTo on an unscheduled char succeeds");
        check(Actor::all().isEmpty(),
              "unscheduled char: the buff joins the set only (Java :1235)");

        Actor::add(ch);
        check(Actor::all().size() == 2,
              "Actor::add(char) schedules the char and its buffs");
        check(Actor::chars().size() == 1, "the char joins chars()");

        const auto b2 = std::make_shared<PlainTestBuff>();
        check(b2->attachTo(*ch), "attachTo on a scheduled char succeeds");
        check(Actor::all().contains(b2),
              "scheduled char: add schedules the buff immediately");

        check(b1->act(), "buff act returns true");
        checkBits(b1->cooldown(), FLT_MAX,
                  "act diactivates: parked at FLT_MAX, not removed");
        check(Actor::all().contains(b1), "diactivated buff stays scheduled");

        b2->detach();
        check(!Actor::all().contains(b2), "detach removes the buff");
        check(ch->buffs().size() == 1, "detach removes it from the set too");

        Actor::remove(ch);
        check(Actor::all().isEmpty(),
              "removing the char detaches every buff (Char::onRemove)");
        check(ch->buffs().isEmpty(), "the set is empty after the char is removed");
    }

    // The char's own buff snapshot is a copy: mutating it changes nothing.
    Actor::clear();
    {
        const auto ch = std::make_shared<BuffTestChar>();
        const auto b = std::make_shared<PlainTestBuff>();
        ch->add(b);
        auto snapshot = ch->buffs();
        snapshot.remove(b);
        check(ch->buff(PlainTestBuff::kName) == b,
              "buffs() returns a copy (Java :1183-1185)");
    }
}

// ---------------------------------------------------------------------------
// 5. type/announced gating.
// ---------------------------------------------------------------------------
void testTypeAnnouncedGating() {
    Actor::clear();
    {
        const auto ch = std::make_shared<BuffTestChar>();
        const auto b = std::make_shared<PlainTestBuff>();
        b->announced = true;
        b->type = Buff::buffType::NEGATIVE;
        // sprite == null: Java's announce block (:1237) cannot run, and the
        // headless port has no sprite path at all, so add is a plain insert.
        check(ch->add(b), "announced NEGATIVE buff adds while sprite is null");
        check(ch->buff(PlainTestBuff::kName) == b, "it is in the set");
        check(b->announced && b->type == Buff::buffType::NEGATIVE,
              "announced/type survive as state");
    }

    // The Cleansed gate (:1222-1228).
    Actor::clear();
    {
        const auto ch = std::make_shared<BuffTestChar>();
        const auto cleanse = std::make_shared<CleanseLikeBuff>();
        check(cleanse->attachTo(*ch), "Cleanse double attaches");

        const auto negative = std::make_shared<PlainTestBuff>();
        negative->type = Buff::buffType::NEGATIVE;
        check(!ch->add(negative), "Cleansed refuses a NEGATIVE buff");
        check(ch->buff(PlainTestBuff::kName) == nullptr,
              "the refused buff is not in the set");

        const auto positive = std::make_shared<PlainTestBuff>();
        positive->type = Buff::buffType::POSITIVE;
        check(ch->add(positive), "Cleansed allows POSITIVE");

        const auto neutral = std::make_shared<PlainTestBuff>();
        neutral->type = Buff::buffType::NEUTRAL;
        check(ch->add(neutral), "Cleansed allows NEUTRAL");

        const auto ally = std::make_shared<AllyLikeBuff>();
        ally->type = Buff::buffType::NEGATIVE;
        check(ch->add(ally), "Cleansed allows an AllyBuff");

        const auto lost = std::make_shared<LostInventoryLikeBuff>();
        lost->type = Buff::buffType::NEGATIVE;
        check(ch->add(lost), "Cleansed allows a LostInventory");
    }

    // The SpectatorFreeze gate (:1230-1232) needs sprite != null, so headless
    // it must stay dormant: a frozen char can still take buffs.
    Actor::clear();
    {
        const auto ch = std::make_shared<BuffTestChar>();
        const auto freeze = std::make_shared<FreezeLikeBuff>();
        check(freeze->attachTo(*ch), "SpectatorFreeze double attaches");
        const auto b = std::make_shared<PlainTestBuff>();
        check(ch->add(b),
              "sprite null: the freeze gate is skipped, exactly like Java's "
              "'game is loaded' condition");
    }
}

// ---------------------------------------------------------------------------
// 6. Registry round-trip through Bundle text.
// ---------------------------------------------------------------------------
void testRegistryRoundTrip() {
    Actor::clear();
    {
        const auto ch = std::make_shared<BuffTestChar>();
        ch->pos = 7;
        ch->previousPos = 3;
        ch->HP = 11;
        ch->HT = 20;

        const auto flav = Buff::append<FlavourTestBuff>(
            ch, FlavourTestBuff::kName);
        flav->spend(2.5f);
        flav->mnemonicExtended = true;

        const auto counter = Buff::append<CounterTestBuff>(
            ch, CounterTestBuff::kName);
        counter->countUp(0.1f);
        counter->countUp(0.1f);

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

        const auto ch2 = std::make_shared<BuffTestChar>();
        ch2->restoreFromBundle(reread);
        check(ch2->pos == 7 && ch2->previousPos == 3 && ch2->HP == 11 &&
                  ch2->HT == 20,
              "POS/PREV_POS/HP/HT restore");

        const spd::Ref<Buff> flav2 = ch2->buff(FlavourTestBuff::kName);
        check(flav2 != nullptr, "FlavourBuff restored by registry name");
        check(flav2->target == ch2.get(),
              "the restored buff is reattached to the NEW char");
        checkBits(flav2->cooldown(), 2.5f, "buff time restored bit-exactly");
        check(static_cast<FlavourTestBuff*>(flav2.get())->mnemonicExtended,
              "mnemonic_extended restored");

        const spd::Ref<Buff> counter2 = ch2->buff(CounterTestBuff::kName);
        check(counter2 != nullptr, "CounterBuff restored by registry name");
        const float expected = 0.1f + 0.1f;
        checkBits(static_cast<CounterTestBuff*>(counter2.get())->count(),
                  expected, "counter restored bit-exactly");
    }
}

// ---------------------------------------------------------------------------
// 7. FlavourBuff countdown.
// ---------------------------------------------------------------------------
void testFlavourCountdown() {
    Actor::clear();
    {
        const auto ch = std::make_shared<BuffTestChar>();
        const auto f = Buff::append<FlavourTestBuff>(
            ch, FlavourTestBuff::kName);
        f->spend(2.5f);

        checkBits(f->cooldown(), 2.5f, "cooldown is the spent time");
        checkBits(f->visualcooldown(), 3.5f, "visualcooldown is cooldown+1");
        checkStr(f->iconTextDisplay(), "3",
                 "iconTextDisplay truncates visualcooldown to int");

        f->spend(2.25f);
        checkBits(f->cooldown(), 4.75f, "spend accumulates");
        checkStr(f->iconTextDisplay(), "5", "icon text saturating cast");

        check(f->act(), "FlavourBuff::act returns true");
        check(ch->buff(FlavourTestBuff::kName) == nullptr,
              "FlavourBuff::act detaches (the expiry)");
        check(!Actor::all().contains(f), "and leaves the scheduler");
    }

    // desc() against the REAL baked English tables: EnhancedRings extends
    // FlavourBuff in Java, and its desc ends with the %s countdown that
    // dispTurns() fills from decimalFormat("#.##", visualcooldown()).
    {
        const auto f = std::make_shared<EnhancedRingsLikeBuff>();
        f->spend(2.5f);
        checkStr(f->desc(),
                 "The Rogue's recently used artifact is empowering his rings, "
                 "granting them +1 level.\n\nTurns remaining: 3.5.",
                 "desc formats dispTurns() == decimalFormat(visualcooldown)");
        f->spend(2.25f);
        checkStr(f->desc(),
                 "The Rogue's recently used artifact is empowering his rings, "
                 "granting them +1 level.\n\nTurns remaining: 5.75.",
                 "countdown keeps two decimals");
    }
}

// ---------------------------------------------------------------------------
// 8. CounterBuff float bit-exactness.
// ---------------------------------------------------------------------------
void testCounterBuffBits() {
    const auto c = std::make_shared<CounterTestBuff>();
    checkBits(c->count(), 0.0f, "fresh counter is 0");

    c->countUp(0.1f);
    checkBits(c->count(), 0.1f, "one increment");
    c->countUp(0.1f);
    checkBits(c->count(), 0.2f, "0.1f + 0.1f is exactly 0.2f");
    c->countUp(0.1f);
    // 0.2f + 0.1f rounds to 0x3e99999a, NOT to 0.3f's neighbour-free decimal
    // ideal: the point is that no rounding/reassociation is inserted.
    check(bits(c->count()) == 0x3e99999a,
          "0.1f + 0.1f + 0.1f keeps IEEE left-to-right accumulation");

    c->countDown(0.1f);
    // 0x3e99999a - 0x3dcccccd is exactly HALF an ulp above 0.2f, so IEEE
    // round-to-nearest-even lands on 0x3e4cccce (even mantissa), not 0.2f.
    const float afterDown = c->count();
    check(bits(afterDown) == 0x3e4cccce,
          "countDown is plain subtraction (ties to even)");

    // Exactly-representable inverses cancel bit-exactly.
    const auto exact = std::make_shared<CounterTestBuff>();
    exact->countUp(0.5f);
    exact->countDown(0.5f);
    checkBits(exact->count(), 0.0f, "exact inverses cancel");

    // Save/restore: unconditional "count" key, bit-exact float.
    spd::Bundle b;
    c->storeInBundle(b);
    check(b.contains("count"), "count is always written");
    const auto c2 = std::make_shared<CounterTestBuff>();
    c2->restoreFromBundle(b);
    checkBits(c2->count(), afterDown, "count restores bit-exactly");

    // A missing key reads 0f, Java's opt-style getFloat.
    spd::Bundle empty;
    const auto c3 = std::make_shared<CounterTestBuff>();
    c3->countUp(5.0f);
    c3->restoreFromBundle(empty);
    checkBits(c3->count(), 0.0f, "missing count restores 0f");
}

// ---------------------------------------------------------------------------
// 9. The static factory family.
// ---------------------------------------------------------------------------
void testFactories() {
    Actor::clear();
    {
        const auto ch = std::make_shared<BuffTestChar>();

        // append always makes a fresh instance; affect reuses the exact one.
        const auto a1 = Buff::append<PlainTestBuff>(
            ch, PlainTestBuff::kName);
        const auto a2 = Buff::append<PlainTestBuff>(
            ch, PlainTestBuff::kName);
        check(a1 != a2, "append creates a fresh instance every call");
        check(ch->buffs().size() == 2, "both appends are attached");

        const auto f1 = Buff::affect<PlainTestBuff>(
            ch, PlainTestBuff::kName);
        check(f1 == a1, "affect returns the first exact-class instance");
        const auto f2 = Buff::affect<PlainTestBuff>(
            ch, PlainTestBuff::kName);
        check(f2 == f1, "affect never duplicates");

        // affect is EXACT: a child does not satisfy a parent request.
        const auto child = std::make_shared<ChildTestBuff>();
        check(child->attachTo(*ch), "child attaches");
        const auto parentAffect = Buff::affect<ParentTestBuff>(
            ch, ParentTestBuff::kName);
        check(parentAffect != child,
              "affect(parent) does not reuse an attached child (exact query)");
        check(parentAffect != nullptr, "affect(parent) appended a parent");

        // The duration overloads spend duration*resist (1.0 here).
        const auto flav = Buff::append<FlavourTestBuff>(
            ch, FlavourTestBuff::kName, 3.0f);
        checkBits(flav->cooldown(), 3.0f, "append(duration) spends it");
        const auto flav2 = Buff::affect<FlavourTestBuff>(
            ch, FlavourTestBuff::kName, 2.0f);
        check(flav2 == flav, "affect(duration) reused the instance");
        checkBits(flav2->cooldown(), 5.0f, "and spent on top");

        // prolong only ever pushes forward.
        Buff::prolong<FlavourTestBuff>(ch, FlavourTestBuff::kName, 1.0f);
        checkBits(flav->cooldown(), 5.0f, "prolong never pulls backward");
        Buff::prolong<FlavourTestBuff>(ch, FlavourTestBuff::kName, 10.0f);
        checkBits(flav->cooldown(), 10.0f, "prolong postpones to now+duration");

        // count accumulates on the affected counter.
        const auto cnt = Buff::count<CounterTestBuff>(
            ch, CounterTestBuff::kName, 1.5f);
        checkBits(cnt->count(), 1.5f, "count adds");
        Buff::count<CounterTestBuff>(ch, CounterTestBuff::kName, 2.0f);
        checkBits(cnt->count(), 3.5f, "count reuses and accumulates");

        // detach(target, class) removes every ASSIGNABLE buff.
        check(ch->buff(ParentTestBuff::kName) != nullptr,
              "parent is attached before detach");
        check(ch->buff(ChildTestBuff::kName) != nullptr,
              "child is attached before detach");
        Buff::detach(ch, ParentTestBuff::kName);
        check(ch->buff(ParentTestBuff::kName) == nullptr,
              "detach removed the parent");
        check(ch->buff(ChildTestBuff::kName) == nullptr,
              "detach removed the assignable child too");
        check(ch->buff(PlainTestBuff::kName) != nullptr,
              "unrelated buffs survive detach");
    }
}

// ---------------------------------------------------------------------------
// 10. The Messages surface against the real baked English tables.
// ---------------------------------------------------------------------------
void testMessages() {
    // A test class name the baked tables do not know: every link of the
    // chain misses, so the lookup is NO_TEXT_FOUND (never an empty string).
    const auto b = std::make_shared<PlainTestBuff>();
    checkStr(b->name(), Messages::NO_TEXT_FOUND,
             "unknown class name resolves nothing");
    checkStr(b->desc(), Messages::NO_TEXT_FOUND,
             "desc miss is NO_TEXT_FOUND too");

    // Buff itself has an EMPTY heromsg entry in actors.properties, inherited
    // by every buff: an empty translation comes back as "" -- NO_TEXT_FOUND
    // is reserved for a miss, and Java's null branch is unrepresentable, so
    // callers test isEmpty() (Buff.h).
    checkStr(b->heroMessage(), "",
             "empty heromsg entry returns the empty String");

    // A real buff resolves name and desc from the tables.
    const auto rings = std::make_shared<EnhancedRingsLikeBuff>();
    checkStr(rings->name(), "enhanced rings", "real name entry resolves");
    checkStr(rings->desc(),
             "The Rogue's recently used artifact is empowering his rings, "
             "granting them +1 level.\n\nTurns remaining: 1.",
             "real desc entry, countdown at visualcooldown() == 1");

    // A real non-empty heromsg.
    const auto blind = std::make_shared<BlindnessLikeBuff>();
    checkStr(blind->heroMessage(), "You are blinded!",
             "real heromsg entry resolves");

    // Placeholder formatting is String.format: the same template with an
    // already-formatted countdown.
    checkStr(Messages::format("Turns remaining: %s.",
                              Messages::decimalFormat("#.##", 2.5)),
             "Turns remaining: 2.5.", "format substitutes %s");

    // decimalFormat("#.##"): exact-expansion rounding, half-even on ties.
    checkStr(Messages::decimalFormat("#.##", 2.675), "2.67",
             "2.675 rounds down (exact double is below the tie)");
    checkStr(Messages::decimalFormat("#.##", 2.125), "2.12",
             "2.125 is an exact tie -> half-even keeps 2");
    checkStr(Messages::decimalFormat("#.##", 0.005), "0.01",
             "0.005's exact double is above the tie -> rounds up");
    checkStr(Messages::decimalFormat("#.##", 999.995), "1000",
             "999.995 rounds up across the integer part");
    checkStr(Messages::decimalFormat("#.##", -1e-9), "-0",
             "tiny negatives keep the sign (Java prints -0)");
    checkStr(Messages::decimalFormat("#.##", 2.0), "2",
             "trailing zeros and the point are stripped");
    checkStr(Messages::decimalFormat("#.##", 2.5), "2.5",
             "one fraction digit is kept");
}

}  // namespace

int main() {
    testDefaults();
    testAttachDetach();
    testResistImmune();
    testSchedulerInterplay();
    testTypeAnnouncedGating();
    testRegistryRoundTrip();
    testFlavourCountdown();
    testCounterBuffBits();
    testFactories();
    testMessages();

    if (g_failures != 0) {
        std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
        return 1;
    }
    std::printf("all %d buff checks passed\n", g_checks);
    return 0;
}

