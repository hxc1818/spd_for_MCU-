// Headless test for Wave 34A: the sixteen vault room classes.
//
// WHAT THIS PINS
//   * Construction of every concrete vault room, both directly and through the
//     class registry (spd::newInstance), with javaClassName() equal to the
//     registry key.
//   * The fixed dimensions: 11x11 for plain VaultRoom subclasses, 21x11 or
//     11x21 for the VaultLongRoom family, 21x21 for VaultFinalRoom.
//   * VaultRoom's size policy: size category LARGE ({0,1,0}), no merging,
//     sizeFactor 1 (2 for the long rooms).
//   * A deterministic paint smoke test on a TestLevel with a fixed Random
//     seed: every room paints at least one non-wall cell without aborting.
//     VaultFinalRoom is painted with one connected door because entrance()
//     is non-null there in Java too.
//
// REGISTRY ASSUMPTION: the generated class registry must have dropped the
// unportedClass() stubs for the vault rooms (tools/gen_class_registry.py runs
// as part of integration). The generated table keeps the FIRST registration
// for a name, so a stale stub would win over the room's own SPD_REGISTER_CLASS
// depending on link order and abort. The room sources cannot edit that table.
//
// No gtest: plain checks, nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "TestLevel.h"
#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultAlternatingFireRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultCircleRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultCrossRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultEnemyCenterRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultFinalRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultHallwayRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultLasersRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultLongRingsRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultLongRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultQuadrantsRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultRingRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultRingsRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultSimpleEnemyTreasureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultTokensRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace rooms = spdn::levels::rooms;
namespace vaultRooms = rooms::quest::vault;
namespace standardRooms = rooms::standard;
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

// A minimal concrete Room for the VaultFinalRoom door setup.
class PlainRoom : public rooms::Room {
public:
	void paint(spdn::levels::Level& level) override { (void)level; }
	const char* javaClassName() const override {
		return "com.testrooms.vault.PlainRoom";
	}
};

// Direct construction, size, and paint smoke for one room class. T is a
// concrete room; it must be default-constructible.
template <typename T>
void paintSmoke(const char* what, int l, int t, int r, int b, int64_t seed) {
	testrooms::TestLevel level;
	level.makeLevel(48, 48);

	Random::pushGenerator(seed);
	T room;
	room.set(l, t, r, b);
	room.paint(level);
	Random::popGenerator();

	bool painted = false;
	for (const int32_t cell : level.map) {
		if (cell != spdn::levels::Terrain::WALL) {
			painted = true;
			break;
		}
	}
	check(painted, what);
}

void testConstructionAndRegistry() {
	const char* const names[] = {
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultAlternatingFireRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultCircleRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultCrossRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultEnemyCenterRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultFinalRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultHallwayRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultLasersRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultLongRingsRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultQuadrantsRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultRingRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultRingsRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultSimpleEnemyTreasureRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultTokensRoom",
	};

	Random::pushGenerator(2026);
	for (const char* name : names) {
		check(spd::findClass(name) != nullptr, "vault room is registered");
		spd::Bundlable* inst = spd::newInstance(name);
		check(inst != nullptr, "vault room constructs through the registry");
		if (inst != nullptr) {
			check(std::strcmp(inst->javaClassName(), name) == 0,
			      "javaClassName is the registry key");
			delete inst;
		}
	}
	Random::popGenerator();
}

void testDimensionsAndSizePolicy() {
	Random::pushGenerator(1234);

	// Plain VaultRoom subclasses: LARGE, 11x11, no merge, sizeFactor 1.
	{
		vaultRooms::VaultRingRoom room;
		check(room.sizeCat == &standardRooms::StandardRoom::SizeCategory::LARGE,
		      "VaultRoom size category is LARGE");
		checkEq(room.minWidth(), 11, "VaultRoom minWidth");
		checkEq(room.maxWidth(), 11, "VaultRoom maxWidth");
		checkEq(room.minHeight(), 11, "VaultRoom minHeight");
		checkEq(room.maxHeight(), 11, "VaultRoom maxHeight");
		checkEq(room.sizeFactor(), 1, "VaultRoom sizeFactor");
		check(room.setSize(), "VaultRoom setSize succeeds");
		checkEq(room.width(), 11, "VaultRoom width");
		checkEq(room.height(), 11, "VaultRoom height");

		testrooms::TestLevel level;
		level.makeLevel(48, 48);
		vaultRooms::VaultRingsRoom other;
		other.set(16, 5, 26, 15);
		check(!room.canMerge(level, other, Point(15, 10),
		                     spdn::levels::Terrain::EMPTY),
		      "VaultRoom never merges");
	}

	// Long family: one side 21, the other 11; sizeFactor 2.
	{
		vaultRooms::VaultHallwayRoom room;
		check(room.setSize(), "VaultLongRoom setSize succeeds");
		const bool wideShape = room.width() == 21 && room.height() == 11;
		const bool tallShape = room.width() == 11 && room.height() == 21;
		check(wideShape || tallShape, "VaultLongRoom is 21x11 or 11x21");
		checkEq(room.sizeFactor(), 2, "VaultLongRoom sizeFactor");
	}

	// The final room is a SpecialRoom: fixed 21x21, exit, no size category.
	{
		vaultRooms::VaultFinalRoom room;
		checkEq(room.minWidth(), 21, "VaultFinalRoom minWidth");
		checkEq(room.maxWidth(), 21, "VaultFinalRoom maxWidth");
		checkEq(room.minHeight(), 21, "VaultFinalRoom minHeight");
		checkEq(room.maxHeight(), 21, "VaultFinalRoom maxHeight");
		check(room.isExit(), "VaultFinalRoom is an exit");
		check(room.setSize(), "VaultFinalRoom setSize succeeds");
		checkEq(room.width(), 21, "VaultFinalRoom width");
		checkEq(room.height(), 21, "VaultFinalRoom height");
	}

	Random::popGenerator();
}

void testPaintSmoke() {
	// 11x11 plain vault rooms at (5,5)-(15,15) of a 48x48 map.
	paintSmoke<vaultRooms::VaultAlternatingFireRoom>(
		"VaultAlternatingFireRoom paints", 5, 5, 15, 15, 11);
	paintSmoke<vaultRooms::VaultCircleRoom>("VaultCircleRoom paints", 5, 5,
	                                       15, 15, 12);
	paintSmoke<vaultRooms::VaultCrossRoom>("VaultCrossRoom paints", 5, 5, 15,
	                                      15, 13);
	paintSmoke<vaultRooms::VaultEnemyCenterRoom>(
		"VaultEnemyCenterRoom paints", 5, 5, 15, 15, 14);
	paintSmoke<vaultRooms::VaultEntranceRoom>("VaultEntranceRoom paints", 5, 5,
	                                         15, 15, 15);
	paintSmoke<vaultRooms::VaultLasersRoom>("VaultLasersRoom paints", 5, 5, 15,
	                                       15, 16);
	paintSmoke<vaultRooms::VaultQuadrantsRoom>("VaultQuadrantsRoom paints", 5,
	                                          5, 15, 15, 17);
	paintSmoke<vaultRooms::VaultRingRoom>("VaultRingRoom paints", 5, 5, 15, 15,
	                                     18);
	paintSmoke<vaultRooms::VaultRingsRoom>("VaultRingsRoom paints", 5, 5, 15,
	                                      15, 19);
	paintSmoke<vaultRooms::VaultSimpleEnemyTreasureRoom>(
		"VaultSimpleEnemyTreasureRoom paints", 5, 5, 15, 15, 20);

	// Long rooms: 21x11 so wide() follows the dimensions.
	paintSmoke<vaultRooms::VaultHallwayRoom>("VaultHallwayRoom paints", 5, 5,
	                                        25, 15, 21);
	paintSmoke<vaultRooms::VaultLongRingsRoom>(
		"VaultLongRingsRoom paints", 5, 5, 25, 15, 22);
	paintSmoke<vaultRooms::VaultTokensRoom>("VaultTokensRoom paints", 5, 5, 25,
	                                       15, 23);
}

void testFinalRoomPaint() {
	testrooms::TestLevel level;
	level.makeLevel(48, 48);

	vaultRooms::VaultFinalRoom room;
	room.set(5, 5, 25, 25);

	// VaultFinalRoom::paint dereferences entrance(), exactly like Java; give
	// it one connected door on the left edge.
	PlainRoom neighbour;
	neighbour.set(0, 10, 4, 20);
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(5, 15);
	room.connected.put(&neighbour, door);
	neighbour.connected.put(&room, door);

	Random::pushGenerator(24);
	room.paint(level);
	Random::popGenerator();

	check(room.entryDoor.has_value(), "VaultFinalRoom entryDoor set");
	check(room.lockedDoor.has_value(), "VaultFinalRoom lockedDoor set");
	if (room.entryDoor.has_value()) {
		checkEq(level.map[static_cast<size_t>(
			level.pointToCell(*room.entryDoor))],
		        spdn::levels::Terrain::DOOR, "entry door terrain");
	}
	if (room.lockedDoor.has_value()) {
		checkEq(level.map[static_cast<size_t>(
			level.pointToCell(*room.lockedDoor))],
		        spdn::levels::Terrain::LOCKED_DOOR, "locked door terrain");
	}
	check(!room.elementalWasSummoned(), "no boss before a hero step");
}

}  // namespace

int main() {
	testConstructionAndRegistry();
	testDimensionsAndSizePolicy();
	testPaintSmoke();
	testFinalRoomPaint();

	if (g_failures == 0) {
		std::printf("PASS: %d checks\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAIL: %d of %d checks failed\n", g_failures, g_checks);
	return 1;
}
