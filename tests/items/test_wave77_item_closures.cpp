// Wave 77 lane B: item refusals closed in this wave, pinned.
//
// WHAT THIS PINS
//   * Bomb::random(): a 0 roll hands back a DoubleBomb that the Bomb itself
//     keeps alive; any other roll returns the Bomb (Bomb.java:228-236).
//   * DriedRose execute(SUMMON): the GhostHero is created, joins the level's
//     mob list, the rose is drained and the first-summon flag is saved
//     (DriedRose.java:146-218).
//   * DriedRose status()/findGhost(): a GhostHero frozen in stasis is
//     recovered (its id written back) and its HP percentage shown; an id that
//     names a non-ghost actor resets ghostID like Java's caught
//     ClassCastException (DriedRose.java:220-232, 287-302).
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/items/test_wave76_item_closures.cpp.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Stasis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/DriedRose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace artifacts = spdn::items::artifacts;
namespace bombs = spdn::items::bombs;
namespace buffs = spdn::actors::buffs;
namespace heroes = spdn::actors::hero;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace spells = spdn::actors::hero::spells;
namespace wutils = spd::game::com::watabou::utils;

const char* const kGhostHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"DriedRose$GhostHero";
const char* const kDoubleBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb$DoubleBomb";
const char* const kStasisBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"Stasis$StasisBuff";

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

void checkStr(const std::string& got, const char* want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

// The smallest concrete Level (Level is abstract in Java too).
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testwave77.TestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Exposes Item's protected statics so curUser/curItem do not outlive a case.
class ItemStaticsProbe : public items::Item {
public:
	static void clear() {
		curUser = nullptr;
		curItem = nullptr;
	}
};

// Exposes the artifact's protected charge.
class TestRose : public artifacts::DriedRose {
public:
	int chargeNow() const { return charge_; }
};

bool ghostQuestDone() {
	return true;
}

// A square EMPTY level plus an installed Hero, torn down at scope exit.
struct World {
	spd::Ref<TestLevel> level;
	spd::Ref<heroes::Hero> hero;

	World() {
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::depth = 1;
		actors::Actor::clear();
		wutils::Random::resetGenerators();
		artifacts::DriedRose::setGhostQuestCompletedProvider(nullptr);

		level = spd::makeRef<TestLevel>();
		level->setSize(9, 9);
		level->map.assign(81, levels::Terrain::EMPTY);
		level->buildFlagMaps();
		level->heroFOV.assign(81, 0);
		level->visited.assign(81, 0);
		level->mapped.assign(81, 0);
		spdn::Dungeon::level = level;

		hero = spd::makeRef<heroes::Hero>();
		hero->pos = 1 + 1 * 9;
		spdn::Dungeon::hero = hero;
	}

	~World() {
		artifacts::DriedRose::setGhostQuestCompletedProvider(nullptr);
		actors::Actor::clear();
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::depth = 1;
		ItemStaticsProbe::clear();
		wutils::Random::resetGenerators();
	}
};

// The seed whose first Int(4) draw is `want`, found without assuming the
// generator's internal state (-1 when none in the search range).
int64_t seedWhoseFirstInt4Is(int32_t want) {
	for (int64_t seed = 0; seed < 10000; ++seed) {
		wutils::Random::pushGenerator(seed);
		const int32_t roll = wutils::Random::Int(4);
		wutils::Random::popGenerator();
		if (roll == want) return seed;
	}
	return -1;
}

// ---------------------------------------------------------------------------
// Bomb::random()
// ---------------------------------------------------------------------------

void testBombRandomOwnsDoubleBomb() {
	World world;

	const int64_t zero = seedWhoseFirstInt4Is(0);
	check(zero >= 0, "a seed whose first Int(4) is 0 exists");
	const spd::Ref<bombs::Bomb> bomb = spd::makeRef<bombs::Bomb>();
	wutils::Random::pushGenerator(zero);
	items::Item& rolled = bomb->random();
	wutils::Random::popGenerator();
	check(&rolled != static_cast<items::Item*>(bomb.get()),
	      "a 0 roll returns another item");
	check(std::strcmp(rolled.javaClassName(), kDoubleBombName) == 0,
	      "the 0 roll is a DoubleBomb");

	const int64_t nonzero = seedWhoseFirstInt4Is(1);
	check(nonzero >= 0, "a seed whose first Int(4) is 1 exists");
	wutils::Random::pushGenerator(nonzero);
	items::Item& self = bomb->random();
	wutils::Random::popGenerator();
	check(&self == static_cast<items::Item*>(bomb.get()),
	      "a non-0 roll returns the Bomb itself");
}

// ---------------------------------------------------------------------------
// DriedRose execute(SUMMON)
// ---------------------------------------------------------------------------

void testRoseSummon() {
	World world;
	artifacts::DriedRose::setGhostQuestCompletedProvider(&ghostQuestDone);

	const spd::Ref<TestRose> rose = spd::makeRef<TestRose>();
	world.hero->belongings.misc_ = rose;

	rose->execute(world.hero.get(),
	              spd::String(artifacts::DriedRose::AC_SUMMON));

	int ghosts = 0;
	for (const spd::Ref<actors::mobs::Mob>& mob : world.level->mobs) {
		if (std::strcmp(mob->javaClassName(), kGhostHeroName) == 0) ++ghosts;
	}
	checkEq(ghosts, 1, "execute(SUMMON) adds one GhostHero to the level");
	checkEq(rose->chargeNow(), 0, "execute(SUMMON) drains the rose");

	spd::Bundle saved;
	rose->storeInBundle(saved);
	check(saved.getBoolean("firstsummon"),
	      "execute(SUMMON) records the first summon");
	check(saved.getInt("ghostID") != 0,
	      "execute(SUMMON) records the ghost id");
	check(rose->status().endsWith("%"),
	      "status shows the summoned ghost's HP percentage");
}

// ---------------------------------------------------------------------------
// DriedRose status()/findGhost()
// ---------------------------------------------------------------------------

void testRoseStatusThroughStasis() {
	World world;
	const spd::Ref<TestRose> rose = spd::makeRef<TestRose>();

	// ghostID with no live actor, as a restored save can hold it.
	spd::Bundle saved;
	rose->storeInBundle(saved);
	saved.putInt("ghostID", 999999);
	const spd::Ref<TestRose> loaded = spd::makeRef<TestRose>();
	loaded->restoreFromBundle(saved);

	const spd::Ref<artifacts::DriedRose::GhostHero> ghost =
		spd::makeRef<artifacts::DriedRose::GhostHero>(*loaded);
	ghost->HT = 40;
	ghost->HP = 20;

	const spd::Ref<spells::Stasis::StasisBuff> stasis =
		spd::makeRef<spells::Stasis::StasisBuff>();
	stasis->attachTo(*world.hero);
	stasis->stasisAlly = ghost;

	checkStr(loaded->status().str(), "50%",
	         "status recovers a stasis-frozen ghost and shows its HP");

	spd::Bundle after;
	loaded->storeInBundle(after);
	checkEq(after.getInt("ghostID"), ghost->id(),
	        "the recovered ghost's id is written back");
}

void testRoseStatusResetsNonGhostID() {
	World world;
	// The id must resolve to a real, non-ghost actor for Java's cast to fail.
	actors::Actor::add(world.hero);

	const spd::Ref<TestRose> rose = spd::makeRef<TestRose>();
	spd::Bundle saved;
	rose->storeInBundle(saved);
	saved.putInt("ghostID", world.hero->id());
	const spd::Ref<TestRose> loaded = spd::makeRef<TestRose>();
	loaded->restoreFromBundle(saved);

	// status() hits Java's catch: the id names a Hero, not a GhostHero.
	(void)loaded->status();

	spd::Bundle after;
	loaded->storeInBundle(after);
	checkEq(after.getInt("ghostID"), 0,
	        "the caught ClassCastException resets ghostID to 0");
}

}  // namespace

int main() {
	testBombRandomOwnsDoubleBomb();
	testRoseSummon();
	testRoseStatusThroughStasis();
	testRoseStatusResetsNonGhostID();

	if (g_failures == 0) {
		std::printf("test_wave77_item_closures: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave77_item_closures: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
