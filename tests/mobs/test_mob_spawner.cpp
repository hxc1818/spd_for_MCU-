// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.MobSpawner.
//
// WHAT THIS PINS (MobSpawner.java v4.0.3, 278 lines)
//  1. standardMobRotation() for depths 1-25: the exact ordered pool. Shaman and
//     Elemental picks are compared by family (e.g. "Shaman") because their
//     concrete variant is an RNG choice; counts and positions are exact.
//     Depth 1 and every depth past 26 share Java's `case 1: default:` body.
//  2. addRareMobs(): draws exactly one Float at depths 4/9/14/19 and appends
//     Thief/Bat/Ghoul/Succubus below 0.025, nothing otherwise; other depths
//     draw nothing at all.
//  3. swapMobAlts(): each entry is independently swapped to its RARE_ALTS
//     entry below a 1/50 roll, left alone otherwise, and left alone when it has
//     no alt. rareAlts() holds Java's static-block mappings.
//  4. getMobRotation(): deterministic for a seed, keeps the standard pool's
//     size (rare insertion adds at most one), and every returned entry is a
//     registered class that constructs.
//  5. act(): all three branches -- full floor, successful spawn, failed spawn
//     -- and the DuelParticipant short-circuit; resetCooldown().
//
// SEAMS: act() is driven through MobSpawner::setSpawnMobFn/setRespawnCooldownFn
// so all three branches can be pinned without a full level. Level's real
// spawnMob/respawnCooldown bodies are exercised in
// tests/actors/test_wave54_mob_lifecycle.cpp.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/MobSpawner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace watabou = spd::game::com::watabou::utils;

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

// The act() seams (file scope so their function pointers stay valid).
bool g_spawnResult = false;
int g_spawnCalls = 0;
int g_spawnLimit = -1;
bool fakeSpawn(int disLimit) {
	++g_spawnCalls;
	g_spawnLimit = disLimit;
	return g_spawnResult;
}
float fakeCooldown() {
	return 7.5f;
}
float otherCooldown() {
	return 3.0f;
}

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, no limited drops, default seams and the default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::LimitedDrops::reset();
	mobs::MobSpawner::setSpawnMobFn(nullptr);
	mobs::MobSpawner::setRespawnCooldownFn(nullptr);
	watabou::Random::resetGenerators();
}

// A concrete Level whose mob limit is settable (Level::mobLimit is virtual).
class SpawnerLevel : public testmobs::TestLevel {
public:
	int limit = 0;
	int mobLimit() const override { return limit; }
};

spd::Ref<SpawnerLevel> openLevel() {
	const auto level = spd::makeRef<SpawnerLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

// Shaman$RedShaman -> "Shaman", Elemental$FireElemental -> "Elemental"; every
// other class keeps its own name. This is the only RNG-dependent part of the
// standard pool.
std::string familyOf(const char* javaName) {
	if (std::strstr(javaName, ".Shaman$") != nullptr) {
		return "Shaman";
	}
	if (std::strstr(javaName, ".Elemental$") != nullptr) {
		return "Elemental";
	}
	const char* const dot = std::strrchr(javaName, '.');
	return dot != nullptr ? std::string(dot + 1) : std::string(javaName);
}

std::vector<std::string> families(
	const spd::ArrayList<const spd::Class*>& list) {
	std::vector<std::string> out;
	for (const spd::Class* cls : list) {
		check(cls != nullptr && cls->name != nullptr, "rotation entry is a class");
		out.push_back(cls == nullptr ? std::string() : familyOf(cls->name));
	}
	return out;
}

// Java's pool for a depth, with Shaman/Elemental collapsed to their family.
std::vector<const char*> expectedFamilies(int depth) {
	switch (depth) {
		case 2:
			return {"Rat", "Rat", "Snake", "Gnoll", "Gnoll"};
		case 3:
			return {"Rat", "Snake", "Gnoll", "Gnoll", "Gnoll", "Swarm",
			        "Crab"};
		case 4:
		case 5:
			return {"Gnoll", "Swarm", "Crab", "Crab", "Slime", "Slime"};
		case 6:
			return {"Skeleton", "Skeleton", "Skeleton", "Thief", "Swarm"};
		case 7:
			return {"Skeleton", "Skeleton", "Skeleton", "Thief", "DM100",
			        "Guard"};
		case 8:
			return {"Skeleton", "Skeleton", "Thief", "DM100", "DM100",
			        "Guard", "Guard", "Necromancer"};
		case 9:
		case 10:
			return {"Skeleton", "Thief", "DM100", "DM100", "Guard", "Guard",
			        "Necromancer", "Necromancer"};
		case 11:
			return {"Bat", "Bat", "Bat", "Brute", "Shaman"};
		case 12:
			return {"Bat", "Bat", "Brute", "Brute", "Shaman", "Spinner"};
		case 13:
			return {"Bat", "Brute", "Brute", "Shaman", "Shaman", "Spinner",
			        "Spinner", "DM200"};
		case 14:
		case 15:
			return {"Bat", "Brute", "Shaman", "Shaman", "Spinner", "Spinner",
			        "DM200", "DM200"};
		case 16:
			return {"Ghoul", "Ghoul", "Ghoul", "Elemental", "Warlock"};
		case 17:
			return {"Ghoul", "Elemental", "Elemental", "Warlock", "Monk"};
		case 18:
			return {"Ghoul", "Elemental", "Warlock", "Warlock", "Monk",
			        "Monk", "Golem"};
		case 19:
		case 20:
			return {"Elemental", "Warlock", "Warlock", "Monk", "Monk",
			        "Golem", "Golem", "Golem"};
		case 21:
			return {"Succubus", "Succubus", "Eye"};
		case 22:
			return {"Succubus", "Eye"};
		case 23:
			return {"Succubus", "Eye", "Eye", "Scorpio"};
		case 24:
		case 25:
		case 26:
			return {"Succubus", "Eye", "Eye", "Scorpio", "Scorpio",
			        "Scorpio"};
		default:  // depth 1 and everything past 26
			return {"Rat", "Rat", "Rat", "Snake"};
	}
}

// First seed in [0, 100000) whose first Random.Float() satisfies `below`.
template <class Pred>
int64_t findSeed(Pred pred) {
	for (int64_t seed = 0; seed < 100000; ++seed) {
		watabou::Random::pushGenerator(seed);
		const float f = watabou::Random::Float();
		watabou::Random::popGenerator();
		if (pred(f)) {
			return seed;
		}
	}
	return -1;
}

// ---------------------------------------------------------------------------
// 1. standardMobRotation: the depth pools
// ---------------------------------------------------------------------------

void testStandardRotation() {
	for (int depth = 1; depth <= 26; ++depth) {
		resetWorld();
		watabou::Random::pushGenerator(1000 + depth);
		const auto got = mobs::MobSpawner::standardMobRotation(depth);
		watabou::Random::popGenerator();

		const std::vector<const char*> want = expectedFamilies(depth);
		const std::vector<std::string> gotFamilies = families(got);
		std::string label = "depth " + std::to_string(depth) + " pool size";
		checkEq(static_cast<long long>(gotFamilies.size()),
		        static_cast<long long>(want.size()), label.c_str());
		for (size_t i = 0; i < gotFamilies.size() && i < want.size(); ++i) {
			label = "depth " + std::to_string(depth) + " entry " +
			        std::to_string(i);
			check(gotFamilies[i] == want[i], label.c_str());
		}
	}

	// Java's `case 1: default:`: depth 1 and a depth past the ladder are the
	// same pool.
	resetWorld();
	const auto deep = mobs::MobSpawner::standardMobRotation(99);
	checkEq(deep.size(), 4, "depth 99 falls back to the depth-1 pool");
}

// ---------------------------------------------------------------------------
// 2. addRareMobs: one draw at 4/9/14/19, none elsewhere
// ---------------------------------------------------------------------------

void testAddRareMobs() {
	const int64_t below = findSeed([](float f) { return f < 0.025f; });
	const int64_t above = findSeed([](float f) { return f >= 0.025f; });
	check(below >= 0 && above >= 0, "found seeds on both sides of 0.025");

	struct RareCase {
		int depth;
		const char* name;
	};
	const RareCase cases[] = {{4, "Thief"}, {9, "Bat"}, {14, "Ghoul"},
	                          {19, "Succubus"}};

	for (const RareCase& c : cases) {
		resetWorld();
		watabou::Random::pushGenerator(below);
		spd::ArrayList<const spd::Class*> hit;
		mobs::MobSpawner::addRareMobs(c.depth, hit);
		watabou::Random::popGenerator();

		checkEq(hit.size(), 1, "rare mob inserted on a low roll");
		if (hit.size() == 1) {
			check(std::strstr(hit.get(0)->name, c.name) != nullptr,
			      "rare mob is the depth's rare");
		}

		resetWorld();
		watabou::Random::pushGenerator(above);
		spd::ArrayList<const spd::Class*> miss;
		mobs::MobSpawner::addRareMobs(c.depth, miss);
		watabou::Random::popGenerator();
		checkEq(miss.size(), 0, "no rare mob on a high roll");
	}

	// A non-rare depth draws nothing: the next Float is unchanged.
	resetWorld();
	watabou::Random::pushGenerator(12345);
	const float baseline = watabou::Random::Float();
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(12345);
	spd::ArrayList<const spd::Class*> none;
	mobs::MobSpawner::addRareMobs(5, none);
	const float after = watabou::Random::Float();
	watabou::Random::popGenerator();
	checkEq(none.size(), 0, "depth 5 adds nothing");
	check(after == baseline, "depth 5 consumes no RNG");
}

// ---------------------------------------------------------------------------
// 3. swapMobAlts and RARE_ALTS
// ---------------------------------------------------------------------------

void testSwapMobAlts() {
	const int64_t below = findSeed([](float f) { return f < 0.02f; });
	const int64_t above = findSeed([](float f) { return f >= 0.02f; });
	check(below >= 0 && above >= 0, "found seeds on both sides of 1/50");

	// Rat has an alt: swapped on a low roll, kept on a high roll.
	resetWorld();
	watabou::Random::pushGenerator(below);
	spd::ArrayList<const spd::Class*> ratHit;
	ratHit.add(spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat"));
	mobs::MobSpawner::swapMobAlts(ratHit);
	watabou::Random::popGenerator();
	check(std::strstr(ratHit.get(0)->name, ".Albino") != nullptr,
	      "Rat swaps to Albino on a low roll");

	resetWorld();
	watabou::Random::pushGenerator(above);
	spd::ArrayList<const spd::Class*> ratMiss;
	ratMiss.add(spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Rat"));
	mobs::MobSpawner::swapMobAlts(ratMiss);
	watabou::Random::popGenerator();
	check(std::strstr(ratMiss.get(0)->name, ".Rat") != nullptr,
	      "Rat stays Rat on a high roll");

	// Snake has no alt: unchanged even on a low roll.
	resetWorld();
	watabou::Random::pushGenerator(below);
	spd::ArrayList<const spd::Class*> snake;
	snake.add(spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Snake"));
	mobs::MobSpawner::swapMobAlts(snake);
	watabou::Random::popGenerator();
	check(std::strstr(snake.get(0)->name, ".Snake") != nullptr,
	      "Snake has no alt and never swaps");

	// Every mapped pair is real and points elsewhere.
	const auto& alts = mobs::MobSpawner::rareAlts();
	checkEq(alts.size(), 10, "rareAlts has 10 entries");
	for (const auto& entry : alts.entries()) {
		check(entry.key != nullptr && entry.value != nullptr,
		      "alt mapping is non-null");
		check(entry.key != entry.value, "alt mapping points elsewhere");
	}

	// A spot check of the Java static block.
	const spd::Class* const crab = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Crab");
	const spd::Class* const hermit = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.HermitCrab");
	check(crab != nullptr && hermit != nullptr, "Crab/HermitCrab registered");
	if (crab != nullptr) {
		check(alts.get(crab) == hermit, "Crab maps to HermitCrab");
	}
}

// ---------------------------------------------------------------------------
// 4. getMobRotation: deterministic, right size, constructible entries
// ---------------------------------------------------------------------------

void testGetMobRotation() {
	// Deterministic for a seed.
	resetWorld();
	watabou::Random::pushGenerator(777);
	const auto first = mobs::MobSpawner::getMobRotation(1);
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(777);
	const auto second = mobs::MobSpawner::getMobRotation(1);
	watabou::Random::popGenerator();
	checkEq(first.size(), second.size(), "getMobRotation size is stable");
	for (int i = 0; i < first.size() && i < second.size(); ++i) {
		check(std::strcmp(first.get(i)->name, second.get(i)->name) == 0,
		      "getMobRotation is deterministic for a seed");
	}

	// Rare insertion changes the size by exactly one at depth 4.
	const int64_t below = findSeed([](float f) { return f < 0.025f; });
	const int64_t above = findSeed([](float f) { return f >= 0.025f; });
	resetWorld();
	watabou::Random::pushGenerator(below);
	const auto withRare = mobs::MobSpawner::getMobRotation(4);
	watabou::Random::popGenerator();
	checkEq(withRare.size(), 7, "depth 4 with a rare mob has 7 entries");

	resetWorld();
	watabou::Random::pushGenerator(above);
	const auto withoutRare = mobs::MobSpawner::getMobRotation(4);
	watabou::Random::popGenerator();
	checkEq(withoutRare.size(), 6, "depth 4 without a rare mob has 6 entries");

	// Every entry of the depth-1 rotation is a ported class that constructs.
	resetWorld();
	watabou::Random::pushGenerator(1);
	const auto rotation = mobs::MobSpawner::getMobRotation(1);
	watabou::Random::popGenerator();
	checkEq(rotation.size(), 4, "depth 1 rotation has 4 entries");
	for (const spd::Class* cls : rotation) {
		const std::unique_ptr<spd::Bundlable> raw(spd::newInstance(cls->name));
		check(raw != nullptr, "rotation class constructs");
		if (raw != nullptr) {
			auto* const mob = static_cast<mobs::Mob*>(raw.get());
			check(std::strcmp(mob->javaClassName(), cls->name) == 0,
			      "constructed mob has the class's name");
		}
	}
}

// ---------------------------------------------------------------------------
// 5. act() and resetCooldown()
// ---------------------------------------------------------------------------

void testAct() {
	// A full floor: no spawn, pays the cooldown.
	resetWorld();
	auto level = openLevel();
	level->limit = 0;
	mobs::MobSpawner::setSpawnMobFn(&fakeSpawn);
	mobs::MobSpawner::setRespawnCooldownFn(&fakeCooldown);
	const auto full = spd::makeRef<mobs::MobSpawner>();
	g_spawnCalls = 0;
	check(full->act(), "act() returns true");
	checkEq(g_spawnCalls, 0, "a full floor does not spawn");
	check(full->cooldown() == 7.5f, "a full floor pays the cooldown");

	// Room to spare and a successful spawn: spawn(12), pay the cooldown.
	resetWorld();
	level = openLevel();
	level->limit = 5;
	mobs::MobSpawner::setSpawnMobFn(&fakeSpawn);
	mobs::MobSpawner::setRespawnCooldownFn(&fakeCooldown);
	const auto spawned = spd::makeRef<mobs::MobSpawner>();
	g_spawnCalls = 0;
	g_spawnResult = true;
	g_spawnLimit = -1;
	check(spawned->act(), "act() returns true after spawning");
	checkEq(g_spawnCalls, 1, "a spawnable floor tries once");
	checkEq(g_spawnLimit, 12, "spawnMob is asked for a 12-tile path");
	check(spawned->cooldown() == 7.5f, "a successful spawn pays the cooldown");

	// Room to spare but the spawn fails: retry next tick.
	resetWorld();
	level = openLevel();
	level->limit = 5;
	mobs::MobSpawner::setSpawnMobFn(&fakeSpawn);
	mobs::MobSpawner::setRespawnCooldownFn(&fakeCooldown);
	const auto retry = spd::makeRef<mobs::MobSpawner>();
	g_spawnCalls = 0;
	g_spawnResult = false;
	check(retry->act(), "act() returns true after a failed spawn");
	checkEq(g_spawnCalls, 1, "a failed spawn was attempted once");
	check(retry->cooldown() == actors::Actor::TICK,
	      "a failed spawn retries in one tick");

	// A duel participant short-circuits before spawnMob.
	resetWorld();
	level = openLevel();
	level->limit = 5;
	mobs::MobSpawner::setSpawnMobFn(&fakeSpawn);
	mobs::MobSpawner::setRespawnCooldownFn(&fakeCooldown);
	const auto hero = spd::makeRef<testmobs::TestHero>();
	hero->pos = 14;
	testmobs::heroSlot() = hero.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);
	const auto duelBuff = spd::makeRef<testmobs::bufftest::NamedBuff>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		"duelist.Challenge$DuelParticipant");
	duelBuff->attachTo(*hero);
	const auto duel = spd::makeRef<mobs::MobSpawner>();
	g_spawnCalls = 0;
	g_spawnResult = true;
	check(duel->act(), "act() returns true in a duel");
	checkEq(g_spawnCalls, 0, "a duel participant is not spawned on");
	check(duel->cooldown() == actors::Actor::TICK,
	      "a duel participant retries in one tick");
	duelBuff->detach();

	// resetCooldown(): zero the clock, then pay the cooldown.
	resetWorld();
	level = openLevel();
	mobs::MobSpawner::setRespawnCooldownFn(&fakeCooldown);
	const auto reset = spd::makeRef<mobs::MobSpawner>();
	reset->resetCooldown();
	check(reset->cooldown() == 7.5f, "resetCooldown pays the cooldown");
	mobs::MobSpawner::setRespawnCooldownFn(&otherCooldown);
	reset->resetCooldown();
	check(reset->cooldown() == 3.0f, "resetCooldown discards the old clock");
}

int runAll() {
	// Pull the generated registry TU into the link: the unported rare alts
	// (GnollExile, HermitCrab) only exist as its stubs.
	(void)spd::registeredClassCount();

	testStandardRotation();
	testAddRareMobs();
	testSwapMobAlts();
	testGetMobRotation();
	testAct();

	resetWorld();
	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}

}  // namespace

int main() {
	return runAll();
}
