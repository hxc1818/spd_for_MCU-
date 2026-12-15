// Unit tests for items.scrolls.ScrollOfTeleportation
// (src/game/.../items/scrolls/ScrollOfTeleportation.{h,cpp}).
//
// WHAT THIS PINS:
//  1. Identity: the JVM binary name, the isInstanceOf chain
//     ScrollOfTeleportation -> Scroll -> Item, and the Messages chain (Java
//     extends Scroll directly).
//  2. appear(): the real state change is Char::move(pos, false) -- pos is
//     updated and travelling bookkeeping is cleared (previousPos = -1).
//  3. teleportToLocation(): a solid target is refused, an occupied target is
//     refused, a reachable passable target succeeds, a reachable AVOID target
//     succeeds (Java accepts passable || avoid), and Roots is detached on the
//     successful move.
//  4. teleportChar() on a plain Level (the non-regular path): it lands on a
//     passable, non-secret cell now occupied by the acting char; Roots is
//     detached; an all-wall level and a level whose only passable cell is
//     occupied both report false (Java's "no_tele").
//  5. doRead(): the hero teleports, Roots is detached, Dungeon.observe() runs
//     exactly once (test seam), the scroll identifies itself, and a failed
//     teleport still identifies without observing.
//  6. value(): 30 * quantity once known, Scroll's price otherwise.
//  7. The Bundle round trip: Item's key set/order and registry restore.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace scrolls = spdn::items::scrolls;
namespace levels = spdn::levels;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace hero_ns = actors::hero;

const char* const kName =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTeleportation";
const char* const kScroll =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kItem =
    "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kRoots =
    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";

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

// The smallest concrete Level: Level is abstract in Java too
// (build/createMobs/createItems are abstract).
class TestLevel : public levels::Level {
public:
    const char* javaClassName() const override {
        return "com.testscrollteleport.TestLevel";
    }

protected:
    bool build() override { return true; }
    void createMobs() override {}
    void createItems() override {}
};

int g_observed = 0;
void countObserve() { ++g_observed; }

// The Char-level hero stand-in Dungeon.heroChar() returns. Dungeon.hero itself
// stays null: Item::identify(true) refuses loudly once a Hero exists (Hero,
// Catalog and Statistics are unported), so doRead must stay on the ported
// identify path.
actors::Char* g_heroChar = nullptr;
actors::Char* heroCharProvider() { return g_heroChar; }

// A square level of EMPTY terrain with every flag map built. Border cells stay
// solid (Level::buildFlagMaps), so tests use interior cells only.
class TestEnv {
public:
    explicit TestEnv(int size = 8) : size_(size) {
        spdn::Dungeon::hero = nullptr;
        spdn::Dungeon::setHeroCharProvider(nullptr);
        g_heroChar = nullptr;
        spdn::Dungeon::setObserveHookForTest(nullptr);
        actors::Actor::clear();

        level = spd::makeRef<TestLevel>();
        level->setSize(size_, size_);
        level->map.assign(static_cast<size_t>(size_ * size_),
                          levels::Terrain::EMPTY);
        level->buildFlagMaps();
        level->heroFOV.assign(static_cast<size_t>(size_ * size_), 0);
        level->visited.assign(static_cast<size_t>(size_ * size_), 0);
        spdn::Dungeon::level = level;
    }

    ~TestEnv() {
        actors::Actor::clear();
        spdn::Dungeon::level = nullptr;
        spdn::Dungeon::hero = nullptr;
        spdn::Dungeon::setHeroCharProvider(nullptr);
        g_heroChar = nullptr;
        spdn::Dungeon::setObserveHookForTest(nullptr);
    }

    TestEnv(const TestEnv&) = delete;
    TestEnv& operator=(const TestEnv&) = delete;

    int cell(int x, int y) const { return y * size_ + x; }

    spd::Ref<TestLevel> level;

private:
    int size_;
};

spd::Ref<hero_ns::Hero> makeHero(int pos) {
    const spd::Ref<hero_ns::Hero> hero = spd::makeRef<hero_ns::Hero>();
    hero->pos = pos;
    return hero;
}

// Java always has the acting char in the scheduler, so Actor.findChar(pos)
// answers for it. Keeps the tests on Java's branch.
void schedule(const spd::Ref<hero_ns::Hero>& hero) {
    actors::Actor::add(hero);
}

// Attaches a real Roots (via makeRef, so Buff::attachTo's selfRef works) and
// checks the observable state.
void attachRoots(const spd::Ref<hero_ns::Hero>& hero) {
    const spd::Ref<buffs::Roots> roots = spd::makeRef<buffs::Roots>();
    check(roots->attachTo(*hero), "Roots attaches to a grounded char");
    check(hero->rooted, "Roots sets Char.rooted");
    check(hero->buff(kRoots) != nullptr, "Roots is in the char's buff set");
}

void checkRootsGone(const spd::Ref<hero_ns::Hero>& hero,
                    const std::string& ctx) {
    check(!hero->rooted, ctx + ": Char.rooted cleared");
    check(hero->buff(kRoots) == nullptr, ctx + ": Roots detached");
}

// Java always has the acting char in the scheduler, so Actor.findChar(pos)
// answers for it, and Dungeon.heroChar() is the Char-level seam isHero() uses.
// Dungeon.hero stays null: Item::identify(true) refuses loudly once a Hero
// exists (Hero, Catalog and Statistics are unported), so doRead must stay on
// the ported identify path.
void useHero(const spd::Ref<hero_ns::Hero>& hero) {
    spdn::Dungeon::hero = nullptr;
    g_heroChar = hero.get();
    spdn::Dungeon::setHeroCharProvider(&heroCharProvider);
}

// ---------------------------------------------------------------------------
// Identity, fields, price
// ---------------------------------------------------------------------------
void testIdentityAndFields() {
    const spd::Ref<scrolls::ScrollOfTeleportation> scroll =
        spd::makeRef<scrolls::ScrollOfTeleportation>();
    check(scroll->stackable, "stackable (Scroll)");
    check(!scroll->isUpgradable(), "not upgradable (Scroll)");
    check(!scroll->isKnown(), "starts unknown");
    checkEq(scroll->value(), 30, "unknown value = Scroll's 30 * 1");
    scroll->quantity(2);
    checkEq(scroll->value(), 60, "unknown value scales with quantity");
    scroll->setKnown();
    check(scroll->isKnown(), "setKnown marks the class");
    checkEq(scroll->value(), 60, "known value = 30 * quantity");

    check(std::string(scroll->javaClassName()) == kName, "javaClassName");
    check(scroll->isInstanceOf(kName), "isInstanceOf itself");
    check(scroll->isInstanceOf(kScroll), "isInstanceOf Scroll");
    check(scroll->isInstanceOf(kItem), "isInstanceOf Item");
    check(!scroll->isInstanceOf(kRoots), "not a Roots");

    const spdn::messages::MessageClass* c = scroll->messageClass();
    check(c != nullptr, "messageClass non-null");
    if (c != nullptr) {
        check(std::string(c->name) == kName, "chain: ScrollOfTeleportation");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == kScroll, "chain: Scroll");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == kItem, "chain: Item");
        c = c->superclass;
    }
    if (c != nullptr) {
        check(std::string(c->name) == "java.lang.Object", "chain: Object");
        check(c->superclass == nullptr, "chain: Object has no superclass");
    }
}

// ---------------------------------------------------------------------------
// appear
// ---------------------------------------------------------------------------
void testAppear() {
    TestEnv env;
    const spd::Ref<hero_ns::Hero> hero = makeHero(env.cell(2, 2));
    const int target = env.cell(4, 5);

    scrolls::ScrollOfTeleportation::appear(*hero, target);
    checkEq(hero->pos, target, "appear moves the char");
    checkEq(hero->previousPos, -1,
            "appear's non-travelling move clears previousPos");
}

// ---------------------------------------------------------------------------
// teleportToLocation
// ---------------------------------------------------------------------------
void testTeleportToLocation() {
    TestEnv env;

    // Solid target: the map border is impassable and not avoidable.
    {
        actors::Actor::clear();
        const spd::Ref<hero_ns::Hero> hero = makeHero(env.cell(2, 2));
        schedule(hero);
        check(!scrolls::ScrollOfTeleportation::teleportToLocation(*hero, 0),
              "solid target refused");
        checkEq(hero->pos, env.cell(2, 2), "refused teleport keeps pos");
    }

    // Occupied target: a scheduled char sits on the destination.
    {
        actors::Actor::clear();
        const spd::Ref<hero_ns::Hero> hero = makeHero(env.cell(2, 2));
        const spd::Ref<hero_ns::Hero> blocker = makeHero(env.cell(5, 5));
        schedule(hero);
        schedule(blocker);

        check(!scrolls::ScrollOfTeleportation::teleportToLocation(
                  *hero, env.cell(5, 5)),
              "occupied target refused");
        checkEq(hero->pos, env.cell(2, 2),
                "refused occupied teleport keeps pos");
    }

    // Reachable passable target, with Roots attached.
    {
        actors::Actor::clear();
        const spd::Ref<hero_ns::Hero> hero = makeHero(env.cell(2, 2));
        schedule(hero);
        attachRoots(hero);
        check(scrolls::ScrollOfTeleportation::teleportToLocation(
                  *hero, env.cell(5, 5)),
              "reachable passable target accepted");
        checkEq(hero->pos, env.cell(5, 5), "teleported to the target");
        checkRootsGone(hero, "teleportToLocation");
    }

    // AVOID target: passable is false but avoid is true, which Java accepts.
    {
        actors::Actor::clear();
        const spd::Ref<hero_ns::Hero> hero = makeHero(env.cell(2, 2));
        schedule(hero);
        const int avoidCell = env.cell(6, 6);
        env.level->passable[static_cast<size_t>(avoidCell)] = 0;
        env.level->avoid[static_cast<size_t>(avoidCell)] = 1;

        check(scrolls::ScrollOfTeleportation::teleportToLocation(*hero,
                                                                 avoidCell),
              "avoidable target accepted");
        checkEq(hero->pos, avoidCell, "teleported onto the avoid cell");
    }
}

// ---------------------------------------------------------------------------
// teleportChar on a plain Level (the non-regular path)
// ---------------------------------------------------------------------------
void testTeleportCharNonRegular() {
    TestEnv env;
    const spd::Ref<hero_ns::Hero> hero = makeHero(env.cell(2, 2));
    schedule(hero);
    attachRoots(hero);

    check(scrolls::ScrollOfTeleportation::teleportChar(*hero),
          "teleportChar succeeds on an open level");
    const int dest = hero->pos;
    check(env.level->passable[static_cast<size_t>(dest)] != 0,
          "teleportChar lands on a passable cell");
    check(env.level->secret[static_cast<size_t>(dest)] == 0,
          "teleportChar lands on a non-secret cell");
    check(actors::Actor::findChar(dest) ==
              static_cast<actors::Char*>(hero.get()),
          "teleportChar lands on the acting char's cell");
    checkRootsGone(hero, "teleportChar");

    // No passable cell at all: Java's "no_tele" (the char's own cell is
    // excluded because it occupies it).
    {
        TestEnv walls;
        walls.level->map.assign(64, levels::Terrain::WALL);
        walls.level->buildFlagMaps();
        const spd::Ref<hero_ns::Hero> stuck = makeHero(walls.cell(3, 3));
        schedule(stuck);
        check(!scrolls::ScrollOfTeleportation::teleportChar(*stuck),
              "all-wall level refuses");
    }

    // The only passable cell is occupied: still no candidate.
    {
        TestEnv one;
        one.level->map.assign(64, levels::Terrain::WALL);
        const int only = one.cell(4, 4);
        one.level->map[static_cast<size_t>(only)] = levels::Terrain::EMPTY;
        one.level->buildFlagMaps();

        const spd::Ref<hero_ns::Hero> stuck = makeHero(one.cell(3, 4));
        const spd::Ref<hero_ns::Hero> blocker = makeHero(only);
        schedule(stuck);
        schedule(blocker);

        check(!scrolls::ScrollOfTeleportation::teleportChar(*stuck),
              "only passable cell occupied refuses");
    }
}

// ---------------------------------------------------------------------------
// doRead
// ---------------------------------------------------------------------------
void testDoRead() {
    TestEnv env;
    const spd::Ref<hero_ns::Hero> hero = makeHero(env.cell(2, 2));
    schedule(hero);
    useHero(hero);
    spdn::Dungeon::setObserveHookForTest(&countObserve);
    g_observed = 0;
    attachRoots(hero);

    const spd::Ref<scrolls::ScrollOfTeleportation> scroll =
        spd::makeRef<scrolls::ScrollOfTeleportation>();
    scroll->setCurrent(hero.get());
    scroll->doRead();

    check(scroll->isKnown(), "doRead identifies the scroll");
    check(scroll->isIdentified(), "isIdentified follows isKnown");
    checkEq(g_observed, 1, "doRead observes exactly once on success");
    checkRootsGone(hero, "doRead");
    check(env.level->passable[static_cast<size_t>(hero->pos)] != 0,
          "doRead lands on a passable cell");

    scroll->setCurrent(nullptr);

    // A failed teleport still identifies, and does not observe.
    {
        TestEnv walls;
        walls.level->map.assign(64, levels::Terrain::WALL);
        walls.level->buildFlagMaps();
        const spd::Ref<hero_ns::Hero> stuck = makeHero(walls.cell(3, 3));
        schedule(stuck);
        useHero(stuck);
        spdn::Dungeon::setObserveHookForTest(&countObserve);
        g_observed = 0;

        const spd::Ref<scrolls::ScrollOfTeleportation> failed =
            spd::makeRef<scrolls::ScrollOfTeleportation>();
        failed->setCurrent(stuck.get());
        failed->doRead();

        check(failed->isKnown(), "failed doRead still identifies");
        checkEq(g_observed, 0, "failed doRead does not observe");
        failed->setCurrent(nullptr);
    }
}

// ---------------------------------------------------------------------------
// Save format
// ---------------------------------------------------------------------------
void testBundle() {
    const spd::Ref<scrolls::ScrollOfTeleportation> scroll =
        spd::makeRef<scrolls::ScrollOfTeleportation>();
    scroll->quantity(3);
    scroll->level(2);
    scroll->levelKnown = true;
    scroll->cursed = true;
    scroll->cursedKnown = true;

    spd::Bundle b;
    scroll->storeInBundle(b);

    const std::vector<std::string> want = {
        "quantity", "level", "levelKnown", "cursed", "cursedKnown",
        "kept_lost"};
    check(b.getKeys() == want, "save keys and order are Item's");

    b.putString("__className", kName);
    spd::Bundle parent;
    parent.putBundle("it", b);
    spd::Bundlable* const raw = parent.get("it");
    check(raw != nullptr, "Bundle.get restores through the registry");
    if (raw != nullptr) {
        const spd::Ref<scrolls::ScrollOfTeleportation> restored(
            static_cast<scrolls::ScrollOfTeleportation*>(raw));
        check(std::string(restored->javaClassName()) == kName,
              "restored class");
        checkEq(restored->quantity(), 3, "restored quantity");
        checkEq(restored->level(), 2, "restored level");
        check(restored->levelKnown, "restored levelKnown");
        check(restored->cursed, "restored cursed");
        check(restored->cursedKnown, "restored cursedKnown");
    }
}

}  // namespace

int main() {
    // Unknown-text/price checks run first: identifying the class is global
    // state (Scroll's ItemStatusHandler seam), exactly like Java.
    testIdentityAndFields();
    testAppear();
    testTeleportToLocation();
    testTeleportCharNonRegular();
    testDoRead();
    testBundle();

    if (g_failures == 0) {
        std::printf(
            "test_scroll_teleportation: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr,
                 "test_scroll_teleportation: %d of %d checks FAILED\n",
                 g_failures, g_checks);
    return 1;
}
