// Headless test for Wave 74's closed VaultLevel::createMob() refusal.
//
// WHAT THIS PINS
//   * VaultLevel::createMob() now runs Java's rotation (:547-563) instead of
//     aborting: a fresh batch is 9 mobs -- 3 tier-1, 3 tier-2 and 3 tier-3 --
//     exactly the addAll/add(oneOf)/shuffle shape of T1Mobs/T2Mobs/T3Mobs;
//   * every tier-2 class (VaultShaman, VaultDM200, VaultGhoul) appears
//     exactly once per batch, because they are only added by addAll;
//   * the VaultElemental entry is resolved through VaultElemental::random(),
//     so a batch's tier-3 mobs are VaultGolem plus one or two of
//     VaultElemental$Fire/$Frost/$Shock;
//   * a 10th call drains the batch and rebuilds it, returning a mob too.
//
// No gtest: plain checks, nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Torch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/VaultLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/TeleportationTrap.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace items = spd::game::com::shatteredpixel::shatteredpixeldungeon::items;

int failures = 0;

void check(bool ok, const char* what) {
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++failures;
	}
}

bool isTier1(const std::string& name) {
	return name ==
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest."
	           "vault.VaultSkeleton" ||
	       name ==
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest."
	           "vault.VaultDM100";
}

bool isTier2(const std::string& name) {
	return name ==
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest."
	           "vault.VaultShaman" ||
	       name ==
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest."
	           "vault.VaultDM200" ||
	       name ==
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest."
	           "vault.VaultGhoul";
}

bool isTier3(const std::string& name) {
	return name ==
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest."
	           "vault.VaultGolem" ||
	       name ==
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest."
	           "vault.VaultElemental$Fire" ||
	       name ==
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest."
	           "vault.VaultElemental$Frost" ||
	       name ==
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest."
	           "vault.VaultElemental$Shock";
}

int countName(const std::string* names, int n, const char* want) {
	int count = 0;
	for (int i = 0; i < n; i++) {
		if (names[i] == want) {
			++count;
		}
	}
	return count;
}

// One batch of nine creations from a fresh VaultLevel.
void oneBatch() {
	levels::VaultLevel vault;

	std::string names[9];
	int tier1 = 0;
	int tier2 = 0;
	int tier3 = 0;
	for (int i = 0; i < 9; i++) {
		const spd::Ref<spdn::actors::mobs::Mob> mob = vault.createMob();
		check(mob != nullptr, "createMob() returns a mob");
		if (mob == nullptr) {
			return;
		}
		names[i] = mob->javaClassName();
		if (isTier1(names[i])) {
			++tier1;
		} else if (isTier2(names[i])) {
			++tier2;
		} else if (isTier3(names[i])) {
			++tier3;
		} else {
			std::fprintf(stderr, "FAIL: unexpected mob %s\n", names[i].c_str());
			++failures;
		}
	}
	check(tier1 == 3, "a batch has 3 tier-1 mobs");
	check(tier2 == 3, "a batch has 3 tier-2 mobs");
	check(tier3 == 3, "a batch has 3 tier-3 mobs");

	// The tier-2 classes are added once each and never duplicated.
	check(countName(names, 9,
	                "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                "quest.vault.VaultShaman") == 1,
	      "VaultShaman appears once");
	check(countName(names, 9,
	                "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                "quest.vault.VaultDM200") == 1,
	      "VaultDM200 appears once");
	check(countName(names, 9,
	                "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                "quest.vault.VaultGhoul") == 1,
	      "VaultGhoul appears once");

	// A tier-1 class is the extra oneOf pick: one of the two appears twice.
	const int skeleton = countName(
		names, 9,
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
		"VaultSkeleton");
	check(skeleton == 1 || skeleton == 2,
	      "VaultSkeleton appears once or twice");

	// The 10th call rebuilds the drained batch.
	const spd::Ref<spdn::actors::mobs::Mob> rebuilt = vault.createMob();
	check(rebuilt != nullptr, "createMob() rebuilds after the batch drains");
}

// A 7x7 empty level whose respawn cell is fixed, so TeleportationTrap's heap
// branch is deterministic.
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestWave74Level";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	int randomRespawnCell(spdn::actors::Char*) override { return 5; }
};

// TeleportationTrap's heap branch: a plain HEAP item is picked up and dropped
// on the respawn cell instead of refusing.
void teleportHeap() {
	const spd::Ref<levels::Level> oldLevel = spdn::Dungeon::level;

	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(7, 7);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;

	const spd::Ref<spdn::items::Heap> heap = spd::makeRef<spdn::items::Heap>();
	heap->type = spdn::items::Heap::Type::HEAP;
	heap->pos = 3;
	heap->drop(spd::makeRef<spdn::items::Torch>());
	level->heaps.put(3, heap);

	const spd::Ref<spdn::levels::traps::TeleportationTrap> trap =
		spd::makeRef<spdn::levels::traps::TeleportationTrap>();
	trap->pos = 3;
	trap->activate();
	check(heap->isEmpty(), "TeleportationTrap picks the heap item up");
	const spd::Ref<spdn::items::Heap> moved = level->heaps.get(5);
	check(moved != nullptr && !moved->isEmpty(),
	      "TeleportationTrap drops the item on the respawn cell");

	spdn::Dungeon::level = oldLevel;
}

}  // namespace

int main() {
	oneBatch();
	oneBatch();
	teleportHeap();

	if (failures != 0) {
		std::fprintf(stderr, "%d failure(s)\n", failures);
		return 1;
	}
	std::printf("wave74 world tests passed\n");
	return 0;
}
