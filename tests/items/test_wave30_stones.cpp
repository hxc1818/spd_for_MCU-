// Headless test for Wave 30B: all twelve hand-ported runestones.
//
// WHAT THIS PINS
//   * identity/registry: every stone resolves by its JVM binary name, its
//     javaClassName()/isInstanceOf()/Messages chain is right, and the two
//     nested buffs (StoneOfAggression$Aggression,
//     StoneOfIntuition$IntuitionUseTracker) are registered too;
//   * the Java defaults: stackable, identified, not upgradable, THROW (USE for
//     the four InventoryStones), unique only on StoneOfEnchantment,
//     value()/energyVal() 15/3 (30/5 for Augmentation and Enchantment), and
//     preferredBag = Belongings$Backpack exactly where Java sets it;
//   * real effects:
//       - StoneOfBlast damages the char in range through Bomb::ConjuredBomb;
//       - StoneOfBlink's throwPos/onThrow adjust around an occupied cell, then
//         teleport the hero to the free cell before it;
//       - StoneOfClairvoyance maps and discovers a secret cell;
//       - StoneOfDeepSleep puts a Mob to magical sleep;
//       - StoneOfFear gives Terror to a non-ally, with object = hero id;
//       - StoneOfFlock spawns sheep within two steps, skipping pits;
//       - StoneOfAggression attaches its nested Aggression buff (and skips a
//         BOSS), whose identity/icon/detach are checked;
//       - StoneOfShock on an empty area is a safe no-hit pass;
//       - StoneOfDetectMagic::usableOnItem is the real predicate;
//       - StoneOfIntuition::usableOnItem for unknown potions/scrolls/rings
//         and desc()'s break_info/break_warn switch;
//   * a Bundle round trip for all twelve through the registry.
//
// FATAL GUARDS (each re-executed in a child, see runParent): the bodies that
// must refuse instead of silently dropping a Java effect --
//   detect-select, enchant-usable, enchant-select (weapon/armor/other),
//   augment-usable, augment-select, augment-apply (weapon/armor),
//   intuition-select, shock-hit.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
// Ring.h redeclares its nested RingBuff once (a pre-existing header warning
// this test cannot fix); silence it so the test stays -Wall -Wextra clean.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wredeclared-class-member"
#endif
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/generated_stones.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blazing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/utils/Random.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace stones = spdn::items::stones;
namespace items = spdn::items;
namespace actors = spdn::actors;
namespace mobs = actors::mobs;
namespace hero = actors::hero;
namespace levels = spdn::levels;
namespace buffs = actors::buffs;
namespace messages = spdn::messages;
namespace watabou = spd::game::com::watabou::utils;

const char* const kPrefix =
    "com.shatteredpixel.shatteredpixeldungeon.items.stones.";

const char* const kRunestoneName =
    "com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone";
const char* const kInventoryStoneName =
    "com.shatteredpixel.shatteredpixeldungeon.items.stones.InventoryStone";
const char* const kItemName =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kBackpackName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$Backpack";

const char* const kAggressionBuff =
    "com.shatteredpixel.shatteredpixeldungeon.items.stones."
    "StoneOfAggression$Aggression";
const char* const kIntuitionTracker =
    "com.shatteredpixel.shatteredpixeldungeon.items.stones."
    "StoneOfIntuition$IntuitionUseTracker";

const char* const kMagicalSleep =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSleep";
const char* const kTerror =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kSheep =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Sheep";

const char* const kExpected[] = {
    "StoneOfAggression",   "StoneOfAugmentation", "StoneOfBlast",
    "StoneOfBlink",        "StoneOfClairvoyance", "StoneOfDeepSleep",
    "StoneOfDetectMagic",  "StoneOfEnchantment",  "StoneOfFear",
    "StoneOfFlock",        "StoneOfIntuition",    "StoneOfShock",
};

const char* const kInventory[] = {"StoneOfAugmentation", "StoneOfDetectMagic",
                                  "StoneOfEnchantment", "StoneOfIntuition"};

bool isInventory(const std::string& name) {
    for (const char* n : kInventory) {
        if (name == n) return true;
    }
    return false;
}

bool isValueOverride(const std::string& name) {
    return name == "StoneOfAugmentation" || name == "StoneOfEnchantment";
}

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
    ++g_checks;
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what.c_str());
        ++g_failures;
    }
}

void checkEq(long long got, long long want, const std::string& what) {
    ++g_checks;
    if (got != want) {
        std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what.c_str(),
                     got, want);
        ++g_failures;
    }
}

bool contains(const spd::String& haystack, const spd::String& needle) {
    return haystack.str().find(needle.str()) != std::string::npos;
}

// ---------------------------------------------------------------------------
// Level / world scaffolding (the test_wave28_bombs shape)
// ---------------------------------------------------------------------------

class TestLevel : public levels::Level {
public:
    const char* javaClassName() const override {
        return "com.shatteredpixel.shatteredpixeldungeon.levels."
               "TestWave30StoneLevel";
    }

    bool build() override { return true; }
    void createMobs() override {}
    void createItems() override {}
};

actors::Char* heroAsChar() {
    return spdn::Dungeon::hero.get();
}

// Saves/restores every Dungeon static a case touches. Actor::clear() also
// makes findChar()/the scheduler deterministic per case.
struct WorldScope {
    spd::Ref<levels::Level> oldLevel;
    spd::Ref<hero::Hero> oldHero;
    int32_t oldDepth;
    spdn::scenes::GameScene* oldScene;

    WorldScope()
        : oldLevel(spdn::Dungeon::level),
          oldHero(spdn::Dungeon::hero),
          oldDepth(spdn::Dungeon::depth),
          oldScene(spdn::scenes::GameScene::scene) {
        actors::Actor::clear();
        spdn::Dungeon::level = nullptr;
        spdn::Dungeon::hero = nullptr;
        spdn::Dungeon::depth = 1;
        spdn::Dungeon::setHeroCharProvider(nullptr);
        spdn::Dungeon::setObserveHookForTest(nullptr);
        spdn::scenes::GameScene::scene = nullptr;
    }

    ~WorldScope() {
        actors::Actor::clear();
        spdn::Dungeon::level = oldLevel;
        spdn::Dungeon::hero = oldHero;
        spdn::Dungeon::depth = oldDepth;
        spdn::Dungeon::setHeroCharProvider(nullptr);
        spdn::Dungeon::setObserveHookForTest(nullptr);
        spdn::scenes::GameScene::scene = oldScene;
    }
};

spd::Ref<TestLevel> installLevel(int w = 9, int h = 9) {
    const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
    level->setSize(w, h);
    for (int32_t& tile : level->map) {
        tile = levels::Terrain::EMPTY;
    }
    level->buildFlagMaps();
    level->cleanWalls();
    spdn::Dungeon::level = level;
    return level;
}

spd::Ref<hero::Hero> installHero(int pos = 40) {
    const spd::Ref<hero::Hero> h = spd::makeRef<hero::Hero>();
    h->pos = pos;
    spdn::Dungeon::hero = h;
    spdn::Dungeon::setHeroCharProvider(&heroAsChar);
    return h;
}

// Dungeon.observe() is a loud stub; teleporting a hero reaches it. Tests that
// teleport install a recording no-op, exactly like the observe tests do.
int g_observeCalls = 0;
void countObserve() {
    ++g_observeCalls;
}

template <class T>
spd::Ref<T> addMob(int pos, int hp) {
    const spd::Ref<T> mob = spd::makeRef<T>();
    mob->pos = pos;
    mob->HP = hp;
    mob->HT = hp;
    actors::Actor::add(mob);
    return mob;
}

class BossRat : public mobs::Rat {
public:
    BossRat() { properties_.add(actors::Char::Property::BOSS); }
};

// Exposes InventoryStone's protected preferredBag without touching it.
template <class T>
class BagProbe : public T {
public:
    const spd::Class* bag() const { return this->preferredBag; }
};

// ---------------------------------------------------------------------------
// Identity, defaults and values
// ---------------------------------------------------------------------------

std::vector<std::string> messageChain(const messages::MessageClass* c) {
    std::vector<std::string> chain;
    while (c != nullptr) {
        chain.push_back(c->name);
        c = c->superclass;
    }
    return chain;
}

bool chainContains(const std::vector<std::string>& chain, const char* name) {
    for (const std::string& s : chain) {
        if (s == name) return true;
    }
    return false;
}

void testIdentityAndDefaults() {
    for (const char* name : kExpected) {
        const std::string binary = std::string(kPrefix) + name;
        const std::string ctx = binary;

        check(spd::findClass(binary.c_str()) != nullptr,
              ctx + ": registry resolves the binary name");
        spd::Bundlable* const raw = spd::newInstance(binary.c_str());
        check(raw != nullptr, ctx + ": newInstance");
        if (raw == nullptr) continue;
        const spd::Ref<stones::Runestone> stone(
            static_cast<stones::Runestone*>(raw));

        check(std::string(stone->javaClassName()) == binary,
              ctx + ": javaClassName");
        check(stone->isInstanceOf(binary.c_str()),
              ctx + ": isInstanceOf itself");
        check(stone->isInstanceOf(kRunestoneName),
              ctx + ": isInstanceOf Runestone");
        check(stone->isInstanceOf(kItemName), ctx + ": isInstanceOf Item");
        check(stone->isInstanceOf(kInventoryStoneName) == isInventory(name),
              ctx + ": InventoryStone in the chain only when Java extends it");

        const std::vector<std::string> chain =
            messageChain(stone->messageClass());
        check(!chain.empty() && chain[0] == binary,
              ctx + ": messageClass starts at itself");
        check(chainContains(chain, kRunestoneName),
              ctx + ": chain has Runestone");
        check(chainContains(chain, kItemName), ctx + ": chain has Item");
        check(chainContains(chain, "java.lang.Object"),
              ctx + ": chain ends at Object");

        check(stone->stackable, ctx + ": stackable");
        check(stone->isIdentified(), ctx + ": identified");
        check(!stone->isUpgradable(), ctx + ": not upgradable");
        check(stone->unique == (std::string(name) == "StoneOfEnchantment"),
              ctx + ": unique exactly where Java sets it");

        if (isInventory(name)) {
            check(stone->defaultAction().equals("USE"),
                  ctx + ": InventoryStone default USE");
        } else {
            check(stone->defaultAction().equals("THROW"),
                  ctx + ": Runestone default THROW");
        }

        if (isValueOverride(name)) {
            checkEq(stone->value(), 30, ctx + ": value 30");
            checkEq(stone->energyVal(), 5, ctx + ": energy 5");
        } else {
            checkEq(stone->value(), 15, ctx + ": value 15");
            checkEq(stone->energyVal(), 3, ctx + ": energy 3");
        }
    }

    // Nested buffs are concrete classes the registry can build.
    check(spd::findClass(kAggressionBuff) != nullptr,
          "StoneOfAggression$Aggression is registered");
    check(spd::findClass(kIntuitionTracker) != nullptr,
          "StoneOfIntuition$IntuitionUseTracker is registered");
}

void testPreferredBag() {
    BagProbe<stones::StoneOfAugmentation> augmentation;
    BagProbe<stones::StoneOfDetectMagic> detect;
    BagProbe<stones::StoneOfEnchantment> enchant;
    BagProbe<stones::StoneOfIntuition> intuition;

    check(spd::findClass(kBackpackName) != nullptr,
          "Belongings$Backpack exists in the registry");
    check(augmentation.bag() == spd::findClass(kBackpackName),
          "StoneOfAugmentation: preferredBag is Backpack");
    check(detect.bag() == spd::findClass(kBackpackName),
          "StoneOfDetectMagic: preferredBag is Backpack");
    check(enchant.bag() == spd::findClass(kBackpackName),
          "StoneOfEnchantment: preferredBag is Backpack");
    check(intuition.bag() == nullptr,
          "StoneOfIntuition: Java sets no preferredBag");
}

// ---------------------------------------------------------------------------
// Real effects
// ---------------------------------------------------------------------------

void testBlast() {
    WorldScope world;
    installLevel();
    const spd::Ref<mobs::Rat> rat = addMob<mobs::Rat>(41, 1000);

    const spd::Ref<stones::StoneOfBlast> stone =
        spd::makeRef<stones::StoneOfBlast>();
    stone->activate(40);

    check(rat->HP < 1000, "StoneOfBlast damages the char in blast range");
}

void testBlink() {
    WorldScope world;
    // Level.insideMap() excludes the border row/column (Java :1570-1576) and
    // buildFlagMaps() forces that border solid, so a thrown-at char must sit
    // on an interior cell to be seen by Ballistica. 13 wide keeps cells 30-35
    // in one interior row (x 4..9), pinning the straight-line path below.
    installLevel(13, 9);
    const spd::Ref<hero::Hero> h = installHero(30);
    g_observeCalls = 0;
    spdn::Dungeon::setObserveHookForTest(&countObserve);
    (void)addMob<mobs::Rat>(35, 100);

    const spd::Ref<stones::StoneOfBlink> stone =
        spd::makeRef<stones::StoneOfBlink>();
    stone->setCurrent(h.get());

    checkEq(stone->throwPos(h.get(), 35), 35,
            "StoneOfBlink throwPos collides with the char");
    stone->onThrow(35);
    checkEq(h->pos, 34,
            "StoneOfBlink teleports the hero to the cell before the char");
    check(g_observeCalls >= 1, "StoneOfBlink teleport observes");
}

void testClairvoyance() {
    WorldScope world;
    const spd::Ref<TestLevel> level = installLevel();
    const int secretCell = 41;
    level->secret[secretCell] = 1;
    level->heroFOV[secretCell] = 0;

    const spd::Ref<stones::StoneOfClairvoyance> stone =
        spd::makeRef<stones::StoneOfClairvoyance>();
    stone->activate(40);

    check(level->mapped[secretCell] != 0,
          "StoneOfClairvoyance marks the cell mapped");
    check(level->secret[secretCell] == 0,
          "StoneOfClairvoyance discovers the secret cell");
}

void testDeepSleep() {
    WorldScope world;
    installLevel();
    const spd::Ref<mobs::Rat> rat = addMob<mobs::Rat>(41, 100);

    const spd::Ref<stones::StoneOfDeepSleep> stone =
        spd::makeRef<stones::StoneOfDeepSleep>();
    stone->activate(41);

    check(rat->buff(kMagicalSleep) != nullptr,
          "StoneOfDeepSleep puts a Mob to magical sleep");
    checkEq(rat->paralysed, 1,
            "MagicalSleep counted the sleep paralysis");

    // An empty cell is Java's null Actor.findChar: nothing happens.
    stone->activate(42);
    check(true, "StoneOfDeepSleep on an empty cell is a no-op");
}

void testFear() {
    WorldScope world;
    installLevel();
    const spd::Ref<hero::Hero> h = installHero(30);
    const spd::Ref<mobs::Rat> rat = addMob<mobs::Rat>(31, 100);
    const spd::Ref<mobs::Rat> ally = addMob<mobs::Rat>(32, 100);
    ally->alignment = actors::Char::Alignment::ALLY;

    const spd::Ref<stones::StoneOfFear> stone =
        spd::makeRef<stones::StoneOfFear>();
    stone->setCurrent(h.get());
    const int32_t heroId = h->id();

    stone->activate(31);
    const spd::Ref<buffs::Terror> terror =
        std::static_pointer_cast<buffs::Terror>(rat->buff(kTerror));
    check(terror != nullptr, "StoneOfFear attaches Terror to an enemy");
    if (terror != nullptr) {
        checkEq(terror->object, heroId, "Terror.object is the thrower's id");
    }

    stone->activate(32);
    check(ally->buff(kTerror) == nullptr,
          "StoneOfFear spares an ALLY char");
}

void testFlock() {
    WorldScope world;
    const spd::Ref<TestLevel> level = installLevel();
    level->pit[42] = 1;

    const spd::Ref<stones::StoneOfFlock> stone =
        spd::makeRef<stones::StoneOfFlock>();
    stone->activate(40);

    int sheepCount = 0;
    bool sheepAtCenter = false;
    bool sheepInPit = false;
    for (const spd::Ref<mobs::Mob>& mob : level->mobs) {
        if (std::strcmp(mob->javaClassName(), kSheep) != 0) continue;
        ++sheepCount;
        if (mob->pos == 40) sheepAtCenter = true;
        if (mob->pos == 42) sheepInPit = true;
    }
    check(sheepAtCenter, "StoneOfFlock spawns a sheep on the thrown cell");
    check(sheepCount > 1, "StoneOfFlock fills the surrounding cells");
    check(!sheepInPit, "StoneOfFlock never spawns a sheep in a pit");
}

void testAggression() {
    WorldScope world;
    installLevel();
    const spd::Ref<mobs::Rat> rat = addMob<mobs::Rat>(41, 100);
    const spd::Ref<BossRat> boss = addMob<BossRat>(42, 100);

    const spd::Ref<stones::StoneOfAggression> stone =
        spd::makeRef<stones::StoneOfAggression>();
    stone->activate(41);

    const spd::Ref<stones::StoneOfAggression::Aggression> aggression =
        std::static_pointer_cast<stones::StoneOfAggression::Aggression>(
            rat->buff(kAggressionBuff));
    check(aggression != nullptr, "StoneOfAggression attaches Aggression");
    if (aggression != nullptr) {
        check(aggression->type == buffs::Buff::buffType::NEGATIVE,
              "Aggression is NEGATIVE");
        check(aggression->announced, "Aggression is announced");
        checkEq(aggression->icon(), spdn::ui::BuffIndicator::TARGETED,
                "Aggression icon is TARGETED");
        const float fade = aggression->iconFadePercent();
        check(fade >= 0.0f && fade <= 1.0f, "Aggression fade is in [0, 1]");
    }

    stone->activate(42);
    check(boss->buff(kAggressionBuff) == nullptr,
          "StoneOfAggression skips a BOSS");

    // detach resets aggro and removes the buff.
    if (aggression != nullptr) {
        aggression->detach();
        check(rat->buff(kAggressionBuff) == nullptr,
              "Aggression::detach removes itself");
    }

    // A fresh buff has no target; detach refuses it loudly rather than
    // dereferencing null (covered by the NPE guard, not run here).
    const spd::Ref<stones::StoneOfAggression::Aggression> orphan =
        spd::makeRef<stones::StoneOfAggression::Aggression>();
    check(orphan->target == nullptr, "a fresh Aggression has no target");
}

void testShockWithoutHits() {
    WorldScope world;
    installLevel();

    const spd::Ref<stones::StoneOfShock> stone =
        spd::makeRef<stones::StoneOfShock>();
    // No chars in range -> hits stays 0, no recharge refusal.
    stone->activate(40);
    check(true, "StoneOfShock with no chars is a safe pass");
}

void testDetectMagic() {
    WorldScope world;
    installLevel();
    const spd::Ref<stones::StoneOfDetectMagic> stone =
        spd::makeRef<stones::StoneOfDetectMagic>();

    const spd::Ref<items::weapon::melee::Dagger> dagger =
        spd::makeRef<items::weapon::melee::Dagger>();
    check(stone->usableOnItem(*dagger),
          "DetectMagic accepts an unidentified equipable");

    dagger->levelKnown = true;
    dagger->cursedKnown = true;
    check(!stone->usableOnItem(*dagger),
          "DetectMagic rejects a fully identified item");

    const spd::Ref<items::Item> plain = spd::makeRef<items::Item>();
    check(!stone->usableOnItem(*plain),
          "DetectMagic rejects a non-equipable item");

    const spd::Ref<items::wands::WandOfMagicMissile> wand =
        spd::makeRef<items::wands::WandOfMagicMissile>();
    check(stone->usableOnItem(*wand), "DetectMagic accepts an unknown wand");
}

void testIntuition() {
    WorldScope world;
    installLevel();
    const spd::Ref<stones::StoneOfIntuition> stone =
        spd::makeRef<stones::StoneOfIntuition>();

    const spd::Ref<items::potions::PotionOfHealing> potion =
        spd::makeRef<items::potions::PotionOfHealing>();
    check(stone->usableOnItem(*potion), "Intuition accepts an unknown potion");
    potion->setKnown();
    check(!stone->usableOnItem(*potion), "Intuition rejects a known potion");

    const spd::Ref<items::scrolls::ScrollOfIdentify> scroll =
        spd::makeRef<items::scrolls::ScrollOfIdentify>();
    check(stone->usableOnItem(*scroll), "Intuition accepts an unknown scroll");
    scroll->setKnown();
    check(!stone->usableOnItem(*scroll), "Intuition rejects a known scroll");

    const spd::Ref<items::rings::Ring> ring =
        spd::makeRef<items::rings::Ring>();
    check(stone->usableOnItem(*ring), "Intuition accepts an unknown ring");
    ring->setKnown();
    check(!stone->usableOnItem(*ring), "Intuition rejects a known ring");

    const spd::Ref<items::Item> plain = spd::makeRef<items::Item>();
    check(!stone->usableOnItem(*plain),
          "Intuition rejects an item it cannot guess");

    // desc(): without a hero there is no break hint; with one, the tracker
    // switches break_info -> break_warn.
    const spd::String base = stone->desc();
    check(!contains(base, messages::Messages::get(stone->messageClass(),
                                                 "break_info")),
          "Intuition without a hero shows no break hint");

    const spd::Ref<hero::Hero> h = installHero(40);
    const spd::String before = stone->desc();
    check(contains(before, messages::Messages::get(stone->messageClass(),
                                                   "break_info")),
          "Intuition with a hero shows break_info");

    buffs::Buff::affect<stones::StoneOfIntuition::IntuitionUseTracker>(
        h, kIntuitionTracker);
    const spd::String after = stone->desc();
    check(contains(after, messages::Messages::get(stone->messageClass(),
                                                  "break_warn")),
          "Intuition with the tracker shows break_warn");

    const spd::Ref<stones::StoneOfIntuition::IntuitionUseTracker> tracker =
        std::static_pointer_cast<
            stones::StoneOfIntuition::IntuitionUseTracker>(
            h->buff(kIntuitionTracker));
    check(tracker != nullptr, "IntuitionUseTracker attached to the hero");
    if (tracker != nullptr) {
        check(tracker->revivePersists,
              "IntuitionUseTracker sets revivePersists");
        check(tracker->isInstanceOf(kIntuitionTracker),
              "IntuitionUseTracker isInstanceOf itself");
    }
}

// ---------------------------------------------------------------------------
// Bundle round trips
// ---------------------------------------------------------------------------

void testBundleRoundTrips() {
    for (const char* name : kExpected) {
        const std::string binary = std::string(kPrefix) + name;
        const std::string ctx = binary;

        spd::Bundlable* const raw = spd::newInstance(binary.c_str());
        check(raw != nullptr, ctx + ": newInstance for the round trip");
        if (raw == nullptr) continue;
        const spd::Ref<stones::Runestone> stone(
            static_cast<stones::Runestone*>(raw));
        stone->quantity(3);

        spd::Bundle saved;
        stone->storeInBundle(saved);
        const std::vector<std::string> wantKeys = {
            "quantity", "level", "levelKnown", "cursed", "cursedKnown",
            "kept_lost"};
        check(saved.getKeys() == wantKeys,
              ctx + ": Runestone adds no save keys");

        saved.putString("__className", binary.c_str());
        spd::Bundle parent;
        parent.putBundle("it", saved);
        spd::Bundlable* const restoredRaw = parent.get("it");
        check(restoredRaw != nullptr, ctx + ": Bundle.get restores it");
        if (restoredRaw == nullptr) continue;
        const spd::Ref<stones::Runestone> restored(
            static_cast<stones::Runestone*>(restoredRaw));
        check(std::string(restored->javaClassName()) == binary,
              ctx + ": restored class");
        checkEq(restored->quantity(), 3, ctx + ": restored quantity");
        check(restored->stackable, ctx + ": restored stackable");
        check(restored->defaultAction().equals(
                  isInventory(name) ? "USE" : "THROW"),
              ctx + ": restored default action");
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// Fatal-path cases: each child MUST abort (see runParent)
// ---------------------------------------------------------------------------

namespace {

void caseDetectSelect() {
    WorldScope world;
    installLevel();
    const spd::Ref<stones::StoneOfDetectMagic> stone =
        spd::makeRef<stones::StoneOfDetectMagic>();
    const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
    stone->onItemSelected(*item);  // useAnimation (HeroSprite/Sample) aborts
}

void caseEnchantUsable() {
    const spd::Ref<stones::StoneOfEnchantment> stone =
        spd::makeRef<stones::StoneOfEnchantment>();
    const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
    stone->usableOnItem(*item);  // ScrollOfEnchantment::enchantable
}

void caseEnchantSelectWeapon() {
    WorldScope world;
    installLevel();
    const spd::Ref<hero::Hero> h = installHero(40);
    const spd::Ref<stones::StoneOfEnchantment> stone =
        spd::makeRef<stones::StoneOfEnchantment>();
    stone->anonymize();
    stone->setCurrent(h.get());
    const spd::Ref<items::weapon::melee::Dagger> dagger =
        spd::makeRef<items::weapon::melee::Dagger>();
    // Anchor the enchantment the seeded roll picks (Blazing, common #0): a
    // static archive only links a translation unit something references, and
    // its registry entry is what Enchantment::random instantiates.
    (void)spd::makeRef<items::weapon::enchantments::Blazing>();
    // Weapon::enchant() is real now, so the remaining refusal is
    // InventoryStone::useAnimation() (HeroSprite::operate and Sample). Seed
    // the roll so the enchant is deterministic: chances -> common,
    // element -> index 0.
    watabou::Random::pushGenerator(21);
    stone->onItemSelected(*dagger);  // aborts in useAnimation
}

void caseEnchantSelectArmor() {
    WorldScope world;
    installLevel();
    installHero(40);
    const spd::Ref<stones::StoneOfEnchantment> stone =
        spd::makeRef<stones::StoneOfEnchantment>();
    stone->anonymize();
    const spd::Ref<items::armor::ClothArmor> armor =
        spd::makeRef<items::armor::ClothArmor>();
    stone->onItemSelected(*armor);  // inscribe() is real; aborts on null curUser
}

void caseEnchantSelectOther() {
    const spd::Ref<stones::StoneOfEnchantment> stone =
        spd::makeRef<stones::StoneOfEnchantment>();
    stone->anonymize();
    const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
    stone->onItemSelected(*item);  // ClassCastException
}

void caseAugmentUsable() {
    const spd::Ref<stones::StoneOfAugmentation> stone =
        spd::makeRef<stones::StoneOfAugmentation>();
    const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
    stone->usableOnItem(*item);  // ScrollOfEnchantment::enchantable
}

void caseAugmentSelect() {
    const spd::Ref<stones::StoneOfAugmentation> stone =
        spd::makeRef<stones::StoneOfAugmentation>();
    const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
    stone->onItemSelected(*item);  // WndAugment
}

void caseAugmentApplyWeapon() {
    WorldScope world;
    installLevel();
    const spd::Ref<hero::Hero> h = installHero(40);
    const spd::Ref<stones::StoneOfAugmentation> stone =
        spd::makeRef<stones::StoneOfAugmentation>();
    stone->setCurrent(h.get());
    const spd::Ref<items::weapon::melee::Dagger> dagger =
        spd::makeRef<items::weapon::melee::Dagger>();
    stone->apply(*dagger,
                 items::weapon::Weapon::Augment::NONE);  // useAnimation
}

void caseAugmentApplyArmor() {
    WorldScope world;
    installLevel();
    const spd::Ref<hero::Hero> h = installHero(40);
    const spd::Ref<stones::StoneOfAugmentation> stone =
        spd::makeRef<stones::StoneOfAugmentation>();
    stone->setCurrent(h.get());
    const spd::Ref<items::armor::ClothArmor> armor =
        spd::makeRef<items::armor::ClothArmor>();
    stone->apply(*armor, items::armor::Armor::Augment::NONE);  // useAnimation
}

void caseIntuitionSelect() {
    const spd::Ref<stones::StoneOfIntuition> stone =
        spd::makeRef<stones::StoneOfIntuition>();
    const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
    stone->onItemSelected(*item);  // WndGuess
}

void caseShockHit() {
    WorldScope world;
    installLevel();
    const spd::Ref<hero::Hero> h = installHero(30);
    (void)addMob<mobs::Rat>(41, 100);
    const spd::Ref<stones::StoneOfShock> stone =
        spd::makeRef<stones::StoneOfShock>();
    stone->setCurrent(h.get());
    stone->activate(40);  // paralysis lands, then Hero::belongings.charge
}

struct Case {
    const char* name;
    void (*fn)();
};

const Case kCases[] = {
    {"detect-select", caseDetectSelect},
    {"enchant-usable", caseEnchantUsable},
    {"enchant-select-weapon", caseEnchantSelectWeapon},
    {"enchant-select-armor", caseEnchantSelectArmor},
    {"enchant-select-other", caseEnchantSelectOther},
    {"augment-usable", caseAugmentUsable},
    {"augment-select", caseAugmentSelect},
    {"augment-apply-weapon", caseAugmentApplyWeapon},
    {"augment-apply-armor", caseAugmentApplyArmor},
    {"intuition-select", caseIntuitionSelect},
    {"shock-hit", caseShockHit},
};

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

int runChild(const char* name) {
    for (const Case& c : kCases) {
        if (std::string(c.name) == name) {
            std::fprintf(stderr, "fatal-case %s: entering\n", name);
            c.fn();
            std::fprintf(stderr, "fatal-case %s: SURVIVED, expected abort\n",
                         name);
            return kSurvived;
        }
    }
    std::fprintf(stderr, "fatal-case: no such case '%s'\n", name);
    return kBadCase;
}

std::string selfExePath() {
#if defined(_WIN32)
    char buf[MAX_PATH];
    const DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return std::string();
    return std::string(buf, n);
#else
    char buf[4096];
    const ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0) return std::string();
    buf[n] = '\0';
    return std::string(buf, static_cast<size_t>(n));
#endif
}

int runParent(const std::string& exe) {
    int failures = 0;
    for (const Case& c : kCases) {
        // Quote the exe path: the build dir may contain spaces.
        const std::string cmd = "\"" + exe + "\" " + c.name;
        const int rc = std::system(cmd.c_str());
        // Windows aborts return negative NTSTATUS codes, so never test rc > 0.
        // -1 means system() itself failed; the sentinels mean the guard is
        // missing.
        const bool died =
            rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
        std::printf("  %-24s -> child exit %d (%s)\n", c.name, rc,
                    died ? "aborted as expected" : "DID NOT ABORT");
        if (!died) ++failures;
    }
    return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1) {
        return runChild(argv[1]);
    }

    testIdentityAndDefaults();
    testPreferredBag();
    testBlast();
    testBlink();
    testClairvoyance();
    testDeepSleep();
    testFear();
    testFlock();
    testAggression();
    testShockWithoutHits();
    testDetectMagic();
    testIntuition();
    testBundleRoundTrips();

    if (g_failures != 0) {
        std::fprintf(stderr, "test_wave30_stones: %d of %d checks FAILED\n",
                     g_failures, g_checks);
        return 1;
    }
    std::printf("test_wave30_stones: all %d checks passed\n", g_checks);

    const std::string exe = selfExePath();
    if (exe.empty()) {
        std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
        return 1;
    }
    return runParent(exe);
}
