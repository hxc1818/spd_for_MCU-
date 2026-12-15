// Headless test for the wave-34A standard-room batch B:
//   ImpShopRoom, LibraryHallRoom, LibraryRingRoom, MinefieldRoom, PatchRoom
//   (through its concrete subclasses), PillarsRoom, PlantsRoom, PlatformRoom,
//   RegionDecoBridgeRoom, RegionDecoLineRoom, RegionDecoPatchRoom, RingRoom,
//   RitualRoom.
//
// WHAT THIS PINS
//   * Construction of every concrete room (PatchRoom is abstract, exactly like
//     Java; RegionDecoPatchRoom and RitualRoom cover its body).
//   * Size-category invariants: sizeCat is one of the three Java constants,
//     min/max width and height follow it (with each room's Math.max floor), and
//     every overridden sizeCatProbs() table is Java's.
//   * Registry identity: javaClassName() is the dotted JVM name used by the
//     save registry and the -fno-rtti instanceof chain.
//   * A deterministic paint() smoke test on TestLevel with a fixed Random seed
//     for every room that can paint without hitting an unported loud stub:
//       - RitualRoom is painted through a subclass that overrides placeloot(),
//         because the real one calls the still-stubbed Level::drop().
//       - RingRoom is painted at 7x7 so it does not reach its centre prize
//         drop.
//       - ImpShopRoom's paint() only builds its stock (Generator may refuse
//         unported items), so it is constructed and sized, not painted.
//       - PlantsRoom is painted: all plant seed classes it can select are
//         ported, and the Level::plant body it needs is reproduced in
//         PlantsRoom.cpp.
//
// No gtest: plain checks, nonzero exit.

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "TestLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/ImpShopRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/LibraryHallRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/LibraryRingRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/MinefieldRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PatchRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PillarsRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PlantsRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PlatformRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RegionDecoBridgeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RegionDecoLineRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RegionDecoPatchRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RingRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RitualRoom.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace rooms = levels::rooms;
namespace standard = rooms::standard;
namespace watabou = spd::game::com::watabou::utils;

using watabou::Point;
using watabou::Random;

constexpr const char* kPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.";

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
	if (std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got %s, want %s)\n", what, got, want);
		++g_failures;
	}
}

// Constructs a room with a fixed Random seed (the constructor draws the size
// category). Rooms are identity objects (Room's copy is deleted), so they are
// owned by a unique_ptr.
template <class T>
std::unique_ptr<T> makeRoom(int64_t seed) {
	Random::pushGenerator(seed);
	std::unique_ptr<T> room(new T());
	Random::popGenerator();
	return room;
}

// The invariants every StandardRoom subclass keeps when it does not override
// maxWidth()/maxHeight(): one of the three Java categories, dimensions from
// it, and each room's documented Math.max floor on the minimum.
template <class T>
std::unique_ptr<T> checkStandardRoom(const char* simpleName, int floorMin,
                                    int64_t seed) {
	std::unique_ptr<T> room = makeRoom<T>(seed);

	char expected[160];
	std::snprintf(expected, sizeof(expected), "%s%s", kPrefix, simpleName);
	checkStr(room->javaClassName(), expected, "javaClassName");

	check(room->sizeCat == &standard::StandardRoom::SizeCategory::NORMAL ||
	          room->sizeCat == &standard::StandardRoom::SizeCategory::LARGE ||
	          room->sizeCat == &standard::StandardRoom::SizeCategory::GIANT,
	      "sizeCat is one of Java's constants");
	checkEq(room->maxWidth(), room->sizeCat->maxDim, "maxWidth == sizeCat.maxDim");
	checkEq(room->maxHeight(), room->sizeCat->maxDim,
	        "maxHeight == sizeCat.maxDim");
	check(room->minWidth() >= floorMin, "minWidth >= room floor");
	check(room->minHeight() >= floorMin, "minHeight >= room floor");
	check(room->minWidth() <= room->maxWidth(), "minWidth <= maxWidth");
	check(room->minHeight() <= room->maxHeight(), "minHeight <= maxHeight");
	return room;
}

// Objects painted on TestLevel with a fixed seed. The level is 24x24, the room
// is placed at (2,2) with the requested inclusive size, and afterwards the map
// must still be the same size with the room's top-left corner a wall.
template <class T>
void paintSmoke(T& room, int w, int h, int64_t seed, const char* what) {
	testrooms::TestLevel level;
	level.makeLevel(24, 24);
	// MinefieldRoom reads PathFinder.NEIGHBOURS8, which only exists after
	// setMapSize(); harmless for every other painter here.
	watabou::PathFinder::setMapSize(24, 24);
	room.set(2, 2, 2 + w - 1, 2 + h - 1);

	Random::pushGenerator(seed);
	room.paint(level);
	Random::popGenerator();

	checkEq(static_cast<long long>(level.map.size()), 24LL * 24LL, what);
	checkEq(level.map[static_cast<size_t>(level.pointToCell(Point(2, 2)))],
	        levels::Terrain::WALL, what);
}

// RitualRoom's real placeloot() calls Level::drop(), a loud stub. The paint
// body above it is what this test exercises.
class TestRitualRoom : public standard::RitualRoom {
protected:
	void placeloot(levels::Level& level, const Point& p) override {
		(void)level;
		(void)p;
	}
};

void testImpShopRoom() {
	std::unique_ptr<standard::ImpShopRoom> room =
		makeRoom<standard::ImpShopRoom>(7);

	char expected[160];
	std::snprintf(expected, sizeof(expected), "%sImpShopRoom", kPrefix);
	checkStr(room->javaClassName(), expected, "ImpShopRoom.javaClassName");

	checkEq(room->minWidth(), 9, "ImpShopRoom.minWidth");
	checkEq(room->minHeight(), 9, "ImpShopRoom.minHeight");
	checkEq(room->maxWidth(), 9, "ImpShopRoom.maxWidth");
	checkEq(room->maxHeight(), 9, "ImpShopRoom.maxHeight");
	checkEq(room->maxConnections(rooms::Room::ALL), 2,
	        "ImpShopRoom.maxConnections");
	check(!room->shopSpawned(), "ImpShopRoom.shopSpawned starts false");
}

void testSizeTables() {
	// Every overridden sizeCatProbs() is Java's table.
	{
		std::unique_ptr<standard::LibraryHallRoom> r =
			makeRoom<standard::LibraryHallRoom>(11);
		const std::array<float, 3> p = r->sizeCatProbs();
		checkEq(static_cast<long long>(p[0] * 100), 200, "LibraryHall probs[0]");
		checkEq(static_cast<long long>(p[1] * 100), 100, "LibraryHall probs[1]");
		checkEq(static_cast<long long>(p[2] * 100), 0, "LibraryHall probs[2]");
	}
	{
		std::unique_ptr<standard::LibraryRingRoom> r =
			makeRoom<standard::LibraryRingRoom>(12);
		const std::array<float, 3> p = r->sizeCatProbs();
		checkEq(static_cast<long long>(p[0] * 100), 400, "LibraryRing probs[0]");
		checkEq(static_cast<long long>(p[1] * 100), 200, "LibraryRing probs[1]");
		checkEq(static_cast<long long>(p[2] * 100), 100, "LibraryRing probs[2]");
	}
	{
		std::unique_ptr<standard::MinefieldRoom> r =
			makeRoom<standard::MinefieldRoom>(13);
		const std::array<float, 3> p = r->sizeCatProbs();
		checkEq(static_cast<long long>(p[0] * 100), 400, "Minefield probs[0]");
		checkEq(static_cast<long long>(p[1] * 100), 100, "Minefield probs[1]");
		checkEq(static_cast<long long>(p[2] * 100), 0, "Minefield probs[2]");
	}
	{
		std::unique_ptr<standard::PillarsRoom> r =
			makeRoom<standard::PillarsRoom>(14);
		const std::array<float, 3> p = r->sizeCatProbs();
		checkEq(static_cast<long long>(p[0] * 100), 900, "Pillars probs[0]");
		checkEq(static_cast<long long>(p[1] * 100), 300, "Pillars probs[1]");
		checkEq(static_cast<long long>(p[2] * 100), 100, "Pillars probs[2]");
	}
	{
		std::unique_ptr<standard::PlantsRoom> r =
			makeRoom<standard::PlantsRoom>(15);
		const std::array<float, 3> p = r->sizeCatProbs();
		checkEq(static_cast<long long>(p[0] * 100), 300, "Plants probs[0]");
		checkEq(static_cast<long long>(p[1] * 100), 100, "Plants probs[1]");
		checkEq(static_cast<long long>(p[2] * 100), 0, "Plants probs[2]");
	}
	{
		std::unique_ptr<standard::PlatformRoom> r =
			makeRoom<standard::PlatformRoom>(16);
		const std::array<float, 3> p = r->sizeCatProbs();
		checkEq(static_cast<long long>(p[0] * 100), 600, "Platform probs[0]");
		checkEq(static_cast<long long>(p[1] * 100), 300, "Platform probs[1]");
		checkEq(static_cast<long long>(p[2] * 100), 100, "Platform probs[2]");
	}
	{
		std::unique_ptr<standard::RegionDecoBridgeRoom> r =
			makeRoom<standard::RegionDecoBridgeRoom>(17);
		const std::array<float, 3> p = r->sizeCatProbs();
		checkEq(static_cast<long long>(p[0] * 100), 200,
		        "RegionDecoBridge probs[0]");
		checkEq(static_cast<long long>(p[1] * 100), 100,
		        "RegionDecoBridge probs[1]");
		checkEq(static_cast<long long>(p[2] * 100), 0,
		        "RegionDecoBridge probs[2]");
	}
	{
		std::unique_ptr<standard::RingRoom> r = makeRoom<standard::RingRoom>(18);
		const std::array<float, 3> p = r->sizeCatProbs();
		checkEq(static_cast<long long>(p[0] * 100), 900, "Ring probs[0]");
		checkEq(static_cast<long long>(p[1] * 100), 300, "Ring probs[1]");
		checkEq(static_cast<long long>(p[2] * 100), 100, "Ring probs[2]");
	}
	{
		std::unique_ptr<standard::RitualRoom> r =
			makeRoom<standard::RitualRoom>(19);
		const std::array<float, 3> p = r->sizeCatProbs();
		checkEq(static_cast<long long>(p[0] * 100), 600, "Ritual probs[0]");
		checkEq(static_cast<long long>(p[1] * 100), 300, "Ritual probs[1]");
		checkEq(static_cast<long long>(p[2] * 100), 100, "Ritual probs[2]");
	}
	// PatchRoom subclasses that do not override the table keep StandardRoom's
	// {1,0,0}.
	{
		std::unique_ptr<standard::RegionDecoPatchRoom> r =
			makeRoom<standard::RegionDecoPatchRoom>(20);
		const std::array<float, 3> p = r->sizeCatProbs();
		checkEq(static_cast<long long>(p[0] * 100), 100,
		        "RegionDecoPatch probs[0]");
		checkEq(static_cast<long long>(p[1] * 100), 0,
		        "RegionDecoPatch probs[1]");
		checkEq(static_cast<long long>(p[2] * 100), 0,
		        "RegionDecoPatch probs[2]");
	}
	{
		std::unique_ptr<standard::RegionDecoLineRoom> r =
			makeRoom<standard::RegionDecoLineRoom>(21);
		const std::array<float, 3> p = r->sizeCatProbs();
		checkEq(static_cast<long long>(p[0] * 100), 100,
		        "RegionDecoLine probs[0]");
		checkEq(static_cast<long long>(p[1] * 100), 0,
		        "RegionDecoLine probs[1]");
		checkEq(static_cast<long long>(p[2] * 100), 0,
		        "RegionDecoLine probs[2]");
	}
}

void testConstructionAndSizes() {
	std::unique_ptr<standard::LibraryHallRoom> libraryHall =
		checkStandardRoom<standard::LibraryHallRoom>("LibraryHallRoom", 7, 31);
	std::unique_ptr<standard::LibraryRingRoom> libraryRing =
		checkStandardRoom<standard::LibraryRingRoom>("LibraryRingRoom", 9, 32);
	std::unique_ptr<standard::MinefieldRoom> minefield =
		checkStandardRoom<standard::MinefieldRoom>("MinefieldRoom", 4, 33);
	std::unique_ptr<standard::PillarsRoom> pillars =
		checkStandardRoom<standard::PillarsRoom>("PillarsRoom", 7, 34);
	std::unique_ptr<standard::PlantsRoom> plants =
		checkStandardRoom<standard::PlantsRoom>("PlantsRoom", 5, 35);
	std::unique_ptr<standard::PlatformRoom> platform =
		checkStandardRoom<standard::PlatformRoom>("PlatformRoom", 6, 36);
	std::unique_ptr<standard::RegionDecoBridgeRoom> regionBridge =
		checkStandardRoom<standard::RegionDecoBridgeRoom>(
			"RegionDecoBridgeRoom", 5, 37);
	std::unique_ptr<standard::RegionDecoLineRoom> regionLine =
		checkStandardRoom<standard::RegionDecoLineRoom>("RegionDecoLineRoom", 5,
		                                               38);
	std::unique_ptr<standard::RegionDecoPatchRoom> regionPatch =
		checkStandardRoom<standard::RegionDecoPatchRoom>(
			"RegionDecoPatchRoom", 5, 39);
	std::unique_ptr<standard::RingRoom> ring =
		checkStandardRoom<standard::RingRoom>("RingRoom", 7, 40);
	std::unique_ptr<standard::RitualRoom> ritual =
		checkStandardRoom<standard::RitualRoom>("RitualRoom", 9, 41);

	// PatchRoom is abstract in Java and in C++: only its concrete subclasses
	// can be constructed, which the two lines above do.
	check(static_cast<standard::PatchRoom*>(regionPatch.get()) != nullptr,
	      "RegionDecoPatchRoom is a PatchRoom");
	check(static_cast<standard::PatchRoom*>(ritual.get()) != nullptr,
	      "RitualRoom is a PatchRoom");

	(void)libraryHall;
	(void)libraryRing;
	(void)minefield;
	(void)pillars;
	(void)plants;
	(void)platform;
	(void)regionBridge;
	(void)regionLine;
	(void)ring;
}

void testPaint() {
	{
		std::unique_ptr<standard::LibraryHallRoom> r =
			makeRoom<standard::LibraryHallRoom>(101);
		paintSmoke(*r, 11, 11, 201, "LibraryHallRoom paints");
	}
	{
		std::unique_ptr<standard::LibraryRingRoom> r =
			makeRoom<standard::LibraryRingRoom>(102);
		paintSmoke(*r, 11, 11, 202, "LibraryRingRoom paints");
	}
	{
		std::unique_ptr<standard::MinefieldRoom> r =
			makeRoom<standard::MinefieldRoom>(103);
		paintSmoke(*r, 9, 9, 203, "MinefieldRoom paints");
	}
	{
		std::unique_ptr<standard::PillarsRoom> r =
			makeRoom<standard::PillarsRoom>(104);
		paintSmoke(*r, 11, 11, 204, "PillarsRoom paints");
	}
	{
		std::unique_ptr<standard::PlantsRoom> r =
			makeRoom<standard::PlantsRoom>(105);
		paintSmoke(*r, 9, 9, 205, "PlantsRoom paints");
	}
	{
		std::unique_ptr<standard::PlatformRoom> r =
			makeRoom<standard::PlatformRoom>(106);
		paintSmoke(*r, 9, 9, 206, "PlatformRoom paints");
	}
	{
		std::unique_ptr<standard::RegionDecoBridgeRoom> r =
			makeRoom<standard::RegionDecoBridgeRoom>(107);
		paintSmoke(*r, 11, 11, 207, "RegionDecoBridgeRoom paints");
	}
	{
		std::unique_ptr<standard::RegionDecoLineRoom> r =
			makeRoom<standard::RegionDecoLineRoom>(108);
		paintSmoke(*r, 9, 9, 208, "RegionDecoLineRoom paints");
	}
	{
		std::unique_ptr<standard::RegionDecoPatchRoom> r =
			makeRoom<standard::RegionDecoPatchRoom>(109);
		paintSmoke(*r, 9, 9, 209, "RegionDecoPatchRoom paints");
	}
	{
		// 7x7: minDim < 10, so RingRoom never reaches placeCenterDetail()'s
		// Level::drop stub.
		std::unique_ptr<standard::RingRoom> r =
			makeRoom<standard::RingRoom>(110);
		paintSmoke(*r, 7, 7, 210, "RingRoom paints");
	}
	{
		std::unique_ptr<TestRitualRoom> r = makeRoom<TestRitualRoom>(111);
		paintSmoke(*r, 9, 9, 211, "RitualRoom paints (placeloot stubbed)");
	}
}

}  // namespace

int main() {
	testImpShopRoom();
	testConstructionAndSizes();
	testSizeTables();
	testPaint();

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
