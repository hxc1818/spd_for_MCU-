// Headless test for wave 34A's standard rooms C + MazeConnectionRoom.
//
// WHAT THIS PINS
//   * Construction of every assigned room (StandardBridgeRoom is abstract in
//     Java, so WaterBridgeRoom stands in for it).
//   * The deferred size-category constructor consumes exactly ONE Random draw
//     (the same replay trick as test_room.cpp: seed, construct, seed again and
//     call Random.chances with the class's own sizeCatProbs table).
//   * Size category math: maxWidth/maxHeight are the category's maxDim,
//     minWidth/minHeight are at least its minDim, plus each class's own floor
//     (7 for Skulls/Segmented/SewerPipe/Statues/Study, 5 for StatueLine/
//     SuspiciousChest/WaterBridge).
//   * sizeFactor/connectionWeight/mobSpawnWeight agree with the category.
//   * javaClassName() is the exact dotted Java name, and the -fno-rtti
//     isInstanceOf() chain reports StandardRoom/Room.
//   * A deterministic paint smoke test on TestLevel with a fixed Random seed:
//     every painted map cell is a known terrain id, some floor is carved, and
//     (except for SewerPipeRoom, which is painted with a door) the outer wall
//     ring survives.
//   * MazeConnectionRoom's ConnectionRoom geometry and maxConnections == 2.
//
// No gtest: plain checks, nonzero exit on failure. Deliberately does NOT
// include generated_standard_rooms.generated.h (SkullsRoom is duplicated
// there until integration retires the generated copy).

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "TestLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/MazeConnectionRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RuinsRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/SegmentedLibraryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/SegmentedRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/SewerPipeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/SkullsRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StatueLineRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StatuesRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StripedRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StudyRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/SuspiciousChestRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/WaterBridgeRoom.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Rect.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace standard = rooms::standard;
namespace connection = rooms::connection;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Point;

// Minimal concrete Room for the SewerPipeRoom door (Room.paint is abstract).
class PlainRoom : public rooms::Room {
public:
	void paint(levels::Level& level) override { (void)level; }
	const char* javaClassName() const override { return "com.testrooms.PlainRoom"; }
};

// StandardBridgeRoom is abstract in Java (maxBridgeWidth/spaceTile are pure),
// so constructing "every room" needs a concrete stand-in. WaterBridgeRoom is
// the shipped subclass; this one lets the test exercise the base itself.
class TestBridgeRoom : public standard::StandardBridgeRoom {
public:
	int maxBridgeWidth(int roomDimension) override {
		return roomDimension >= 8 ? 3 : 2;
	}
	int spaceTile() override { return levels::Terrain::WATER; }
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

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (got == nullptr || std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got %s, want %s)\n", what,
		             got == nullptr ? "<null>" : got, want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Standard rooms
// ---------------------------------------------------------------------------

typedef standard::StandardRoom* (*RoomFactory)();

struct StandardSpec {
	const char* javaName;
	std::array<float, 3> probs;
	RoomFactory make;
	// Smallest allowed minWidth()/minHeight(); -1 when the class adds no floor.
	int minFloor;
};

const char* const kStandardRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"StandardRoom";
const char* const kRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room";

const StandardSpec kStandardSpecs[] = {
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "RuinsRoom",
	 {4.0f, 2.0f, 1.0f},
	 []() -> standard::StandardRoom* { return new standard::RuinsRoom(); },
	 -1},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "SegmentedLibraryRoom",
	 {0.0f, 3.0f, 1.0f},
	 []() -> standard::StandardRoom* {
		 return new standard::SegmentedLibraryRoom();
	 },
	 -1},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "SegmentedRoom",
	 {9.0f, 3.0f, 1.0f},
	 []() -> standard::StandardRoom* { return new standard::SegmentedRoom(); },
	 7},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "SewerPipeRoom",
	 {3.0f, 2.0f, 1.0f},
	 []() -> standard::StandardRoom* { return new standard::SewerPipeRoom(); },
	 7},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "SkullsRoom",
	 {0.0f, 3.0f, 1.0f},
	 []() -> standard::StandardRoom* { return new standard::SkullsRoom(); },
	 7},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "StatueLineRoom",
	 {1.0f, 0.0f, 0.0f},
	 []() -> standard::StandardRoom* { return new standard::StatueLineRoom(); },
	 5},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "StatuesRoom",
	 {9.0f, 3.0f, 1.0f},
	 []() -> standard::StandardRoom* { return new standard::StatuesRoom(); },
	 7},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "StripedRoom",
	 {2.0f, 1.0f, 0.0f},
	 []() -> standard::StandardRoom* { return new standard::StripedRoom(); },
	 -1},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "StudyRoom",
	 {2.0f, 1.0f, 0.0f},
	 []() -> standard::StandardRoom* { return new standard::StudyRoom(); },
	 7},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "SuspiciousChestRoom",
	 {1.0f, 0.0f, 0.0f},
	 []() -> standard::StandardRoom* {
		 return new standard::SuspiciousChestRoom();
	 },
	 5},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "WaterBridgeRoom",
	 {1.0f, 0.0f, 0.0f},
	 []() -> standard::StandardRoom* { return new standard::WaterBridgeRoom(); },
	 5},
};

constexpr int kStandardSpecCount =
	sizeof(kStandardSpecs) / sizeof(kStandardSpecs[0]);

void testStandardRoom(const StandardSpec& spec) {
	// One fixed seed per class, so a failure is reproducible.
	const int64_t seed = 12345;

	watabou::Random::pushGenerator(seed);
	std::unique_ptr<standard::StandardRoom> room(spec.make());
	watabou::Random::popGenerator();

	checkStr(room->javaClassName(), spec.javaName, "javaClassName");
	check(room->sizeCat != nullptr, "sizeCat is set");

	// The deferred size-category constructor consumes exactly Java's one
	// draw: replaying the seed with the class's own table must agree.
	watabou::Random::pushGenerator(seed);
	const int expected = watabou::Random::chances(spec.probs.data(), 3);
	watabou::Random::popGenerator();
	check(expected >= 0, "sizeCatProbs has a positive sum");
	if (expected >= 0) {
		check(room->sizeCat ==
		          standard::StandardRoom::SizeCategory::values()
		              [static_cast<size_t>(expected)],
		      "constructor consumes exactly one size-category draw");
	}

	// Size-category math.
	checkEq(room->maxWidth(), room->sizeCat->maxDim, "maxWidth == maxDim");
	checkEq(room->maxHeight(), room->sizeCat->maxDim, "maxHeight == maxDim");
	check(room->minWidth() >= room->sizeCat->minDim,
	      "minWidth >= category minDim");
	check(room->minHeight() >= room->sizeCat->minDim,
	      "minHeight >= category minDim");
	if (spec.minFloor >= 0) {
		check(room->minWidth() >= spec.minFloor, "minWidth >= class floor");
		check(room->minHeight() >= spec.minFloor, "minHeight >= class floor");
	}
	checkEq(room->sizeFactor(), room->sizeCat->roomValue, "sizeFactor");
	checkEq(room->connectionWeight(),
	        room->sizeCat->roomValue * room->sizeCat->roomValue,
	        "connectionWeight");
	checkEq(room->mobSpawnWeight(), room->sizeCat->roomValue,
	        "mobSpawnWeight (non-entrance)");

	// -fno-rtti identity chain.
	check(room->isInstanceOf(kStandardRoomName), "isInstanceOf StandardRoom");
	check(room->isInstanceOf(kRoomName), "isInstanceOf Room");

	// The override table is actually consulted: 100 constructions from one
	// seed must only ever pick categories whose probability is nonzero.
	watabou::Random::pushGenerator(777);
	for (int i = 0; i < 100; i++) {
		std::unique_ptr<standard::StandardRoom> r(spec.make());
		int ordinal = 0;
		const auto& values = standard::StandardRoom::SizeCategory::values();
		while (ordinal < 3 && values[static_cast<size_t>(ordinal)] != r->sizeCat) {
			ordinal++;
		}
		check(ordinal < 3 && spec.probs[static_cast<size_t>(ordinal)] > 0.0f,
		      "size category stays inside sizeCatProbs support");
	}
	watabou::Random::popGenerator();
}

// ---------------------------------------------------------------------------
// Paint smoke tests
// ---------------------------------------------------------------------------

struct PaintSpec {
	const char* javaName;
	RoomFactory make;
	bool addDoor;    // SewerPipeRoom needs at least one connected door.
	bool checkRing;  // outer wall ring is untouched by the paint.
};

const PaintSpec kPaintSpecs[] = {
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "RuinsRoom",
	 []() -> standard::StandardRoom* { return new standard::RuinsRoom(); },
	 false, true},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "SegmentedLibraryRoom",
	 []() -> standard::StandardRoom* {
		 return new standard::SegmentedLibraryRoom();
	 },
	 false, true},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "SegmentedRoom",
	 []() -> standard::StandardRoom* { return new standard::SegmentedRoom(); },
	 false, true},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "SewerPipeRoom",
	 []() -> standard::StandardRoom* { return new standard::SewerPipeRoom(); },
	 true, false},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "SkullsRoom",
	 []() -> standard::StandardRoom* { return new standard::SkullsRoom(); },
	 false, true},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "StatueLineRoom",
	 []() -> standard::StandardRoom* { return new standard::StatueLineRoom(); },
	 false, true},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "StatuesRoom",
	 []() -> standard::StandardRoom* { return new standard::StatuesRoom(); },
	 false, true},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "StripedRoom",
	 []() -> standard::StandardRoom* { return new standard::StripedRoom(); },
	 false, true},
	{"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	 "WaterBridgeRoom",
	 []() -> standard::StandardRoom* { return new standard::WaterBridgeRoom(); },
	 false, true},
};

constexpr int kPaintSpecCount = sizeof(kPaintSpecs) / sizeof(kPaintSpecs[0]);

constexpr int kLevelSize = 20;

void testPaint(const PaintSpec& spec) {
	testrooms::TestLevel level;
	level.makeLevel(kLevelSize, kLevelSize);

	watabou::Random::pushGenerator(4242);
	std::unique_ptr<standard::StandardRoom> room(spec.make());
	room->set(2, 2, 17, 17);  // 16 x 16, large enough for every paint body.

	PlainRoom peer;
	if (spec.addDoor) {
		const spd::Ref<rooms::Room::Door> door =
			spd::makeRef<rooms::Room::Door>(room->left, room->top + 7);
		room->connected.put(&peer, door);
	}

	room->paint(level);
	watabou::Random::popGenerator();

	// Only known terrain ids may be written (the named ids are 0..39).
	bool terrainOk = true;
	int nonWall = 0;
	for (const int32_t v : level.map) {
		if (v < 0 || v >= 40) terrainOk = false;
		if (v != levels::Terrain::WALL) nonWall++;
	}
	check(terrainOk, "paint wrote only known terrain ids");
	check(nonWall > 0, "paint carved some floor");

	if (spec.checkRing) {
		bool ringOk = true;
		for (int x = room->left; x <= room->right; x++) {
			ringOk = ringOk &&
			         level.map[static_cast<size_t>(x + room->top * kLevelSize)] ==
			             levels::Terrain::WALL;
			ringOk = ringOk &&
			         level.map[static_cast<size_t>(
			                       x + room->bottom * kLevelSize)] ==
			             levels::Terrain::WALL;
		}
		for (int y = room->top; y <= room->bottom; y++) {
			ringOk = ringOk &&
			         level.map[static_cast<size_t>(room->left + y * kLevelSize)] ==
			             levels::Terrain::WALL;
			ringOk = ringOk &&
			         level.map[static_cast<size_t>(room->right + y * kLevelSize)] ==
			             levels::Terrain::WALL;
		}
		check(ringOk, "paint keeps the outer wall ring");
	}
}

// ---------------------------------------------------------------------------
// Room-specific behaviour
// ---------------------------------------------------------------------------

void testWaterBridge() {
	watabou::Random::pushGenerator(11);
	standard::WaterBridgeRoom room;
	watabou::Random::popGenerator();

	// The bridge band is the room's water; extra water placement is refused.
	check(!room.canPlaceWater(Point(3, 3)), "WaterBridgeRoom refuses water");
}

void testStandardBridgeBase() {
	watabou::Random::pushGenerator(15);
	TestBridgeRoom room;
	watabou::Random::popGenerator();

	checkStr(room.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	         "StandardBridgeRoom",
	         "StandardBridgeRoom javaClassName");
	checkEq(room.minWidth(), 5, "StandardBridgeRoom minWidth floor");
	checkEq(room.minHeight(), 5, "StandardBridgeRoom minHeight floor");

	// paint: the space band is water and the one-tile bridge is special floor.
	testrooms::TestLevel level;
	level.makeLevel(kLevelSize, kLevelSize);
	watabou::Random::pushGenerator(16);
	room.set(2, 2, 17, 17);
	room.paint(level);
	watabou::Random::popGenerator();

	bool hasWater = false;
	bool hasSpecial = false;
	for (const int32_t v : level.map) {
		if (v == levels::Terrain::WATER) hasWater = true;
		if (v == levels::Terrain::EMPTY_SP) hasSpecial = true;
	}
	check(hasWater, "StandardBridgeRoom paints its space tile");
	check(hasSpecial, "StandardBridgeRoom paints its bridge tile");
}

void testStripedIdentity() {
	watabou::Random::pushGenerator(12);
	standard::StripedRoom room;
	watabou::Random::popGenerator();

	check(room.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	          "StripedRoom"),
	      "StripedRoom isInstanceOf itself (merge test)");
	check(room.isInstanceOf(kStandardRoomName), "StripedRoom is a StandardRoom");

	// merge() with another StripedRoom and EMPTY terrain goes through
	// Room::merge with EMPTY_SP; with another room it keeps the terrain.
	testrooms::TestLevel level;
	level.makeLevel(kLevelSize, kLevelSize);
	watabou::Random::pushGenerator(13);
	standard::StripedRoom other;
	other.set(2, 2, 17, 17);
	room.merge(level, other,
	           watabou::Rect(3, 3, 5, 5),
	           levels::Terrain::EMPTY);
	watabou::Random::popGenerator();
	checkEq(level.map[3 + 3 * kLevelSize], levels::Terrain::EMPTY_SP,
	        "StripedRoom merge paints EMPTY_SP");
}

void testSewerPipeConnect() {
	watabou::Random::pushGenerator(14);
	standard::SewerPipeRoom room;
	watabou::Random::popGenerator();
	room.set(2, 2, 17, 17);

	// Corners are never connectable; a point away from the corner on one edge
	// is.
	check(!room.canConnect(Point(2, 2)), "SewerPipeRoom refuses a corner");
	check(room.canConnect(Point(2, 8)), "SewerPipeRoom accepts a mid-edge point");

	// canMerge is always false, and the room refuses extra water.
	testrooms::TestLevel level;
	level.makeLevel(kLevelSize, kLevelSize);
	PlainRoom other;
	check(!room.canMerge(level, other, Point(3, 3), levels::Terrain::EMPTY),
	      "SewerPipeRoom never merges");
	check(!room.canPlaceWater(Point(3, 3)), "SewerPipeRoom refuses water");
}

void testMazeConnection() {
	watabou::Random::pushGenerator(99);
	connection::MazeConnectionRoom room;
	room.set(2, 2, 17, 17);

	testrooms::TestLevel level;
	level.makeLevel(kLevelSize, kLevelSize);
	room.paint(level);
	watabou::Random::popGenerator();

	checkStr(room.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection."
	         "MazeConnectionRoom",
	         "MazeConnectionRoom javaClassName");

	// Inherited ConnectionRoom geometry.
	checkEq(room.minWidth(), 3, "ConnectionRoom minWidth");
	checkEq(room.maxWidth(), 10, "ConnectionRoom maxWidth");
	checkEq(room.minHeight(), 3, "ConnectionRoom minHeight");
	checkEq(room.maxHeight(), 10, "ConnectionRoom maxHeight");

	// maxConnections is 2 in every direction.
	checkEq(room.maxConnections(rooms::Room::ALL), 2, "maxConnections ALL");
	checkEq(room.maxConnections(rooms::Room::LEFT), 2, "maxConnections LEFT");
	checkEq(room.maxConnections(rooms::Room::TOP), 2, "maxConnections TOP");
	checkEq(room.maxConnections(rooms::Room::RIGHT), 2, "maxConnections RIGHT");
	checkEq(room.maxConnections(rooms::Room::BOTTOM), 2,
	        "maxConnections BOTTOM");

	// The maze paint leaves the wall ring and carves the interior.
	bool ringOk = true;
	for (int x = room.left; x <= room.right; x++) {
		ringOk = ringOk &&
		         level.map[static_cast<size_t>(x + room.top * kLevelSize)] ==
		             levels::Terrain::WALL;
		ringOk = ringOk &&
		         level.map[static_cast<size_t>(x + room.bottom * kLevelSize)] ==
		             levels::Terrain::WALL;
	}
	for (int y = room.top; y <= room.bottom; y++) {
		ringOk = ringOk &&
		         level.map[static_cast<size_t>(room.left + y * kLevelSize)] ==
		             levels::Terrain::WALL;
		ringOk = ringOk &&
		         level.map[static_cast<size_t>(room.right + y * kLevelSize)] ==
		             levels::Terrain::WALL;
	}
	check(ringOk, "MazeConnectionRoom keeps the outer wall ring");

	// Interior cells are either EMPTY or WALL (the maze stamps WALL over the
	// cleared interior).
	bool interiorOk = true;
	for (int x = room.left + 1; x < room.right; x++) {
		for (int y = room.top + 1; y < room.bottom; y++) {
			const int32_t v =
				level.map[static_cast<size_t>(x + y * kLevelSize)];
			if (v != levels::Terrain::EMPTY && v != levels::Terrain::WALL) {
				interiorOk = false;
			}
		}
	}
	check(interiorOk, "MazeConnectionRoom interior is EMPTY or WALL");
}

}  // namespace

int main() {
	for (int i = 0; i < kStandardSpecCount; i++) {
		testStandardRoom(kStandardSpecs[i]);
	}
	for (int i = 0; i < kPaintSpecCount; i++) {
		testPaint(kPaintSpecs[i]);
	}
	testWaterBridge();
	testStandardBridgeBase();
	testStripedIdentity();
	testSewerPipeConnect();
	testMazeConnection();

	if (g_failures == 0) {
		std::printf("PASS: %d checks\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAIL: %d of %d checks failed\n", g_failures, g_checks);
	return 1;
}
