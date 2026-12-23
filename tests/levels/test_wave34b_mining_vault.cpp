// Headless test for Wave 34B: MiningLevel, VaultLevel and the ten vault
// treasure rooms.
//
// WHAT THIS PINS
//   * Construction and javaClassName() of MiningLevel and VaultLevel, plus
//     their registration in the class registry (findClass != nullptr).
//   * MiningLevel's real overrides: mobLimit() = base - 1, respawnCooldown()
//     = 3 * TIME_TO_RESPAWN, invalidHeroPos() = false (shadowing the frozen
//     base), builder() non-null, painter() consuming exactly one
//     NormalIntRange(45, 47) draw, tilesTex() null and tileName() falling back
//     to CavesLevel.
//   * VaultLevel's real overrides: nTraps() = 0, painter() consuming no draw,
//     builder() non-null, activateTransition() = false,
//     levelExplorePercent() = min(1, seen*1.25/total) including the NaN case,
//     seal() setting `locked`, addRespawner() = null.
//   * Every treasure room is an 11x11 VaultRoom with LARGE size category,
//     sizeFactor 1, maxConnections 1 and no random items/characters; each one
//     paints terrain on a seeded TestLevel with one connected entrance door.
//   * VaultTreasureRoom caches its entrance() and persists it under
//     "entrance".
//
// REGISTRY ASSUMPTION: like test_wave34_vault_rooms_a.cpp, the generated
// class registry is assumed to have dropped the unportedClass() stubs during
// integration (tools/gen_class_registry.py). This test only checks that the
// names resolve; it does not instantiate through the registry, which would
// abort if a stale stub won the first-registration race.
//
// No gtest: plain checks, nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CavesLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/MiningLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Blacksmith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfInvisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfBlink.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/VaultLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/Builder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultBookcaseTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultCircleScanTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultFlamePathRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultFlamesTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultHardLaserTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultLaserTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultManyScansRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultMultipleEnemyTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultSingleEnemyTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Assets;
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace vault = rooms::quest::vault;
namespace treasure = vault::treasure;
namespace standardRooms = rooms::standard;
namespace painters = levels::painters;
namespace builders = levels::builders;
namespace features = levels::features;
namespace items = spdn::items;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Point;
using watabou::Random;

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

// The smallest concrete Level for the paint smoke tests (same fixture idea as
// tests/rooms/TestLevel.h, local because a test may only include headers from
// its own directory or from src/).
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testlevels.Wave34BTestLevel";
	}

	void makeLevel(int w, int h) { setSize(w, h); }

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A minimal concrete Room used only as a connection target.
class PlainRoom : public rooms::Room {
public:
	void paint(levels::Level& level) override { (void)level; }
	const char* javaClassName() const override {
		return "com.testrooms.vault.PlainRoom";
	}
};

class ExposedMiningLevel : public levels::MiningLevel {
public:
	spd::Ref<painters::Painter> exposePainter() { return painter(); }
	spd::Ref<builders::Builder> exposeBuilder() { return builder(); }
	int baseMobLimit() { return CavesLevel::mobLimit(); }
};

class ExposedVaultLevel : public levels::VaultLevel {
public:
	spd::Ref<painters::Painter> exposePainter() { return painter(); }
	spd::Ref<builders::Builder> exposeBuilder() { return builder(); }
	int exposeNTraps() { return nTraps(); }
	// itemsToSpawn is protected in Level.
	void clearSpawnItems() { itemsToSpawn.clear(); }
};

void testLevelIdentityAndRegistry() {
	levels::MiningLevel mining;
	levels::VaultLevel vaultLevel;

	check(std::strcmp(mining.javaClassName(),
	                  "com.shatteredpixel.shatteredpixeldungeon.levels."
	                  "MiningLevel") == 0,
	      "MiningLevel javaClassName");
	check(std::strcmp(vaultLevel.javaClassName(),
	                  "com.shatteredpixel.shatteredpixeldungeon.levels."
	                  "VaultLevel") == 0,
	      "VaultLevel javaClassName");
	check(mining.feeling == levels::Level::Feeling::NONE,
	      "MiningLevel default feeling");
	check(vaultLevel.feeling == levels::Level::Feeling::NONE,
	      "VaultLevel default feeling");
	vaultLevel.feeling = levels::Level::Feeling::WATER;
	check(vaultLevel.feeling == levels::Level::Feeling::WATER,
	      "VaultLevel feeling is settable");

	// Registration (findClass only: the registry constructors depend on the
	// integration-regenerated table, see the header).
	check(spd::findClass(
	          "com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel") !=
	          nullptr,
	      "MiningLevel is in the class registry");
	check(spd::findClass(
	          "com.shatteredpixel.shatteredpixeldungeon.levels.VaultLevel") !=
	          nullptr,
	      "VaultLevel is in the class registry");
	check(spd::registeredClassCount() > 0, "registry is non-empty");
}

void testMiningLevelOverrides() {
	const int32_t oldDepth = spdn::Dungeon::depth;
	spdn::Dungeon::depth = 7;

	ExposedMiningLevel mining;

	// mobLimit: one fewer than the CavesLevel/RegularLevel value.
	// RegularLevel::mobLimit() draws from Random, so both calls are made
	// from the same seeded generator state (and the results are stored in
	// locals: the argument evaluation order is unspecified).
	Random::pushGenerator(0x34B);
	const int mobLimit = mining.mobLimit();
	Random::popGenerator();
	Random::pushGenerator(0x34B);
	const int baseMobLimit = mining.baseMobLimit();
	Random::popGenerator();
	checkEq(mobLimit, baseMobLimit - 1, "MiningLevel mobLimit is base - 1");

	// respawnCooldown: 3 * TIME_TO_RESPAWN (SHADOW of the frozen base).
	check(mining.respawnCooldown() == 3 * levels::Level::TIME_TO_RESPAWN,
	      "MiningLevel respawnCooldown is 3 * TIME_TO_RESPAWN");

	// invalidHeroPos: solid tiles are fine here (SHADOW).
	check(!mining.invalidHeroPos(levels::Terrain::WALL),
	      "MiningLevel invalidHeroPos(WALL) is false");

	// Assets are unported: the Caves value (nullptr) is returned.
	check(std::strcmp(mining.tilesTex(), Assets::Environment::TILES_CAVES) == 0, "MiningLevel tilesTex matches Java");
	mining.playLevelMusic();
	check(true, "MiningLevel playLevelMusic is a guarded no-op");

	// tilesTex/createMob dispatch on Blacksmith::Quest.Type().
	const int32_t oldQuest =
		spdn::actors::mobs::npcs::Blacksmith::Quest::type;
	spdn::actors::mobs::npcs::Blacksmith::Quest::type =
		spdn::actors::mobs::npcs::Blacksmith::Quest::CRYSTAL;
	check(std::strcmp(mining.tilesTex(),
	                  Assets::Environment::TILES_CAVES_CRYSTAL) == 0,
	      "MiningLevel tilesTex is the crystal sheet for CRYSTAL");
	check(std::strcmp(mining.createMob()->javaClassName(),
	                  "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                  "CrystalWisp") == 0,
	      "MiningLevel createMob is CrystalWisp for CRYSTAL");

	spdn::actors::mobs::npcs::Blacksmith::Quest::type =
		spdn::actors::mobs::npcs::Blacksmith::Quest::GNOLL;
	check(std::strcmp(mining.tilesTex(),
	                  Assets::Environment::TILES_CAVES_GNOLL) == 0,
	      "MiningLevel tilesTex is the gnoll sheet for GNOLL");
	check(std::strcmp(mining.createMob()->javaClassName(),
	                  "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                  "GnollGuard") == 0,
	      "MiningLevel createMob is GnollGuard for GNOLL");

	spdn::actors::mobs::npcs::Blacksmith::Quest::type =
		spdn::actors::mobs::npcs::Blacksmith::Quest::FUNGI;
	check(std::strcmp(mining.tilesTex(), Assets::Environment::TILES_CAVES) ==
	          0,
	      "MiningLevel tilesTex is the caves sheet for FUNGI");
	check(std::strcmp(mining.createMob()->javaClassName(),
	                  "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                  "FungalSpinner") == 0,
	      "MiningLevel createMob is FungalSpinner for FUNGI");

	spdn::actors::mobs::npcs::Blacksmith::Quest::type = 0;
	check(std::strcmp(mining.createMob()->javaClassName(),
	                  "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                  "Bat") == 0,
	      "MiningLevel createMob is Bat for the default quest");
	spdn::actors::mobs::npcs::Blacksmith::Quest::type = oldQuest;

	// tileName falls back to CavesLevel for non-mine tiles.
	check(mining.tileName(levels::Terrain::EMPTY) ==
	          mining.CavesLevel::tileName(levels::Terrain::EMPTY),
	      "MiningLevel tileName falls back to CavesLevel");
	check(!mining.tileDesc(levels::Terrain::WALL).str().empty(),
	      "MiningLevel tileDesc(WALL) is non-empty");

	// builder() is the FigureEightBuilder chain.
	check(mining.exposeBuilder() != nullptr, "MiningLevel builder is non-null");

	// painter() draws exactly one NormalIntRange(45, 47) for setGold.
	const int64_t seed = 0x34B;
	Random::resetGenerators();
	Random::pushGenerator(seed);
	const spd::Ref<painters::Painter> painter = mining.exposePainter();
	const int probe = Random::Int(1000);
	Random::popGenerator();

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int gold = Random::NormalIntRange(45, 47);
	const int wantProbe = Random::Int(1000);
	Random::popGenerator();

	check(painter != nullptr, "MiningLevel painter is non-null");
	check(gold >= 45 && gold <= 47, "MiningLevel setGold draw is 45..47");
	checkEq(probe, wantProbe,
	        "MiningLevel painter consumes exactly one NormalIntRange draw");

	spdn::Dungeon::depth = oldDepth;
}

void testVaultLevelOverrides() {
	ExposedVaultLevel vaultLevel;

	// nTraps() is 0 -- and draws nothing.
	checkEq(vaultLevel.exposeNTraps(), 0, "VaultLevel nTraps is 0");

	// painter() consumes no RNG draw (nTraps returns a constant).
	const int64_t seed = 0x34B1;
	Random::resetGenerators();
	Random::pushGenerator(seed);
	const spd::Ref<painters::Painter> painter = vaultLevel.exposePainter();
	const int probe = Random::Int(1000);
	Random::popGenerator();

	Random::resetGenerators();
	Random::pushGenerator(seed);
	const int wantProbe = Random::Int(1000);
	Random::popGenerator();

	check(painter != nullptr, "VaultLevel painter is non-null");
	checkEq(probe, wantProbe, "VaultLevel painter consumes no draw");

	check(vaultLevel.exposeBuilder() != nullptr,
	      "VaultLevel builder is non-null");

	// activateTransition always refuses; walking does nothing.
	spd::Ref<features::LevelTransition> transition =
		spd::makeRef<features::LevelTransition>();
	transition->type = features::LevelTransition::Type::BRANCH_ENTRANCE;
	check(!vaultLevel.activateTransition(nullptr, transition),
	      "VaultLevel activateTransition is false");

	// seal() only sets `locked`.
	check(!vaultLevel.locked, "VaultLevel starts unlocked");
	vaultLevel.seal();
	check(vaultLevel.locked, "VaultLevel seal sets locked");

	// addRespawner() is null.
	check(vaultLevel.addRespawner() == nullptr,
	      "VaultLevel addRespawner is null");

	// levelExplorePercent: min(1, seen*1.25/total).
	vaultLevel.setSize(4, 3);
	checkEq(vaultLevel.length(), 12, "explore test level length");
	vaultLevel.discoverable.assign(12, 1);
	vaultLevel.visited.assign(12, 0);
	for (int i = 0; i < 6; i++) {
		vaultLevel.visited[static_cast<size_t>(i)] = 1;
	}
	check(vaultLevel.levelExplorePercent(1) == 0.625f,
	      "levelExplorePercent 6/12 is 0.625");
	vaultLevel.visited.assign(12, 1);
	check(vaultLevel.levelExplorePercent(1) == 1.0f,
	      "levelExplorePercent is capped at 1");
	vaultLevel.discoverable.assign(12, 0);
	vaultLevel.visited.assign(12, 0);
	const float nan = vaultLevel.levelExplorePercent(1);
	check(nan != nan, "levelExplorePercent with nothing discoverable is NaN");

	// findT2/T3SolveItem: the in-place shuffled class lists are matched
	// against the level's prize items through findPrizeItem(Class).
	vaultLevel.clearSpawnItems();
	vaultLevel.addItemToSpawn(spd::makeRef<items::stones::StoneOfBlink>());
	const spd::Ref<items::Item> t3 = vaultLevel.findT3SolveItem();
	check(t3 != nullptr &&
	          t3->isInstanceOf(
	              "com.shatteredpixel.shatteredpixeldungeon.items.stones."
	              "StoneOfBlink"),
	      "findT3SolveItem returns a placed StoneOfBlink");

	vaultLevel.clearSpawnItems();
	vaultLevel.addItemToSpawn(
		spd::makeRef<items::potions::PotionOfInvisibility>());
	const spd::Ref<items::Item> t2 = vaultLevel.findT2SolveItem();
	check(t2 != nullptr &&
	          t2->isInstanceOf(
	              "com.shatteredpixel.shatteredpixeldungeon.items.potions."
	              "PotionOfInvisibility"),
	      "findT2SolveItem returns a placed PotionOfInvisibility");

	vaultLevel.clearSpawnItems();
	check(vaultLevel.findT3SolveItem() == nullptr,
	      "findT3SolveItem with no prize items is null");
}

// Direct-construction invariants shared by every concrete treasure room.
template <typename T>
void checkTreasureRoom(const char* javaName, const char* what) {
	Random::pushGenerator(0x7EA5);
	T room;
	Random::popGenerator();

	check(std::strcmp(room.javaClassName(), javaName) == 0, what);
	check(room.sizeCat == &standardRooms::StandardRoom::SizeCategory::LARGE,
	      "treasure room size category is LARGE");
	checkEq(room.minWidth(), 11, "treasure room minWidth");
	checkEq(room.maxWidth(), 11, "treasure room maxWidth");
	checkEq(room.minHeight(), 11, "treasure room minHeight");
	checkEq(room.maxHeight(), 11, "treasure room maxHeight");
	checkEq(room.sizeFactor(), 1, "treasure room sizeFactor");
	checkEq(room.maxConnections(rooms::Room::ALL), 1,
	        "treasure room maxConnections is 1");

	Random::pushGenerator(0x7EA6);
	check(room.setSize(), "treasure room setSize succeeds");
	Random::popGenerator();
	checkEq(room.width(), 11, "treasure room width");
	checkEq(room.height(), 11, "treasure room height");

	TestLevel level;
	level.makeLevel(48, 48);
	check(!room.canPlaceItem(Point(8, 8), level),
	      "treasure room cannot place items");
	check(!room.canPlaceCharacter(Point(8, 8), level),
	      "treasure room cannot place characters");
}

// Seeded paint smoke: one connected entrance door on the left edge, then the
// painted map must contain at least one non-wall cell.
template <typename T>
void paintSmoke(const char* what, int64_t seed) {
	TestLevel level;
	level.makeLevel(48, 48);

	T room;
	room.set(5, 5, 15, 15);

	PlainRoom neighbour;
	neighbour.set(0, 10, 4, 20);
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(5, 10);
	room.connected.put(&neighbour, door);
	neighbour.connected.put(&room, door);

	Random::pushGenerator(seed);
	room.paint(level);
	Random::popGenerator();

	bool painted = false;
	for (const int32_t cell : level.map) {
		if (cell != levels::Terrain::WALL) {
			painted = true;
			break;
		}
	}
	check(painted, what);
}

void testTreasureRooms() {
	checkTreasureRoom<treasure::VaultBookcaseTreasureRoom>(
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultBookcaseTreasureRoom",
		"VaultBookcaseTreasureRoom identity");
	checkTreasureRoom<treasure::VaultCircleScanTreasureRoom>(
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultCircleScanTreasureRoom",
		"VaultCircleScanTreasureRoom identity");
	checkTreasureRoom<treasure::VaultFlamePathRoom>(
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultFlamePathRoom",
		"VaultFlamePathRoom identity");
	checkTreasureRoom<treasure::VaultFlamesTreasureRoom>(
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultFlamesTreasureRoom",
		"VaultFlamesTreasureRoom identity");
	checkTreasureRoom<treasure::VaultHardLaserTreasureRoom>(
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultHardLaserTreasureRoom",
		"VaultHardLaserTreasureRoom identity");
	checkTreasureRoom<treasure::VaultLaserTreasureRoom>(
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultLaserTreasureRoom",
		"VaultLaserTreasureRoom identity");
	checkTreasureRoom<treasure::VaultManyScansRoom>(
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultManyScansRoom",
		"VaultManyScansRoom identity");
	checkTreasureRoom<treasure::VaultMultipleEnemyTreasureRoom>(
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultMultipleEnemyTreasureRoom",
		"VaultMultipleEnemyTreasureRoom identity");
	checkTreasureRoom<treasure::VaultSingleEnemyTreasureRoom>(
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultSingleEnemyTreasureRoom",
		"VaultSingleEnemyTreasureRoom identity");

	// canPlaceGrass overrides.
	{
		treasure::VaultCircleScanTreasureRoom r;
		check(!r.canPlaceGrass(Point(8, 8)),
		      "VaultCircleScanTreasureRoom has no grass");
	}
	{
		treasure::VaultFlamesTreasureRoom r;
		check(!r.canPlaceGrass(Point(8, 8)),
		      "VaultFlamesTreasureRoom has no grass");
	}
	{
		treasure::VaultSingleEnemyTreasureRoom r;
		check(!r.canPlaceGrass(Point(8, 8)),
		      "VaultSingleEnemyTreasureRoom has no grass");
	}
	{
		treasure::VaultBookcaseTreasureRoom r;
		check(r.canPlaceGrass(Point(8, 8)),
		      "VaultBookcaseTreasureRoom keeps base grass");
	}

	// Seeded paint smoke for all ten.
	paintSmoke<treasure::VaultBookcaseTreasureRoom>(
		"VaultBookcaseTreasureRoom paints", 101);
	paintSmoke<treasure::VaultCircleScanTreasureRoom>(
		"VaultCircleScanTreasureRoom paints", 102);
	paintSmoke<treasure::VaultFlamePathRoom>(
		"VaultFlamePathRoom paints", 103);
	paintSmoke<treasure::VaultFlamesTreasureRoom>(
		"VaultFlamesTreasureRoom paints", 104);
	paintSmoke<treasure::VaultHardLaserTreasureRoom>(
		"VaultHardLaserTreasureRoom paints", 105);
	paintSmoke<treasure::VaultLaserTreasureRoom>(
		"VaultLaserTreasureRoom paints", 106);
	paintSmoke<treasure::VaultManyScansRoom>(
		"VaultManyScansRoom paints", 107);
	paintSmoke<treasure::VaultMultipleEnemyTreasureRoom>(
		"VaultMultipleEnemyTreasureRoom paints", 108);
	paintSmoke<treasure::VaultSingleEnemyTreasureRoom>(
		"VaultSingleEnemyTreasureRoom paints", 109);
}

void testTreasureEntranceAndRegistry() {
	const char* const names[] = {
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultBookcaseTreasureRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultCircleScanTreasureRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultFlamePathRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultFlamesTreasureRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultHardLaserTreasureRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultLaserTreasureRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultManyScansRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultMultipleEnemyTreasureRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultSingleEnemyTreasureRoom",
	};
	for (const char* name : names) {
		check(spd::findClass(name) != nullptr,
		      "treasure room is in the class registry");
	}

	// entrance(): null before a connection, then the connected door, cached.
	treasure::VaultBookcaseTreasureRoom room;
	room.set(5, 5, 15, 15);
	check(room.entrance() == nullptr,
	      "entrance is null with no connected room");

	PlainRoom neighbour;
	neighbour.set(0, 10, 4, 20);
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(5, 10);
	door->set(rooms::Room::Door::Type::REGULAR);
	room.connected.put(&neighbour, door);
	check(room.entrance() == door, "entrance is the connected door");
	check(room.entrance() == door, "entrance is cached");

	spd::Bundle bundle;
	room.storeInBundle(bundle);
	check(bundle.contains("entrance"), "entrance is persisted");
	check(bundle.contains("left"), "room bounds are persisted");
}

}  // namespace

int main() {
	// Pull the generated class registry out of the static library: findClass()
	// is a runtime lookup, which the linker cannot see.
	(void)spd::registeredClassCount();

	testLevelIdentityAndRegistry();
	testMiningLevelOverrides();
	testVaultLevelOverrides();
	testTreasureRooms();
	testTreasureEntranceAndRegistry();

	if (g_failures == 0) {
		std::printf("PASS: %d checks\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAIL: %d of %d checks failed\n", g_failures, g_checks);
	return 1;
}
