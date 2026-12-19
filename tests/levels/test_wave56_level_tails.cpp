// SPD-MCU -- Wave 56 lane C: the level tails.
//
// WHAT THIS PINS
//  1. The BossLevels' bones-remains drop. SewerBossLevel::createItems() reads
//     Bones.get() under its pushed generator (FileUtils' root is the HAL stub's
//     scratch dir and bones.dat is seeded for depth 5), draws a room-entrance
//     position and drops each remains item through Level::drop() as a REMAINS
//     heap. The loot clears the cached depth, exactly like Java.
//  2. One non-boss quest drop per mob: DM201::rollToDropLoot() drops a
//     MetalShard and CausticSlime::rollToDropLoot() drops a GooBlob, both
//     through the real Level::drop() after the shared loot roll.
//  3. The sacrifice prize: SacrificialFire::sacrifice() with no stored prize
//     falls back to SacrificeRoom::prize() and drops the cursed weapon at the
//     fire cell; Level::occupyCell() prolongs SacrificialFire$Marked for a
//     character standing in the fire.
//
// The mobs are Lootless subclasses (lootChance 0) so the shared loot roll
// cannot add unrelated heaps; the roll itself still runs, exactly like the
// Tengu suite's LootStub convention.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"

#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Bones.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/SacrificialFire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CausticSlime.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM201.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/AntiEntropy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Bulk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Corrosion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Displacement.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Metabolism.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Multiplicity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Overgrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Stench.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Affection.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/AntiMagic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Brimstone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Camouflage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Entanglement.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Flow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Obfuscation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Potential.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Repulsion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Stone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Swiftness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Thorns.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Viscosity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Annoying.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Dazzling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Displacing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Explosive.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Friendly.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Polarized.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Pressurized.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Sacrificial.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Wayward.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Wondrous.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blazing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blooming.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Chilling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Corrupting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Elastic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Eldritch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Grim.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Kinetic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Lucky.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Projecting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Shocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Unstable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vampiric.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Venomous.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vorpal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/SewerBossLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/FileUtils.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace actors = spdn::actors;
namespace mobs = actors::mobs;
namespace blobs = actors::blobs;
namespace items = spdn::items;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Random;

constexpr const char* kSacrificialFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SacrificialFire";
constexpr const char* kSacrificialFireMarkedName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
	"SacrificialFire$Marked";
constexpr const char* kGoldName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Gold";
constexpr const char* kMetalShardName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.MetalShard";
constexpr const char* kGooBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.GooBlob";
constexpr const char* kWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";

// ---------------------------------------------------------------------------
// Family registry anchors
// ---------------------------------------------------------------------------
// Weapon.java and Armor.java instantiate these four families by NAME from
// random tables (Weapon.cpp: common/uncommon/rare enchantments + curses,
// Armor.cpp: glyphs + curses). A name-only instantiation leaves the defining
// TU unreferenced, and a static library then drops it -- including its
// SPD_REGISTER_CLASS initialiser -- so findClass() aborts at runtime. The weak
// ClassAnchor mechanism in Bundle.h covers this on linkers that extract for
// weak undefined references, but GNU ld does not, so every concrete class gets
// one strong, never-invoked factory here. The volatile array below forces each
// lambda (and therefore each class's TU) into the object; main() reads it.
//
// One entry per class, grouped by family, exactly the Java tree's concrete
// classes (helpers such as EnchantmentProc and GlyphCurseSupport excluded).
using RegistryAnchorFactory = void* (*)();

RegistryAnchorFactory volatile const kRegistryAnchors[] = {
	// Armor curses (8).
	[]() -> void* { return new items::armor::curses::AntiEntropy(); },
	[]() -> void* { return new items::armor::curses::Bulk(); },
	[]() -> void* { return new items::armor::curses::Corrosion(); },
	[]() -> void* { return new items::armor::curses::Displacement(); },
	[]() -> void* { return new items::armor::curses::Metabolism(); },
	[]() -> void* { return new items::armor::curses::Multiplicity(); },
	[]() -> void* { return new items::armor::curses::Overgrowth(); },
	[]() -> void* { return new items::armor::curses::Stench(); },
	// Armor glyphs (13).
	[]() -> void* { return new items::armor::glyphs::Affection(); },
	[]() -> void* { return new items::armor::glyphs::AntiMagic(); },
	[]() -> void* { return new items::armor::glyphs::Brimstone(); },
	[]() -> void* { return new items::armor::glyphs::Camouflage(); },
	[]() -> void* { return new items::armor::glyphs::Entanglement(); },
	[]() -> void* { return new items::armor::glyphs::Flow(); },
	[]() -> void* { return new items::armor::glyphs::Obfuscation(); },
	[]() -> void* { return new items::armor::glyphs::Potential(); },
	[]() -> void* { return new items::armor::glyphs::Repulsion(); },
	[]() -> void* { return new items::armor::glyphs::Stone(); },
	[]() -> void* { return new items::armor::glyphs::Swiftness(); },
	[]() -> void* { return new items::armor::glyphs::Thorns(); },
	[]() -> void* { return new items::armor::glyphs::Viscosity(); },
	// Weapon curses (10).
	[]() -> void* { return new items::weapon::curses::Annoying(); },
	[]() -> void* { return new items::weapon::curses::Dazzling(); },
	[]() -> void* { return new items::weapon::curses::Displacing(); },
	[]() -> void* { return new items::weapon::curses::Explosive(); },
	[]() -> void* { return new items::weapon::curses::Friendly(); },
	[]() -> void* { return new items::weapon::curses::Polarized(); },
	[]() -> void* { return new items::weapon::curses::Pressurized(); },
	[]() -> void* { return new items::weapon::curses::Sacrificial(); },
	[]() -> void* { return new items::weapon::curses::Wayward(); },
	[]() -> void* { return new items::weapon::curses::Wondrous(); },
	// Weapon enchantments (5 common, 8 uncommon, 4 rare).
	[]() -> void* { return new items::weapon::enchantments::Blazing(); },
	[]() -> void* { return new items::weapon::enchantments::Blocking(); },
	[]() -> void* { return new items::weapon::enchantments::Blooming(); },
	[]() -> void* { return new items::weapon::enchantments::Chilling(); },
	[]() -> void* { return new items::weapon::enchantments::Corrupting(); },
	[]() -> void* { return new items::weapon::enchantments::Crystal(); },
	[]() -> void* { return new items::weapon::enchantments::Elastic(); },
	[]() -> void* { return new items::weapon::enchantments::Eldritch(); },
	[]() -> void* { return new items::weapon::enchantments::Grim(); },
	[]() -> void* { return new items::weapon::enchantments::Kinetic(); },
	[]() -> void* { return new items::weapon::enchantments::Lucky(); },
	[]() -> void* { return new items::weapon::enchantments::Projecting(); },
	[]() -> void* { return new items::weapon::enchantments::Shocking(); },
	[]() -> void* { return new items::weapon::enchantments::Unstable(); },
	[]() -> void* { return new items::weapon::enchantments::Vampiric(); },
	[]() -> void* { return new items::weapon::enchantments::Venomous(); },
	[]() -> void* { return new items::weapon::enchantments::Vorpal(); },
};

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

// The smallest concrete Level, exactly like Level is abstract in Java.
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testlevels.Wave56LevelTailsTestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Fresh global state for one case; the destructor puts it back.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<actors::hero::Hero> oldHero;
	int32_t oldDepth;
	int32_t oldBranch;
	bool oldDaily;
	int32_t oldChallenges;
	spd::String oldSeedText;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level),
	      oldHero(spdn::Dungeon::hero),
	      oldDepth(spdn::Dungeon::depth),
	      oldBranch(spdn::Dungeon::branch),
	      oldDaily(spdn::Dungeon::daily),
	      oldChallenges(spdn::Dungeon::challenges),
	      oldSeedText(spdn::Dungeon::customSeedText) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::depth = 1;
		spdn::Dungeon::branch = 0;
		spdn::Dungeon::daily = false;
		spdn::Dungeon::challenges = 0;
		spdn::Dungeon::customSeedText = spd::String();
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::depth = oldDepth;
		spdn::Dungeon::branch = oldBranch;
		spdn::Dungeon::daily = oldDaily;
		spdn::Dungeon::challenges = oldChallenges;
		spdn::Dungeon::customSeedText = oldSeedText;
	}
};

// An all-floor w x h level installed as Dungeon.level. The border is forced
// solid by buildFlagMaps(), so cases use interior cells only.
spd::Ref<TestLevel> installLevel(int w = 9, int h = 9) {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(w, h);
	for (int32_t& tile : level->map) tile = levels::Terrain::EMPTY;
	level->buildFlagMaps();
	level->cleanWalls();
	spdn::Dungeon::level = level;
	return level;
}

actors::Char* g_heroChar = nullptr;
actors::Char* heroProvider() { return g_heroChar; }

// ---------------------------------------------------------------------------
// 1. BossLevel bones-remains drop
// ---------------------------------------------------------------------------

// SewerBossLevel::create() end-to-end with the standard-room table pinned to 0
// (the depth-5 table names unported rooms; the boss-room wiring itself runs).
class BonesBossLevel : public levels::SewerBossLevel {
public:
	int standardRooms(bool forceMax) override {
		(void)forceMax;
		return 0;
	}
};

void testBossBonesDrop() {
	WorldScope world;
	spdn::Dungeon::depth = 5;
	spdn::Dungeon::branch = 0;

	// Seed bones.dat for this depth: one Gold, no hero class.
	spd::Bundle bones;
	bones.putInt(spdn::Bones::LEVEL, 5);
	bones.putInt(spdn::Bones::BRANCH, 0);
	const spd::Ref<items::Gold> gold = spd::makeRef<items::Gold>();
	bones.putBundlable(spdn::Bones::ITEM, gold.get());
	check(watabou::FileUtils::bundleToFile(spdn::Bones::BONES_FILE, bones),
	      "boss bones: bones.dat is written through FileUtils");

	// Force the file read: the static cache may have been set by a past case.
	spdn::Bones::setLevelForTest(-1, -1);

	const spd::Ref<BonesBossLevel> level = spd::makeRef<BonesBossLevel>();
	spdn::Dungeon::level = level;
	Random::pushGenerator(0xB0E5);
	level->create();
	Random::popGenerator();

	checkEq(spdn::Bones::depthForTest(), 0,
	        "boss bones: the loot clears the cached depth");

	int remains = 0;
	spd::Ref<items::Heap> remainsHeap;
	// valueList() returns the list by value: keep it alive while iterating
	// (vec() only lends the temporary's vector).
	const spd::ArrayList<spd::Ref<items::Heap>> heaps =
		level->heaps.valueList();
	for (const spd::Ref<items::Heap>& heap : heaps.vec()) {
		if (heap->type == items::Heap::Type::REMAINS) {
			if (remains == 0) remainsHeap = heap;
			++remains;
		}
	}
	checkEq(remains, 1, "boss bones: exactly one REMAINS heap is dropped");
	check(remainsHeap != nullptr, "boss bones: the remains heap exists");
	if (remainsHeap != nullptr) {
		check(remainsHeap->pos != level->entrance(),
		      "boss bones: the remains miss the entrance");
		check(level->solid[static_cast<size_t>(remainsHeap->pos)] == 0,
		      "boss bones: the remains land on a non-solid cell");
		const spd::Ref<items::Item> dropped = remainsHeap->peek();
		check(dropped != nullptr && dropped->isInstanceOf(kGoldName),
		      "boss bones: the seeded Gold is the dropped remains");
	}

	// The file was rewritten with level 0 (the cleared bundle).
	spd::Bundle cleared;
	check(watabou::FileUtils::bundleFromFile(spdn::Bones::BONES_FILE, cleared),
	      "boss bones: bones.dat is rewritten");
	checkEq(cleared.getInt(spdn::Bones::LEVEL), 0,
	        "boss bones: the rewritten file is the empty remains bundle");
}

// ---------------------------------------------------------------------------
// 2. Non-boss quest drops
// ---------------------------------------------------------------------------

class LootlessDM201 : public mobs::DM201 {
public:
	float lootChance() override { return 0.0f; }
};

class LootlessCausticSlime : public mobs::CausticSlime {
public:
	float lootChance() override { return 0.0f; }
};

void testQuestDrops() {
	WorldScope world;
	const spd::Ref<actors::hero::Hero> hero =
		spd::makeRef<actors::hero::Hero>();
	hero->lvl = 1;
	spdn::Dungeon::hero = hero;
	g_heroChar = hero.get();
	spdn::Dungeon::setHeroCharProvider(&heroProvider);

	const int pos = 40;  // an interior cell of the 9x9 level

	// DM201::rollToDropLoot -> MetalShard.
	{
		const spd::Ref<TestLevel> level = installLevel();
		const spd::Ref<LootlessDM201> dm = spd::makeRef<LootlessDM201>();
		dm->pos = pos;
		Random::pushGenerator(0xD201);
		dm->rollToDropLoot();
		Random::popGenerator();

		const spd::ArrayList<spd::Ref<items::Heap>> heaps =
			level->heaps.valueList();
		checkEq(static_cast<long long>(heaps.size()), 1,
		        "DM201: exactly one heap is dropped");
		if (heaps.size() == 1) {
			const spd::Ref<items::Heap> heap = heaps.get(0);
			check(heap->peek() != nullptr &&
			          heap->peek()->isInstanceOf(kMetalShardName),
			      "DM201: the drop is a MetalShard");
			bool neighbour = false;
			for (const int32_t i :
			     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8) {
				if (heap->pos == pos + i) neighbour = true;
			}
			check(neighbour, "DM201: the shard lands on a neighbour cell");
		}
	}

	// CausticSlime::rollToDropLoot -> GooBlob.
	{
		const spd::Ref<TestLevel> level = installLevel();
		const spd::Ref<LootlessCausticSlime> slime =
			spd::makeRef<LootlessCausticSlime>();
		slime->pos = pos;
		Random::pushGenerator(0x600B);
		slime->rollToDropLoot();
		Random::popGenerator();

		const spd::ArrayList<spd::Ref<items::Heap>> heaps =
			level->heaps.valueList();
		checkEq(static_cast<long long>(heaps.size()), 1,
		        "CausticSlime: exactly one heap is dropped");
		if (heaps.size() == 1) {
			const spd::Ref<items::Heap> heap = heaps.get(0);
			check(heap->peek() != nullptr &&
			          heap->peek()->isInstanceOf(kGooBlobName),
			      "CausticSlime: the drop is a GooBlob");
		}
	}

	spdn::Dungeon::setHeroCharProvider(nullptr);
	g_heroChar = nullptr;
}

// ---------------------------------------------------------------------------
// 3. Sacrifice prize
// ---------------------------------------------------------------------------

void testSacrificePrize() {
	WorldScope world;
	spdn::Dungeon::depth = 5;

	const spd::Class* const fireType = spd::findClass(kSacrificialFireName);
	check(fireType != nullptr, "SacrificialFire is registered");
	if (fireType == nullptr) {
		return;
	}

	const int cell = 40;  // an interior cell of the 9x9 level

	// No stored prize: sacrifice() falls back to SacrificeRoom::prize().
	{
		const spd::Ref<TestLevel> level = installLevel();
		Random::pushGenerator(0x5AC5);
		const spd::Ref<blobs::Blob> fire =
			blobs::Blob::seed(cell, 1, fireType, *level);
		check(fire != nullptr, "sacrifice: the fire blob is seeded");
		if (fire != nullptr) {
			const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
			rat->pos = cell;
			static_cast<blobs::SacrificialFire&>(*fire).sacrifice(*rat);
		}
		Random::popGenerator();

		const spd::Ref<items::Heap> heap = level->heaps.get(cell);
		check(heap != nullptr,
		      "sacrifice: the prize is dropped at the fire cell");
		if (heap != nullptr) {
			const spd::Ref<items::Item> prize = heap->peek();
			check(prize != nullptr, "sacrifice: the prize heap is not empty");
			if (prize != nullptr) {
				check(prize->isInstanceOf(kWeaponName),
				      "sacrifice: the prize is a Weapon");
				check(prize->cursed, "sacrifice: the prize is cursed");
				check(prize->cursedKnown,
				      "sacrifice: the prize is curse-known");
			}
		}
	}

	// occupyCell's SacrificialFire block prolongs Marked.
	{
		const spd::Ref<TestLevel> level = installLevel();
		blobs::Blob::seed(cell, 2, fireType, *level);
		const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
		rat->pos = cell;
		level->occupyCell(*rat);
		check(rat->buff(kSacrificialFireMarkedName) != nullptr,
		      "occupyCell: a char in the fire gets SacrificialFire$Marked");
	}
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see.
	(void)spd::registeredClassCount();
	// Keep every family anchor TU in the link: volatile reads of the entries.
	for (size_t i = 0;
	     i < sizeof(kRegistryAnchors) / sizeof(kRegistryAnchors[0]); ++i) {
		(void)kRegistryAnchors[i];
	}

	// The Bones read/write goes through FileUtils: point the save layer at the
	// HAL stub's scratch root.
	hal_stub_files_reset("spd_test_wave56_level_tails");
	watabou::FileUtils::setDefaultFileProperties(
		watabou::FileUtils::FileType::Local, spd::String(""));
	Random::resetGenerators();

	testBossBonesDrop();
	testQuestDrops();
	testSacrificePrize();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("test_wave56_level_tails: all %d checks passed\n", g_checks);
	return 0;
}
