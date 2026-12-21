// Wave 68 lane B: Level::seal()/unseal() virtual dispatch and the sealed
// resurrect preserve list.
//
// WHAT THIS PINS
//   1. A call through `Level&` reaches SewerBossLevel's seal()/unseal()
//      overrides: the entrance tile flips ENTRANCE -> WATER -> ENTRANCE, the
//      boss-challenge flag is set on seal, and LockedFloor attaches/detaches.
//      Before Wave 68 the base declaration was non-virtual, so the same call
//      ran Level's body only and none of the boss extras happened.
//   2. Level::getItemsToPreserveFromSealedResurrect() (Level.java:667-688):
//      HEAP items are kept with a Bomb's fuse cleared, non-HEAP heaps are
//      skipped, a mob's PinCushion stuck items are harvested, and the hero's
//      HeavyBoomerang$CircleBack is cancelled into the list only when its
//      activeDepth() matches Dungeon.depth.
//   3. The unseal path: `locked` cleared, entrance restored, LockedFloor gone.
//
// No gtest: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PinCushion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/HeavyBoomerang.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/SewerBossLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/watabou/utils/Point.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace hero_ns = actors::hero;
namespace mobs = actors::mobs;
namespace items = spdn::items;
namespace missiles = items::weapon::missiles;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Point;

constexpr const char* kLockedFloorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";
constexpr const char* kPinCushionName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion";
constexpr const char* kCircleBackName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"HeavyBoomerang$CircleBack";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what.c_str());
		++g_failures;
	}
}

// A concrete Level for the preserve-list test; Level's abstract hooks are the
// only ones needed.
class TestLevel : public levels::Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.testwave68.PreserveLevel";
	}
};

actors::Char* dungeonHeroChar() { return spdn::Dungeon::hero.get(); }

// ---------------------------------------------------------------------------
// 1. Level& seal/unseal dispatches to SewerBossLevel's overrides.
// ---------------------------------------------------------------------------

void testVirtualSealDispatch() {
	const spd::Ref<levels::SewerBossLevel> level =
		spd::makeRef<levels::SewerBossLevel>();
	level->setSize(10, 10);
	const int entranceCell = level->pointToCell(Point(5, 5));
	level->transitions.add(spd::makeRef<levels::features::LevelTransition>(
		*level, entranceCell,
		levels::features::LevelTransition::Type::REGULAR_ENTRANCE));
	level->map[static_cast<size_t>(entranceCell)] = levels::Terrain::ENTRANCE;

	const spd::Ref<levels::Level> oldLevel = spdn::Dungeon::level;
	const spd::Ref<hero_ns::Hero> oldHero = spdn::Dungeon::hero;
	const bool oldQualified = spdn::Statistics::qualifiedForBossChallengeBadge;

	spdn::Dungeon::level = level;
	spdn::Dungeon::hero = spd::makeRef<hero_ns::Hero>();
	spdn::Dungeon::setHeroCharProvider(&dungeonHeroChar);
	spdn::Statistics::qualifiedForBossChallengeBadge = false;

	// The whole point: a base reference, not a SewerBossLevel one.
	levels::Level& base = *level;

	base.seal();
	check(level->locked, "Level& seal sets locked");
	check(level->map[static_cast<size_t>(entranceCell)] ==
	          levels::Terrain::WATER,
	      "Level& seal dispatches to SewerBossLevel::seal (entrance WATER)");
	check(spdn::Statistics::qualifiedForBossChallengeBadge,
	      "Level& seal runs the boss override's badge flag");
	check(spdn::Dungeon::hero->buff(kLockedFloorName) != nullptr,
	      "Level& seal attaches LockedFloor to the hero");

	base.seal();  // idempotent through the override
	check(level->locked, "a second Level& seal keeps the level locked");
	check(level->map[static_cast<size_t>(entranceCell)] ==
	          levels::Terrain::WATER,
	      "a second Level& seal is a no-op");

	base.unseal();
	check(!level->locked, "Level& unseal clears locked");
	check(level->map[static_cast<size_t>(entranceCell)] ==
	          levels::Terrain::ENTRANCE,
	      "Level& unseal dispatches to SewerBossLevel::unseal (entrance back)");
	check(spdn::Dungeon::hero->buff(kLockedFloorName) == nullptr,
	      "Level& unseal detaches LockedFloor");

	base.unseal();  // idempotent
	check(!level->locked, "a second Level& unseal is a no-op");

	spdn::Dungeon::level = oldLevel;
	spdn::Dungeon::hero = oldHero;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Statistics::qualifiedForBossChallengeBadge = oldQualified;
}

// ---------------------------------------------------------------------------
// 2. The preserve list.
// ---------------------------------------------------------------------------

void testPreserveList() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(10, 10);

	const spd::Ref<levels::Level> oldLevel = spdn::Dungeon::level;
	const spd::Ref<hero_ns::Hero> oldHero = spdn::Dungeon::hero;
	const int32_t oldDepth = spdn::Dungeon::depth;

	spdn::Dungeon::level = level;
	spdn::Dungeon::hero = spd::makeRef<hero_ns::Hero>();
	spdn::Dungeon::setHeroCharProvider(&dungeonHeroChar);
	spdn::Dungeon::depth = 7;

	// A plain HEAP holding a lit Bomb: preserved, fuse cleared.
	const spd::Ref<items::Heap> heap = spd::makeRef<items::Heap>();
	heap->pos = 12;
	heap->type = items::Heap::Type::HEAP;
	const spd::Ref<items::bombs::Bomb> bomb =
		spd::makeRef<items::bombs::Bomb>();
	bomb->fuse = spd::makeRef<items::bombs::Bomb::Fuse>();
	heap->drop(bomb);
	level->heaps.put(heap->pos, heap);

	// A non-HEAP heap: its items are NOT preserved.
	const spd::Ref<items::Heap> chest = spd::makeRef<items::Heap>();
	chest->pos = 13;
	chest->type = items::Heap::Type::CHEST;
	const spd::Ref<items::Item> chestItem = spd::makeRef<items::Item>();
	chest->drop(chestItem);
	level->heaps.put(chest->pos, chest);

	// A mob stuck with missiles through PinCushion.
	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = 14;
	level->mobs.add(rat);
	const spd::Ref<buffs::PinCushion> cushion =
		buffs::Buff::affect<buffs::PinCushion>(rat, kPinCushionName);
	const spd::Ref<missiles::HeavyBoomerang> stuck =
		spd::makeRef<missiles::HeavyBoomerang>();
	cushion->stick(stuck);

	// A CircleBack that is NOT active on this depth: not preserved, kept.
	const spd::Ref<missiles::HeavyBoomerang> returning =
		spd::makeRef<missiles::HeavyBoomerang>();
	buffs::Buff::append<missiles::HeavyBoomerang::CircleBack>(
		spdn::Dungeon::hero, kCircleBackName)
		->setup(returning, 0, 0, spdn::Dungeon::depth + 1, spdn::Dungeon::branch);

	spd::ArrayList<spd::Ref<items::Item>> preserved =
		level->getItemsToPreserveFromSealedResurrect();

	bool hasBomb = false;
	bool hasStuck = false;
	bool hasChestItem = false;
	for (const spd::Ref<items::Item>& item : preserved.vec()) {
		if (item == bomb) hasBomb = true;
		if (item == stuck) hasStuck = true;
		if (item == chestItem) hasChestItem = true;
	}
	check(hasBomb, "the HEAP Bomb is preserved");
	check(bomb->fuse == nullptr, "the preserved Bomb's fuse is cleared");
	check(hasStuck, "the PinCushion's stuck missile is preserved");
	check(!hasChestItem, "a non-HEAP heap's item is not preserved");
	check(preserved.size() == 2,
	      "only the HEAP Bomb and the stuck missile are preserved");
	check(spdn::Dungeon::hero->buff(kCircleBackName) != nullptr,
	      "an off-depth CircleBack is not cancelled");

	// Now a CircleBack active on this depth: cancelled into the list.
	spdn::Dungeon::hero->buff(kCircleBackName)->detach();
	const spd::Ref<missiles::HeavyBoomerang> active =
		spd::makeRef<missiles::HeavyBoomerang>();
	buffs::Buff::append<missiles::HeavyBoomerang::CircleBack>(
		spdn::Dungeon::hero, kCircleBackName)
		->setup(active, 0, 0, spdn::Dungeon::depth, spdn::Dungeon::branch);

	preserved = level->getItemsToPreserveFromSealedResurrect();
	bool hasActive = false;
	for (const spd::Ref<items::Item>& item : preserved.vec()) {
		if (item == active) hasActive = true;
	}
	check(hasActive, "the active CircleBack's boomerang is preserved");
	check(spdn::Dungeon::hero->buff(kCircleBackName) == nullptr,
	      "the active CircleBack is cancelled");
	check(preserved.size() == 3,
	      "the second call adds the returning boomerang");

	spdn::Dungeon::level = oldLevel;
	spdn::Dungeon::hero = oldHero;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::depth = oldDepth;
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see (Buff::append uses it).
	(void)spd::registeredClassCount();

	testVirtualSealDispatch();
	testPreserveList();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("test_wave68_seal: all %d checks passed\n", g_checks);
	return 0;
}
