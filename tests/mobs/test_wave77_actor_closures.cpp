// Wave 77 lane A: actor refusal closures that have runtime-visible behaviour.
//
// WHAT THIS PINS
//  1. Mob::createLoot() with no loot slot: Java's else branch is `(Item)loot`
//     with a null loot, so it returns null. The port now returns null
//     instead of refusing (the Item-instance form has no slot, see Mob.h).
//  2. WarpBeacon$WarpBeaconTracker::fx(true) at the beacon's depth: the
//     CellEmitter pour runs, and without a live GameScene the emitter factory
//     answers null, so the tracker stays emitter-less instead of refusing.
//     fx(false) then has nothing to switch off.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/mage/WarpBeacon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace {

namespace game =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace mage = game::actors::hero::abilities::mage;
namespace items = spd::game::com::shatteredpixel::shatteredpixeldungeon::items;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

// Every test starts from a blank world.
void resetWorld() {
	game::Dungeon::resetRun();
	spd::game::com::watabou::utils::Random::resetGenerators();
}

// 1. Mob::createLoot with no loot slot.
void testCreateLootNoLoot() {
	resetWorld();
	const auto m = spd::makeRef<testmobs::MobTestMob>();
	check(m->loot == nullptr, "a plain Mob has no Class loot");
	check(!m->lootCategory.has_value(), "a plain Mob has no Category loot");

	const spd::Ref<game::items::Item> loot = m->createLoot();
	check(loot == nullptr,
	      "createLoot with no loot returns null like Java's (Item)null");
}

// 2. WarpBeaconTracker::fx at the matching depth, headless.
void testWarpBeaconFxHeadless() {
	resetWorld();
	const auto level = spd::makeRef<testmobs::TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	game::Dungeon::depth = 3;

	const auto tracker = spd::makeRef<mage::WarpBeaconTracker>();
	tracker->pos = 40;
	tracker->depth = 3;  // matches Dungeon.depth

	tracker->fx(true);
	check(tracker->e == nullptr,
	      "no GameScene means the emitter factory returns null");

	tracker->fx(false);
	check(tracker->e == nullptr, "fx(false) with no emitter is a no-op");
}

}  // namespace

int main() {
	testCreateLootNoLoot();
	testWarpBeaconFxHeadless();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
