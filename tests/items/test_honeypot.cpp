// Unit tests for items.Honeypot and its nested items.Honeypot$ShatteredPot
// (src/game/.../items/Honeypot.{h,cpp}).
//
// WHAT THIS PINS (Honeypot.java v4.0.3)
//  1. Defaults (:46-53, :138-151, :156-159, :242-255): THROW default action,
//     targeting, stackable, always identified, never upgradable, and the
//     30/5-per-quantity prices. actions() adds SHATTER to DROP/THROW.
//  2. shatter() (:97-136): on a free cell it spawns a Bee into level.mobs with
//     spawn(scalingDepth()), setPotInfo(pos, owner), HP = HT at the pot cell.
//  3. shatter() displacement: an occupied cell picks a free NEIGHBOURS4 cell
//     (solid and occupied cells excluded) and the bee keeps the ORIGINAL pot
//     position; with no free neighbour the Honeypot itself is returned.
//  4. ShatteredPot bee linkage (:183-240): pickupPot/dropPot/movePot/
//     destroyPot re-point an ENEMY bee, an ALLY bee is left alone, and
//     findBees stops at quantity().
//  5. Bundle round-trips through the class registry for both classes.
//  6. Registry identity: both '$'-spellings resolve and the isInstanceOf
//     chains match Java's (ShatteredPot extends Item, not Honeypot).
//
// The headless GameScene rule: with no scene, shatter() adds the bee to
// Dungeon.level.mobs but does not schedule it, exactly like GameScene.add.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Bee.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Honeypot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace mobs = actors::mobs;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace watabou = spd::game::com::watabou::utils;

const char* const kHoneypotName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Honeypot";
const char* const kShatteredPotName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Honeypot$ShatteredPot";
const char* const kItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kBeeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bee";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

// The smallest concrete Level: Level is abstract in Java and here.
class TestLevel final : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testitems.TestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A hero stand-in: the Char-level surface Honeypot needs (pos, id, alignment).
class TestHero final : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.testitems.TestHero";
	}
	bool act() override { return false; }
};

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::depth = 0;
	watabou::Random::resetGenerators();
}

// 8x8 fully open floor (w >= 7, h >= 7 per the unit-test invariants).
spd::Ref<TestLevel> openLevel() {
	resetWorld();
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(8, 8);
	for (int i = 0; i < level->length(); i++) {
		level->map[static_cast<std::size_t>(i)] = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;
	return level;
}

mobs::Bee* findBee(levels::Level& level) {
	for (const spd::Ref<mobs::Mob>& m : level.mobs) {
		if (std::strcmp(m->javaClassName(), kBeeName) == 0) {
			return static_cast<mobs::Bee*>(m.get());
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------------------
// 1. Defaults, actions and prices
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const spd::Ref<items::Honeypot> pot = spd::makeRef<items::Honeypot>();

	check(pot->stackable, "Honeypot is stackable");
	check(pot->usesTargeting, "Honeypot uses targeting");
	check(pot->defaultAction().equals("THROW"), "default action is THROW");
	check(pot->isIdentified(), "Honeypot is always identified");
	check(!pot->isUpgradable(), "Honeypot is never upgradable");
	checkEq(pot->quantity(), 1, "default quantity is 1");
	checkEq(pot->value(), 30, "value is 30 * quantity");
	pot->quantity(3);
	checkEq(pot->value(), 90, "value scales with quantity");

	const spd::ArrayList<spd::String> actions = pot->actions(nullptr);
	checkEq(actions.size(), 3, "actions: DROP, THROW, SHATTER");
	if (actions.size() == 3) {
		check(actions.get(0).equals("DROP"), "action 0 is DROP");
		check(actions.get(1).equals("THROW"), "action 1 is THROW");
		check(actions.get(2).equals("SHATTER"), "action 2 is SHATTER");
	}

	const spd::Ref<items::Honeypot::ShatteredPot> shattered =
		spd::makeRef<items::Honeypot::ShatteredPot>();
	check(shattered->stackable, "ShatteredPot is stackable");
	check(shattered->isIdentified(), "ShatteredPot is always identified");
	check(!shattered->isUpgradable(), "ShatteredPot is never upgradable");
	checkEq(shattered->value(), 5, "ShatteredPot value is 5 * quantity");
	shattered->quantity(4);
	checkEq(shattered->value(), 20, "ShatteredPot value scales");
}

// ---------------------------------------------------------------------------
// 2. shatter(): a free cell spawns the bee at full HP
// ---------------------------------------------------------------------------

void testShatterSpawnsBee() {
	const spd::Ref<TestLevel> level = openLevel();
	spdn::Dungeon::depth = 3;

	const int32_t pos = 27;  // interior cell of the 8x8 map
	level->heroFOV[static_cast<std::size_t>(pos)] = 1;

	const spd::Ref<TestHero> holder = spd::makeRef<TestHero>();
	holder->pos = 5;

	const spd::Ref<items::Honeypot> pot = spd::makeRef<items::Honeypot>();
	const spd::Ref<items::Item> result = pot->shatter(holder.get(), pos);

	check(result != nullptr, "shatter returns an item");
	check(std::strcmp(result->javaClassName(), kShatteredPotName) == 0,
	      "a free cell shatters into a ShatteredPot");

	mobs::Bee* const bee = findBee(*level);
	check(bee != nullptr, "shatter spawns a Bee in level.mobs");
	if (bee != nullptr) {
		checkEq(bee->pos, pos, "the bee lands on the free target cell");
		checkEq(bee->potPos(), pos, "the bee remembers the pot position");
		checkEq(bee->potHolderID(), holder->id(),
		        "the bee remembers the pot holder id");
		checkEq(bee->HT, 20, "bee HT is (2 + scalingDepth) * 4");
		checkEq(bee->HP, bee->HT, "the bee spawns at full HP");
		checkEq(bee->defenseSkill_, 12, "bee defenseSkill is 9 + depth");
	}
}

// ---------------------------------------------------------------------------
// 3. shatter(): displacement and the no-space fallback
// ---------------------------------------------------------------------------

void testShatterDisplacesFromOccupiedCell() {
	const spd::Ref<TestLevel> level = openLevel();
	spdn::Dungeon::depth = 1;

	const int32_t pos = 27;
	const spd::Ref<TestHero> occupant = spd::makeRef<TestHero>();
	occupant->pos = pos;
	occupant->HP = occupant->HT = 10;
	actors::Actor::add(occupant);

	const spd::Ref<items::Honeypot> pot = spd::makeRef<items::Honeypot>();
	const spd::Ref<items::Item> result = pot->shatter(nullptr, pos);
	check(std::strcmp(result->javaClassName(), kShatteredPotName) == 0,
	      "an occupied cell with a free neighbour still shatters");

	mobs::Bee* const bee = findBee(*level);
	check(bee != nullptr, "the displaced bee exists");
	if (bee != nullptr) {
		check(bee->pos != pos, "the bee is pushed off the occupied cell");
		bool neighbour = false;
		for (const int32_t n : watabou::PathFinder::NEIGHBOURS4) {
			if (bee->pos == pos + n) neighbour = true;
		}
		check(neighbour, "the bee lands on a NEIGHBOURS4 cell");
		checkEq(bee->potPos(), pos,
		        "the pot position stays the ORIGINAL cell");
		checkEq(bee->potHolderID(), -1, "a null owner is stored as -1");
	}
}

void testShatterNoSpaceReturnsSelf() {
	const spd::Ref<TestLevel> level = openLevel();
	spdn::Dungeon::depth = 1;

	const int32_t pos = 27;
	const spd::Ref<TestHero> occupant = spd::makeRef<TestHero>();
	occupant->pos = pos;
	occupant->HP = occupant->HT = 10;
	actors::Actor::add(occupant);
	for (const int32_t n : watabou::PathFinder::NEIGHBOURS4) {
		level->solid[static_cast<std::size_t>(pos + n)] = 1;
	}

	const spd::Ref<items::Honeypot> pot = spd::makeRef<items::Honeypot>();
	const spd::Ref<items::Item> result = pot->shatter(nullptr, pos);
	check(result.get() == static_cast<items::Item*>(pot.get()),
	      "no free neighbour returns the Honeypot itself");
	check(findBee(*level) == nullptr, "no bee is spawned without a cell");
}

// ---------------------------------------------------------------------------
// 4. ShatteredPot bee linkage
// ---------------------------------------------------------------------------

void testShatteredPotBeeLinkage() {
	openLevel();
	const spd::Ref<items::Honeypot::ShatteredPot> pot =
		spd::makeRef<items::Honeypot::ShatteredPot>();
	const spd::Ref<TestHero> holder = spd::makeRef<TestHero>();
	holder->pos = 10;

	const spd::Ref<mobs::Bee> bee = spd::makeRef<mobs::Bee>();
	bee->spawn(2);
	bee->HP = bee->HT;
	bee->pos = 10;
	bee->setPotInfo(10, nullptr);
	actors::Actor::add(bee);

	pot->pickupPot(holder.get());
	checkEq(bee->potPos(), -1, "pickupPot clears the pot position");
	checkEq(bee->potHolderID(), holder->id(),
	        "pickupPot stores the holder id");

	pot->dropPot(holder.get(), 12);
	checkEq(bee->potPos(), 12, "dropPot stores the drop position");
	checkEq(bee->potHolderID(), -1, "dropPot clears the holder");

	pot->movePot(12, 14);
	checkEq(bee->potPos(), 14, "movePot follows the pot");

	pot->destroyPot(14);
	checkEq(bee->potPos(), -1, "destroyPot forgets the pot");
	checkEq(bee->potHolderID(), -1, "destroyPot keeps no holder");
}

void testOnlyEnemyBeesAreRepointed() {
	openLevel();
	const spd::Ref<items::Honeypot::ShatteredPot> pot =
		spd::makeRef<items::Honeypot::ShatteredPot>();

	const spd::Ref<mobs::Bee> bee = spd::makeRef<mobs::Bee>();
	bee->spawn(1);
	bee->HP = bee->HT;
	bee->pos = 20;
	bee->setPotInfo(20, nullptr);
	bee->alignment = actors::Char::Alignment::ALLY;
	actors::Actor::add(bee);

	pot->destroyPot(20);
	checkEq(bee->potPos(), 20, "an ALLY bee keeps its pot info");

	bee->alignment = actors::Char::Alignment::ENEMY;
	pot->destroyPot(20);
	checkEq(bee->potPos(), -1, "an ENEMY bee is re-pointed");
}

void testFindBeesRespectsQuantity() {
	openLevel();
	const spd::Ref<items::Honeypot::ShatteredPot> pot =
		spd::makeRef<items::Honeypot::ShatteredPot>();
	pot->quantity(1);

	for (int i = 0; i < 2; i++) {
		const spd::Ref<mobs::Bee> bee = spd::makeRef<mobs::Bee>();
		bee->spawn(1);
		bee->HP = bee->HT;
		bee->pos = 30 + i;
		bee->setPotInfo(30, nullptr);
		actors::Actor::add(bee);
	}

	pot->destroyPot(30);
	int cleared = 0;
	for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
		actors::Char* const c = a->asChar();
		if (c != nullptr && std::strcmp(c->javaClassName(), kBeeName) == 0) {
			if (static_cast<mobs::Bee*>(c)->potPos() == -1) {
				++cleared;
			}
		}
	}
	checkEq(cleared, 1, "findBees stops once quantity() bees match");
}

// ---------------------------------------------------------------------------
// 5. Bundle round-trips
// ---------------------------------------------------------------------------

void testHoneypotBundleRoundTrip() {
	resetWorld();
	const spd::Ref<items::Honeypot> pot = spd::makeRef<items::Honeypot>();
	pot->quantity(3);

	spd::Bundle parent;
	parent.putBundlable("pot", pot.get());
	spd::Bundlable* const raw = parent.get("pot");
	check(raw != nullptr, "Honeypot is registered");
	if (raw == nullptr) return;

	const spd::Ref<items::Item> restored(static_cast<items::Item*>(raw));
	spd::Bundle inner = parent.getBundle("pot");
	restored->restoreFromBundle(inner);

	check(std::strcmp(restored->javaClassName(), kHoneypotName) == 0,
	      "the registry builds a Honeypot");
	checkEq(restored->quantity(), 3, "quantity round-trips");
	checkEq(restored->value(), 90, "restored value is 30 * quantity");
	check(restored->stackable, "stackable round-trips through the class");
	check(restored->usesTargeting, "usesTargeting is restored by ctor");
	check(restored->defaultAction().equals("THROW"),
	      "default action is restored by the constructor");
}

void testShatteredPotBundleRoundTrip() {
	resetWorld();
	const spd::Ref<items::Honeypot::ShatteredPot> pot =
		spd::makeRef<items::Honeypot::ShatteredPot>();
	pot->quantity(3);

	spd::Bundle parent;
	parent.putBundlable("pot", pot.get());
	spd::Bundlable* const raw = parent.get("pot");
	check(raw != nullptr, "ShatteredPot is registered");
	if (raw == nullptr) return;

	const spd::Ref<items::Item> restored(static_cast<items::Item*>(raw));
	spd::Bundle inner = parent.getBundle("pot");
	restored->restoreFromBundle(inner);

	check(std::strcmp(restored->javaClassName(), kShatteredPotName) == 0,
	      "the registry builds a ShatteredPot");
	checkEq(restored->quantity(), 3, "ShatteredPot quantity round-trips");
	checkEq(restored->value(), 15, "restored value is 5 * quantity");
}

// ---------------------------------------------------------------------------
// 6. Registry identity and the '$' hierarchy
// ---------------------------------------------------------------------------

void testRegistry() {
	resetWorld();

	spd::Bundlable* raw = spd::newInstance(kHoneypotName);
	check(raw != nullptr, "registry resolves Honeypot");
	if (raw != nullptr) {
		const spd::Ref<items::Item> pot(static_cast<items::Item*>(raw));
		check(std::strcmp(pot->javaClassName(), kHoneypotName) == 0,
		      "Honeypot javaClassName");
		check(pot->isInstanceOf(kHoneypotName), "Honeypot is itself");
		check(pot->isInstanceOf(kItemName), "Honeypot is an Item");
		check(!pot->isInstanceOf(kShatteredPotName),
		      "Honeypot is not a ShatteredPot");
	}

	raw = spd::newInstance(kShatteredPotName);
	check(raw != nullptr, "registry resolves Honeypot$ShatteredPot");
	if (raw != nullptr) {
		const spd::Ref<items::Item> pot(static_cast<items::Item*>(raw));
		check(std::strcmp(pot->javaClassName(), kShatteredPotName) == 0,
		      "ShatteredPot javaClassName is the '$' spelling");
		check(pot->isInstanceOf(kShatteredPotName),
		      "ShatteredPot is itself");
		check(pot->isInstanceOf(kItemName), "ShatteredPot is an Item");
		check(!pot->isInstanceOf(kHoneypotName),
		      "ShatteredPot extends Item, not Honeypot");
	}
}

}  // namespace

int main() {
	testDefaults();
	testShatterSpawnsBee();
	testShatterDisplacesFromOccupiedCell();
	testShatterNoSpaceReturnsSelf();
	testShatteredPotBeeLinkage();
	testOnlyEnemyBeesAreRepointed();
	testFindBeesRespectsQuantity();
	testHoneypotBundleRoundTrip();
	testShatteredPotBundleRoundTrip();
	testRegistry();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
