// Headless test for the Room / StandardRoom / ExitRoom pilot.
//
// WHAT THIS PINS
//   * Room geometry: Rect storage, the INCLUSIVE width()/height()
//     (right-left+1), the strict-perimeter inside(), intersect() (Rect's
//     exclusive edges), pointInside() stepping.
//   * random-cell helpers: random()/random(m)/center() stay inside the room
//     and consume the RNG in Java's x-then-y order (a fixed seed is only a
//     smoke check here; the exact sequence is the Java golden's job).
//   * placeable-point families: the full inclusive rect for water/grass/traps,
//     the strict interior for items/characters by default.
//   * connection logic: addNeigbour/connect/canConnect/clearConnections,
//     Door type monotonicity and type locking, Graph.Node edges().
//   * Room::set(Room) rewires neighbours and doors.
//   * Bundle round-trips for Room geometry and Door, and the class registry
//     entries for Room$Door and ExitRoom.
//   * Painter: the Rect overloads use Rect.width(), the Room overloads use
//     Room.width() (inclusive) -- the one place Java's virtual dispatch
//     matters -- plus set/fill/drawLine/fillEllipse/fillDiamond/drawInside.
//   * StandardRoom's size categories and ExitRoom's own overrides.
//
// Fatal paths (createRoom/createExit/edges on a null door/painter bounds) are
// covered in test_room_fatal.cpp. No gtest: plain checks, nonzero exit.

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "TestLevel.h"
#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CirclePitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/generated_standard_rooms.generated.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/Rect.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace standard = rooms::standard;
namespace exit_ = standard::exit;
namespace painters = levels::painters;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Point;
using watabou::Rect;

// Minimal concrete Room: Room.paint is abstract. Constructing it draws no RNG.
class PlainRoom : public rooms::Room {
public:
	void paint(levels::Level& level) override { (void)level; }
	const char* javaClassName() const override { return "com.testrooms.PlainRoom"; }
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

// Pins one Rect field-by-field (there is no operator== on the ported Rect).
void checkRect(const Rect& r, int left, int top, int right, int bottom,
               const char* what) {
	++g_checks;
	if (r.left != left || r.top != top || r.right != right ||
	    r.bottom != bottom) {
		std::fprintf(stderr,
		             "FAIL: %s (got %d,%d,%d,%d want %d,%d,%d,%d)\n", what,
		             r.left, r.top, r.right, r.bottom, left, top, right, bottom);
		++g_failures;
	}
}

void testGeometry() {
	PlainRoom room;
	room.set(1, 2, 8, 7);

	checkEq(room.left, 1, "rect.left");
	checkEq(room.top, 2, "rect.top");
	checkEq(room.right, 8, "rect.right");
	checkEq(room.bottom, 7, "rect.bottom");

	// Java overrides width()/height() to be inclusive of right/bottom.
	checkEq(room.width(), 8, "Room.width is inclusive (right-left+1)");
	checkEq(room.height(), 6, "Room.height is inclusive (bottom-top+1)");

	// inside() is strictly inside the 1-tile perimeter.
	check(room.inside(Point(2, 3)), "inside() interior");
	check(room.inside(Point(7, 6)), "inside() interior far corner");
	check(!room.inside(Point(1, 2)), "inside() excludes left/top edge");
	check(!room.inside(Point(8, 7)), "inside() excludes right/bottom edge");
	check(!room.inside(Point(2, 7)), "inside() excludes bottom edge");
	check(!room.inside(Point(8, 4)), "inside() excludes right edge");
	check(!room.inside(Point(0, 0)), "inside() excludes outside");

	// intersect() is inherited from Rect and keeps its exclusive edges.
	PlainRoom other;
	other.set(5, 4, 10, 9);
	checkRect(room.intersect(other), 5, 4, 8, 7, "intersect");
	checkEq(room.intersect(other).width(), 3, "intersect width");
	checkEq(room.intersect(other).height(), 3, "intersect height");
}

void testPointInside() {
	PlainRoom room;
	room.set(1, 2, 8, 7);

	checkRect(Rect(room.pointInside(Point(1, 4), 2).x,
	               room.pointInside(Point(1, 4), 2).y, 0, 0),
	          3, 4, 0, 0, "pointInside from left");
	checkEq(room.pointInside(Point(8, 4), 2).x, 6, "pointInside from right");
	checkEq(room.pointInside(Point(4, 2), 2).y, 4, "pointInside from top");
	checkEq(room.pointInside(Point(4, 7), 2).y, 5, "pointInside from bottom");
	checkEq(room.pointInside(Point(4, 4), 2).x, 4, "pointInside interior x");
	checkEq(room.pointInside(Point(4, 4), 2).y, 4, "pointInside interior y");
}

void testRandomCells() {
	PlainRoom room;
	room.set(1, 2, 8, 7);

	watabou::Random::pushGenerator(1234);
	for (int i = 0; i < 200; i++) {
		const Point p = room.random();
		check(p.x >= room.left + 1 && p.x <= room.right - 1 &&
		          p.y >= room.top + 1 && p.y <= room.bottom - 1,
		      "random() inside the perimeter");
	}
	for (int i = 0; i < 200; i++) {
		const Point p = room.random(2);
		check(p.x >= room.left + 2 && p.x <= room.right - 2 &&
		          p.y >= room.top + 2 && p.y <= room.bottom - 2,
		      "random(2) two cells inside");
	}
	for (int i = 0; i < 50; i++) {
		const Point c = room.center();
		check(c.x >= room.left && c.x <= room.right && c.y >= room.top &&
		          c.y <= room.bottom,
		      "center() inside the rect");
	}
	watabou::Random::popGenerator();
}

void testPlaceablePoints() {
	PlainRoom room;
	room.set(1, 2, 8, 7);

	// Default predicates: water/grass/trap accept the whole inclusive rect,
	// item/character accept the strict interior.
	checkEq(room.waterPlaceablePoints().size(), 8 * 6, "water placeable");
	checkEq(room.grassPlaceablePoints().size(), 8 * 6, "grass placeable");
	checkEq(room.trapPlaceablePoints().size(), 8 * 6, "trap placeable");

	testrooms::TestLevel level;
	level.makeLevel(20, 20);
	checkEq(room.itemPlaceablePoints(level).size(), 6 * 4,
	        "item placeable = strict interior");
	checkEq(room.charPlaceablePoints(level).size(), 6 * 4,
	        "char placeable = strict interior");
}

void testConnections() {
	PlainRoom a;
	PlainRoom b;
	a.set(1, 1, 5, 5);
	b.set(5, 1, 9, 5);  // shares the x=5 column

	check(a.addNeigbour(b), "addNeigbour shares an edge");
	check(a.neigbours.contains(&b), "a knows b");
	check(b.neigbours.contains(&a), "b knows a");
	check(a.canConnect(b), "canConnect across the shared edge");
	check(a.connect(b), "connect");
	check(a.connected.containsKey(&b), "a connected to b");
	check(b.connected.containsKey(&a), "b connected to a");
	check(a.connected.get(&b) == nullptr, "connect stores Java's null Door");

	// Replace the null door with a real shared Door.
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(5, 3);
	a.connected.put(&b, door);
	b.connected.put(&a, door);

	spd::ArrayList<watabou::Node*> edges;
	a.edges(edges);
	checkEq(edges.size(), 1, "edges() includes EMPTY door");
	check(edges.get(0) == static_cast<watabou::Node*>(&b), "edges() names b");

	door->set(rooms::Room::Door::Type::REGULAR);
	edges.clear();
	a.edges(edges);
	checkEq(edges.size(), 1, "edges() includes REGULAR door");

	door->set(rooms::Room::Door::Type::LOCKED);
	edges.clear();
	a.edges(edges);
	checkEq(edges.size(), 0, "edges() skips LOCKED door");

	a.clearConnections();
	check(a.neigbours.isEmpty(), "clearConnections clears neighbours");
	check(!b.connected.containsKey(&a), "clearConnections clears the peer map");
	check(!b.neigbours.contains(&a), "clearConnections clears the peer list");
}

void testDoorType() {
	rooms::Room::Door door(1, 1);
	check(door.type == rooms::Room::Door::Type::EMPTY, "door starts EMPTY");

	door.set(rooms::Room::Door::Type::REGULAR);
	check(door.type == rooms::Room::Door::Type::REGULAR, "door set REGULAR");

	// Type only ever increases (compareTo > 0).
	door.set(rooms::Room::Door::Type::EMPTY);
	check(door.type == rooms::Room::Door::Type::REGULAR,
	      "door type never decreases");

	door.lockTypeChanges(true);
	door.set(rooms::Room::Door::Type::WALL);
	check(door.type == rooms::Room::Door::Type::REGULAR,
	      "locked door type never changes");
}

void testRoomSet() {
	PlainRoom source;
	PlainRoom peer;
	source.set(0, 0, 4, 4);
	peer.set(4, 0, 8, 4);  // shares the x=4 column

	check(source.addNeigbour(peer), "source/peer are neighbours");
	const spd::Ref<rooms::Room::Door> door =
		spd::makeRef<rooms::Room::Door>(4, 2);
	source.connected.put(&peer, door);
	peer.connected.put(&source, door);

	PlainRoom target;
	target.set(source);

	checkRect(target, 0, 0, 4, 4, "set(Room) copies geometry");
	check(target.neigbours.contains(&peer), "target adopts source's neighbour");
	check(!peer.neigbours.contains(&source),
	      "peer's neighbour link moves off source");
	check(peer.neigbours.contains(&target), "peer links to target");
	check(target.connected.get(&peer) == door, "target adopts the door");
	check(!peer.connected.containsKey(&source), "peer unlinks from source");
	check(peer.connected.get(&target) == door, "peer links to target");
}

void testBundle() {
	PlainRoom room;
	room.set(2, 3, 7, 9);
	spd::Bundle bundle;
	room.storeInBundle(bundle);

	PlainRoom restored;
	restored.restoreFromBundle(bundle);
	checkRect(restored, 2, 3, 7, 9, "Room bundle round-trip");

	rooms::Room::Door door(4, 5);
	door.set(rooms::Room::Door::Type::REGULAR);
	door.lockTypeChanges(true);
	spd::Bundle doorBundle;
	door.storeInBundle(doorBundle);

	rooms::Room::Door restoredDoor;
	restoredDoor.restoreFromBundle(doorBundle);
	checkEq(restoredDoor.x, 4, "Door.x round-trip");
	checkEq(restoredDoor.y, 5, "Door.y round-trip");
	check(restoredDoor.type == rooms::Room::Door::Type::REGULAR,
	      "Door.type round-trip");
	restoredDoor.set(rooms::Room::Door::Type::WALL);
	check(restoredDoor.type == rooms::Room::Door::Type::REGULAR,
	      "Door.type_locked round-trip");

	// Registry: both hand-registered classes construct by their Java name.
	spd::Bundlable* doorInst = spd::newInstance(
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.Room$Door");
	check(doorInst != nullptr, "Room$Door is registered");
	delete doorInst;

	spd::Bundlable* exitInst = spd::newInstance(
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit."
		"ExitRoom");
	check(exitInst != nullptr, "ExitRoom is registered");
	delete exitInst;
}

void testStandardAndExitRoom() {
	watabou::Random::pushGenerator(42);
	exit_::ExitRoom room;

	check(room.isExit(), "ExitRoom.isExit");
	check(!room.isEntrance(), "ExitRoom is not an entrance");
	check(room.sizeCat == &standard::StandardRoom::SizeCategory::NORMAL,
	      "sizeCat defaults to NORMAL with probs {1,0,0}");

	const std::array<float, 3> probs = room.sizeCatProbs();
	check(probs[0] == 1.0f && probs[1] == 0.0f && probs[2] == 0.0f,
	      "default sizeCatProbs");

	checkEq(room.minWidth(), 5, "ExitRoom minWidth = max(4,5)");
	checkEq(room.maxWidth(), 10, "ExitRoom maxWidth = NORMAL.maxDim");
	checkEq(room.minHeight(), 5, "ExitRoom minHeight = max(4,5)");
	checkEq(room.maxHeight(), 10, "ExitRoom maxHeight = NORMAL.maxDim");
	checkEq(room.sizeFactor(), 1, "NORMAL room value");
	checkEq(room.mobSpawnWeight(), 1, "mob spawn weight of a non-entrance");
	checkEq(room.connectionWeight(), 1, "connection weight");

	// Impossible range: every probability is zeroed -> chances() == -1.
	check(!room.setSizeCat(1, 2), "setSizeCat with all-zero probs fails");
	check(room.sizeCat == &standard::StandardRoom::SizeCategory::NORMAL,
	      "failed setSizeCat leaves sizeCat unchanged");

	check(room.setSizeCat(2), "setSizeCat(2) succeeds");
	check(room.sizeCat == &standard::StandardRoom::SizeCategory::NORMAL,
	      "LARGE has probability 0 for ExitRoom");

	// Too small for the room's minimum: rejected without touching the rect.
	const Rect before = room;
	check(!room.forceSize(3, 3), "forceSize below the minimum fails");
	checkRect(room, before.left, before.top, before.right, before.bottom,
	          "failed forceSize leaves the rect");

	check(!room.setSizeWithLimit(4, 4), "setSizeWithLimit below minimum");
	check(room.setSizeWithLimit(6, 6), "setSizeWithLimit(6,6)");
	check(room.width() <= 6 && room.height() <= 6,
	      "setSizeWithLimit clamps the size");

	watabou::Random::popGenerator();
}

void testPainter() {
	testrooms::TestLevel level;
	level.makeLevel(10, 10);

	// Rect overload: Rect.width() is exclusive.
	painters::Painter::fill(level, Rect(1, 1, 4, 4), 7);
	checkEq(level.map[1 + 1 * 10], 7, "Rect fill covers its top-left");
	checkEq(level.map[3 + 3 * 10], 7, "Rect fill covers right-1/bottom-1");
	checkEq(level.map[4 + 1 * 10], levels::Terrain::WALL,
	        "Rect fill stops at the exclusive right edge");
	checkEq(level.map[1 + 4 * 10], levels::Terrain::WALL,
	        "Rect fill stops at the exclusive bottom edge");

	// Room overload: Room.width() is inclusive, exactly like Java's virtual
	// dispatch through Painter.fill(Level, Rect, ...).
	level.makeLevel(10, 10);
	PlainRoom room;
	room.set(1, 1, 4, 4);
	painters::Painter::fill(level, room, 7);
	checkEq(level.map[4 + 4 * 10], 7,
	        "Room fill covers the inclusive right/bottom edge");
	checkEq(level.map[5 + 4 * 10], levels::Terrain::WALL,
	        "Room fill stops after the inclusive edge");

	level.makeLevel(10, 10);
	painters::Painter::set(level, Point(2, 3), 5);
	checkEq(level.map[2 + 3 * 10], 5, "Painter.set(Point)");

	painters::Painter::fill(level, 0, 0, 3, 2, 9);
	checkEq(level.map[2 + 1 * 10], 9, "Painter.fill(x,y,w,h)");

	// drawLine: a diagonal must touch both ends.
	level.makeLevel(10, 10);
	painters::Painter::drawLine(level, Point(0, 0), Point(9, 9), 3);
	checkEq(level.map[0], 3, "drawLine start");
	checkEq(level.map[9 + 9 * 10], 3, "drawLine end");

	// fillEllipse: the middle row is the widest.
	level.makeLevel(12, 12);
	painters::Painter::fillEllipse(level, Rect(0, 0, 12, 12), 6);
	checkEq(level.map[6 + 6 * 12], 6, "fillEllipse center");
	checkEq(level.map[0], levels::Terrain::WALL, "fillEllipse corner empty");

	// fillDiamond: width starts at its narrowest on the top row and grows as
	// the height shrinks, so the middle rows are the wide ones.
	level.makeLevel(12, 12);
	painters::Painter::fillDiamond(level, Rect(0, 0, 12, 12), 5);
	checkEq(level.map[5 + 0 * 12], 5, "fillDiamond top row narrow span");
	checkEq(level.map[0 + 0 * 12], levels::Terrain::WALL,
	        "fillDiamond top row corner empty");
	checkEq(level.map[0 + 6 * 12], 5, "fillDiamond middle row full width");

	// drawInside walks from the edge inward and returns the next point.
	level.makeLevel(10, 10);
	const Point next =
		painters::Painter::drawInside(level, room, Point(1, 2), 2, 8);
	checkEq(level.map[2 + 2 * 10], 8, "drawInside first cell");
	checkEq(level.map[3 + 2 * 10], 8, "drawInside second cell");
	checkEq(next.x, 4, "drawInside returns the next point x");
	checkEq(next.y, 2, "drawInside returns the next point y");

	// value == -1 paints nothing (Java's sentinel).
	painters::Painter::drawInside(level, room, Point(1, 2), 1, -1);
	checkEq(level.map[2 + 2 * 10], 8, "drawInside(-1) does not repaint");
}

void testGeneratedRooms() {
	// Every generated room is registered under its JVM binary name and can
	// be constructed through the save registry, with a matching identity.
	const char* const names[] = {
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"CircleWallRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"EmptyRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"SkullsRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"CirclePitRoom",
	};
	for (const char* name : names) {
		spd::Bundlable* inst = spd::newInstance(name);
		check(inst != nullptr, "generated room is registered");
		check(inst != nullptr && std::strcmp(inst->javaClassName(), name) == 0,
		      "javaClassName is the registry key");
		delete inst;
	}

	// CirclePitRoom is otherwise only named as a registry string, so
	// construct it once: the save registration lives in the same object
	// file, and a static library drops an unreferenced translation unit.
	watabou::Random::pushGenerator(5);
	{
		standard::CirclePitRoom pit;
		check(pit.sizeCat != nullptr, "CirclePitRoom constructs");
	}
	watabou::Random::popGenerator();

	// Bundle round-trip THROUGH the registry: putBundlable writes the binary
	// name, get() looks it up and restores the inherited Room geometry.
	standard::EmptyRoom room;
	room.set(2, 3, 9, 10);
	spd::Bundle bundle;
	bundle.putBundlable("room", &room);
	std::unique_ptr<spd::Bundlable> restored(bundle.get("room"));
	check(restored != nullptr, "registry restores the generated room");
	check(restored != nullptr &&
	          std::strcmp(restored->javaClassName(),
	                      "com.shatteredpixel.shatteredpixeldungeon.levels."
	                      "rooms.standard.EmptyRoom") == 0,
	      "restored room keeps its class");
	if (restored != nullptr) {
		checkRect(static_cast<standard::EmptyRoom&>(*restored), 2, 3, 9, 10,
		          "generated room bundle round-trip");
	}

	// The deferred size-category constructor consumes EXACTLY Java's one
	// draw: replaying the same seed by hand must pick the same category. A
	// base-then-derived double draw would pick the second value and fail.
	watabou::Random::pushGenerator(99);
	standard::CircleWallRoom first;
	watabou::Random::popGenerator();

	const std::array<float, 3> probs = {0.0f, 3.0f, 1.0f};
	watabou::Random::pushGenerator(99);
	const int expected = watabou::Random::chances(probs.data(), 3);
	watabou::Random::popGenerator();
	check(expected >= 0, "manual chances replay picked a category");
	check(first.sizeCat ==
	          standard::StandardRoom::SizeCategory::values()
	              [static_cast<size_t>(expected)],
	      "sizeCat override consumes one draw, like Java");

	// And the override is actually consulted: NORMAL has probability 0.
	watabou::Random::pushGenerator(7);
	bool sawNormal = false;
	for (int i = 0; i < 200; i++) {
		standard::CircleWallRoom r;
		if (r.sizeCat == &standard::StandardRoom::SizeCategory::NORMAL) {
			sawNormal = true;
		}
	}
	watabou::Random::popGenerator();
	check(!sawNormal, "CircleWallRoom never rolls NORMAL ({0,3,1})");
}

}  // namespace

int main() {
	testGeometry();
	testPointInside();
	testRandomCells();
	testPlaceablePoints();
	testConnections();
	testDoorType();
	testRoomSet();
	testBundle();
	testStandardAndExitRoom();
	testPainter();
	testGeneratedRooms();

	if (g_failures == 0) {
		std::printf("PASS: %d checks\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAIL: %d of %d checks failed\n", g_failures, g_checks);
	return 1;
}
