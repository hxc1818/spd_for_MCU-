// Wave 75 lane A: refusal closures in actors/ that have runtime-visible
// behaviour.
//
// WHAT THIS PINS
//  1. Eye::createLoot()'s dew branch (Eye.java:221-246): the branch now drops
//     a real Dewdrop on a neighbouring cell through Level::drop and returns a
//     Dewdrop as its loot, exactly like Java.
//  2. SpectralNecromancer::die() (SpectralNecromancer.java:72-82): a
//     TormentedSpirit minion (a Wraith subclass) is killed by the same
//     `instanceof Wraith` path as a plain Wraith.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Eye.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/SpectralNecromancer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/TormentedSpirit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Dewdrop.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace watabou = spd::game::com::watabou::utils;
namespace items = spd::game::com::shatteredpixel::shatteredpixeldungeon::items;

using testmobs::TestLevel;

const char* const kDewdropName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop";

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

// Every test starts from a blank world.
void resetWorld() {
	game::Dungeon::resetRun();
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	watabou::Random::resetGenerators();
}

spd::Ref<TestLevel> openLevel() {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;
	return level;
}

// Finds a seed whose first Random.Int(4) is `wanted` (Eye's loot switch).
int64_t seedForFirstInt4(int wanted) {
	for (int64_t s = 1; s < 100000; ++s) {
		watabou::Random::pushGenerator(s);
		const int got = watabou::Random::Int(4);
		watabou::Random::popGenerator();
		if (got == wanted) return s;
	}
	return -1;
}

// ---------------------------------------------------------------------------
// 1. Eye::createLoot dew branch
// ---------------------------------------------------------------------------

void testEyeDewLoot() {
	resetWorld();
	const auto level = openLevel();

	const auto eye = spd::makeRef<mobs::Eye>();
	eye->pos = 27;  // (3,3) in the 8x8 open floor

	const int64_t seed = seedForFirstInt4(0);
	check(seed >= 0, "found a seed that rolls the dew branch");
	if (seed < 0) return;

	watabou::Random::pushGenerator(seed);
	const spd::Ref<items::Item> loot = eye->createLoot();
	watabou::Random::popGenerator();

	check(loot != nullptr, "the dew branch returns loot");
	if (loot != nullptr) {
		check(loot->isInstanceOf(kDewdropName),
		      "the returned loot is a Dewdrop");
	}

	int32_t bonusHeaps = 0;
	for (const int32_t offset : watabou::PathFinder::NEIGHBOURS8) {
		const spd::Ref<items::Heap> heap = level->heaps.get(eye->pos + offset);
		if (heap != nullptr && heap->peek() != nullptr &&
		    heap->peek()->isInstanceOf(kDewdropName)) {
			++bonusHeaps;
		}
	}
	checkEq(bonusHeaps, 1, "one bonus Dewdrop lands on a neighbouring cell");
}

// ---------------------------------------------------------------------------
// 2. SpectralNecromancer::die kills a TormentedSpirit minion
// ---------------------------------------------------------------------------

void testSpectralKillsTormentedSpirit() {
	resetWorld();
	const auto level = openLevel();

	const auto spirit = spd::makeRef<mobs::TormentedSpirit>();
	spirit->pos = 20;
	actors::Actor::add(spirit);
	level->mobs.add(spirit);

	const auto necro = spd::makeRef<mobs::SpectralNecromancer>();
	necro->pos = 27;
	necro->alignment = actors::Char::Alignment::ALLY;
	spirit->alignment = actors::Char::Alignment::ALLY;
	necro->wraithIDs.add(spirit->id());

	actors::Actor::add(necro);
	level->mobs.add(necro);

	necro->die();

	check(!spirit->isAlive(),
	      "the TormentedSpirit minion dies with its SpectralNecromancer");
}

}  // namespace

int main() {
	testEyeDewLoot();
	testSpectralKillsTormentedSpirit();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
