// Headless test for the EntranceRoom port.
//
// WHAT THIS PINS
//   * Identity: isEntrance() true (and not an exit), the 5x5 minimum,
//     StandardRoom's size-category maxima, entrance mob weight and the
//     -fno-rtti instanceof chain.
//   * Depth gates: canPlaceTrap() refuses on floor 1; canMerge() refuses on
//     floors 1-2 and delegates to StandardRoom above them.
//   * paint(): wall perimeter, empty interior, REGULAR doors, exactly one
//     ENTRANCE tile, and SURFACE (floor 1) vs REGULAR_ENTRANCE transitions.
//     The entrance cell is replayed from the same seed, pinning the RNG order.
//   * placeEarlyGuidePages(): the documented no-op draws nothing.
//   * createEntrance(): the depth chance row is consumed and the selected
//     concrete variant is returned (never the base EntranceRoom).
//   * Registry/bundle round-trip by the Java class name.
//
// No gtest: plain checks, nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/EntranceRoom.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace standard = rooms::standard;
namespace entrance_ = standard::entrance;
namespace features = levels::features;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Point;

// Minimal concrete Level: Level is abstract in Java too. setSize() fills the
// map with WALL, exactly like Level::setSize.
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testlevels.EntranceTestLevel";
	}

	void makeLevel(int w, int h) { setSize(w, h); }

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Minimal concrete Room, used as the "other" room of a connection/merge.
class PlainRoom : public rooms::Room {
public:
	void paint(levels::Level& level) override { (void)level; }
	const char* javaClassName() const override { return "com.testlevels.PlainRoom"; }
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

void testIdentityAndSize() {
	watabou::Random::pushGenerator(42);
	entrance_::EntranceRoom room;
	watabou::Random::popGenerator();

	check(room.isEntrance(), "EntranceRoom.isEntrance");
	check(!room.isExit(), "EntranceRoom is not an exit");
	check(room.sizeCat == &standard::StandardRoom::SizeCategory::NORMAL,
	      "sizeCat defaults to NORMAL");

	checkEq(room.minWidth(), 5, "minWidth = max(4,5)");
	checkEq(room.minHeight(), 5, "minHeight = max(4,5)");
	checkEq(room.maxWidth(), 10, "maxWidth is StandardRoom's NORMAL maxDim");
	checkEq(room.maxHeight(), 10, "maxHeight is StandardRoom's NORMAL maxDim");
	checkEq(room.sizeFactor(), 1, "NORMAL room value");
	checkEq(room.mobSpawnWeight(), 1, "entrance mob spawn weight is 1");
	checkEq(room.connectionWeight(), 1, "connection weight");

	check(room.isInstanceOf(entrance_::EntranceRoom::JAVA_CLASS_NAME),
	      "isInstanceOf(EntranceRoom)");
	check(room.isInstanceOf(standard::StandardRoom::JAVA_CLASS_NAME),
	      "isInstanceOf(StandardRoom)");
	check(room.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room"),
	      "isInstanceOf(Room)");
}

void testDepthGates() {
	watabou::Random::pushGenerator(7);
	entrance_::EntranceRoom room;
	watabou::Random::popGenerator();
	room.set(1, 1, 8, 8);

	TestLevel level;
	level.makeLevel(20, 20);
	PlainRoom other;

	spdn::Dungeon::depth = 1;
	check(!room.canPlaceTrap(Point(4, 4)), "no traps on floor 1");

	spdn::Dungeon::depth = 2;
	check(room.canPlaceTrap(Point(4, 4)), "traps allowed from floor 2");
	check(!room.canMerge(level, other, Point(1, 4), levels::Terrain::EMPTY),
	      "no merging on floor 2");

	spdn::Dungeon::depth = 3;
	const Point inside =
		room.pointInside(Point(1, 4), 1);  // one tile in from the left edge
	level.map[static_cast<size_t>(level.pointToCell(inside))] =
		levels::Terrain::EMPTY;
	check(room.canMerge(level, other, Point(1, 4), levels::Terrain::EMPTY),
	      "floor 3 merges onto a non-solid tile");
	level.map[static_cast<size_t>(level.pointToCell(inside))] =
		levels::Terrain::WALL;
	check(!room.canMerge(level, other, Point(1, 4), levels::Terrain::EMPTY),
	      "floor 3 still refuses a solid tile");

	// canConnect is inherited unchanged from Room.
	entrance_::EntranceRoom a;
	entrance_::EntranceRoom b;
	a.set(1, 1, 5, 5);
	b.set(5, 1, 9, 5);
	check(a.canConnect(b), "inherited canConnect across a shared edge");

	spdn::Dungeon::depth = 0;
}

// Paints once and returns the ENTRANCE cell, checking the common tile shape.
int paintAndCheck(entrance_::EntranceRoom& room, TestLevel& level,
                  rooms::Room::Door& door, int depth) {
	spdn::Dungeon::depth = depth;
	level.makeLevel(20, 20);

	watabou::Random::pushGenerator(1234);
	room.paint(level);
	watabou::Random::popGenerator();

	checkEq(level.map[1 + 1 * 20], levels::Terrain::WALL,
	        "paint: perimeter is WALL");
	checkEq(level.map[10 + 10 * 20], levels::Terrain::WALL,
	        "paint: far corner is WALL");
	checkEq(level.map[2 + 2 * 20], levels::Terrain::EMPTY,
	        "paint: interior is EMPTY");
	check(door.type == rooms::Room::Door::Type::REGULAR,
	      "paint: connected door becomes REGULAR");

	int entranceCell = -1;
	int entranceCount = 0;
	for (size_t i = 0; i < level.map.size(); i++) {
		if (level.map[i] == levels::Terrain::ENTRANCE) {
			++entranceCount;
			entranceCell = static_cast<int>(i);
		}
	}
	checkEq(entranceCount, 1, "paint: exactly one ENTRANCE tile");
	checkEq(level.transitions.size(), 1, "paint: exactly one transition");
	checkEq(level.entrance(), entranceCell, "paint: entrance() is the tile");

	const Point p = level.cellToPoint(entranceCell);
	check(p.x >= room.left + 2 && p.x <= room.right - 2 &&
	          p.y >= room.top + 2 && p.y <= room.bottom - 2,
	      "paint: entrance is at least two tiles inside");

	return entranceCell;
}

void testPaintFloorOne() {
	entrance_::EntranceRoom room;
	room.set(1, 1, 10, 10);
	PlainRoom peer;
	peer.set(11, 1, 15, 10);
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(10, 5);
	room.connected.put(&peer, door);
	peer.connected.put(&room, door);

	TestLevel level;
	const int entranceCell = paintAndCheck(room, level, *door, 1);

	check(level.transitions.get(0)->type ==
	          features::LevelTransition::Type::SURFACE,
	      "floor 1 records a SURFACE transition");

	// RNG order: with no mobs the do/while draws random(2) exactly once.
	watabou::Random::pushGenerator(1234);
	const Point expected = room.random(2);
	watabou::Random::popGenerator();
	const Point got = level.cellToPoint(entranceCell);
	check(expected.x == got.x && expected.y == got.y,
	      "paint consumes exactly one random(2), in Java's order");
}

void testPaintLowerFloor() {
	entrance_::EntranceRoom room;
	room.set(1, 1, 10, 10);
	PlainRoom peer;
	peer.set(11, 1, 15, 10);
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(10, 5);
	room.connected.put(&peer, door);
	peer.connected.put(&room, door);

	TestLevel level;
	paintAndCheck(room, level, *door, 3);

	check(level.transitions.get(0)->type ==
	          features::LevelTransition::Type::REGULAR_ENTRANCE,
	      "floor 3 records a REGULAR_ENTRANCE transition");
}

void testPlaceEarlyGuidePagesIsNoop() {
	TestLevel level;
	level.makeLevel(20, 20);
	entrance_::EntranceRoom room;
	room.set(1, 1, 10, 10);

	watabou::Random::pushGenerator(999);
	const int expected = watabou::Random::Int(1000);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(999);
	entrance_::EntranceRoom::placeEarlyGuidePages(level, room);
	const int got = watabou::Random::Int(1000);
	watabou::Random::popGenerator();

	checkEq(got, expected, "placeEarlyGuidePages draws nothing");
}

void testCreateEntranceReturnsVariant() {
	const int depths[] = {1, 3, 6, 11, 16, 21};
	for (const int depth : depths) {
		spdn::Dungeon::depth = depth;
		watabou::Random::pushGenerator(100 + depth);
		standard::StandardRoom* const room =
			entrance_::EntranceRoom::createEntrance();
		watabou::Random::popGenerator();

		check(room != nullptr, "createEntrance returns a room");
		if (room != nullptr) {
			check(room->isEntrance(), "createEntrance returns an entrance");
			check(std::strcmp(room->javaClassName(),
			                  entrance_::EntranceRoom::JAVA_CLASS_NAME) != 0,
			      "createEntrance returns a concrete variant, not the base");
			delete room;
		}
	}
	spdn::Dungeon::depth = 0;
}

void testRegistryAndBundle() {
	spd::Bundlable* const inst = spd::newInstance(
		entrance_::EntranceRoom::JAVA_CLASS_NAME);
	check(inst != nullptr, "EntranceRoom is registered");
	if (inst != nullptr) {
		check(std::strcmp(inst->javaClassName(),
		                  entrance_::EntranceRoom::JAVA_CLASS_NAME) == 0,
		      "registry identity is the Java name");
		delete inst;
	}

	watabou::Random::pushGenerator(5);
	entrance_::EntranceRoom room;
	watabou::Random::popGenerator();
	room.set(2, 3, 9, 10);

	spd::Bundle bundle;
	bundle.putBundlable("room", &room);
	std::unique_ptr<spd::Bundlable> restored(bundle.get("room"));
	check(restored != nullptr, "registry restores EntranceRoom");
	if (restored != nullptr) {
		const entrance_::EntranceRoom& r =
			static_cast<const entrance_::EntranceRoom&>(*restored);
		checkEq(r.left, 2, "bundle round-trip left");
		checkEq(r.top, 3, "bundle round-trip top");
		checkEq(r.right, 9, "bundle round-trip right");
		checkEq(r.bottom, 10, "bundle round-trip bottom");
	}
}

}  // namespace

int main() {
	testIdentityAndSize();
	testDepthGates();
	testPaintFloorOne();
	testPaintLowerFloor();
	testPlaceEarlyGuidePagesIsNoop();
	testCreateEntranceReturnsVariant();
	testRegistryAndBundle();

	if (g_failures == 0) {
		std::printf("PASS: %d checks\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAIL: %d of %d checks failed\n", g_failures, g_checks);
	return 1;
}
