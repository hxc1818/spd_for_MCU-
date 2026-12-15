// SPD-MCU -- tests for wave 34A's hand-ported standard rooms A
// (AquariumRoom .. HallwayRoom).
//
// Plain checks, no gtest: every failure is printed and counted, and main
// returns nonzero when anything failed (the tests/rooms/test_room.cpp style).
//
// It deliberately does NOT include generated_standard_rooms.generated.h:
// EmptyRoom and CircleWallRoom also live there at 552dd2c and including both
// definitions in one TU would be a redefinition. Integration retires the
// generated copies (see the report).
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "TestLevel.h"

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/AquariumRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/BurnedRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CaveRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CavesFissureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CellBlockRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/ChasmBridgeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/ChasmRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CircleBasinRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CircleWallRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/EmptyRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/FissureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/GrassyGraveRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/HallwayRoom.h"
#include "game/com/watabou/utils/Random.h"

namespace {

using spd::game::com::watabou::utils::Random;
using namespace spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::
	rooms::standard;

int failures = 0;

void check(bool condition, const char* what) {
	if (!condition) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		failures++;
	}
}

// Every RNG-touching constructor/paint runs on a fixed generator so the test
// is deterministic, and the generator is popped again (Random's stack).
struct SeedGuard {
	explicit SeedGuard(int64_t seed) { Random::pushGenerator(seed); }
	~SeedGuard() { Random::popGenerator(); }
	SeedGuard(const SeedGuard&) = delete;
	SeedGuard& operator=(const SeedGuard&) = delete;
};

bool validSizeCat(const StandardRoom& room) {
	for (const auto* cat : StandardRoom::SizeCategory::values()) {
		if (room.sizeCat == cat) return true;
	}
	return false;
}

// Java's dimensions are derived from sizeCat; every room must stay coherent.
template <class RoomT>
void checkDimensions(RoomT& room, const char* name) {
	check(room.sizeCat != nullptr, name);
	check(validSizeCat(room), name);
	check(room.minWidth() > 0 && room.minWidth() <= room.maxWidth(), name);
	check(room.minHeight() > 0 && room.minHeight() <= room.maxHeight(), name);
	check(room.maxWidth() == room.sizeCat->maxDim, name);
	check(room.maxHeight() == room.sizeCat->maxDim, name);
}

// Paint into a real 20x20 TestLevel; the room is placed with a 1-tile margin.
template <class RoomT>
void paintSmoke(const char* name, int64_t seed) {
	SeedGuard guard(seed);
	RoomT room;
	room.set(1, 1, 18, 18);
	testrooms::TestLevel level;
	level.makeLevel(20, 20);
	room.paint(level);
	check(level.length() == 400, name);
}

}  // namespace

int main() {
	// ---------------------------------------------------------------- Empty
	{
		SeedGuard guard(1);
		EmptyRoom room;
		check(std::strcmp(room.javaClassName(),
		                  EmptyRoom::JAVA_CLASS_NAME) == 0,
		      "EmptyRoom identity");
		checkDimensions(room, "EmptyRoom dimensions");
		check(room.minWidth() == room.sizeCat->minDim, "EmptyRoom minWidth");
	}
	paintSmoke<EmptyRoom>("EmptyRoom paint", 11);

	// ----------------------------------------------------------- CircleWall
	{
		SeedGuard guard(2);
		CircleWallRoom room;
		check(std::strcmp(room.javaClassName(),
		                  CircleWallRoom::JAVA_CLASS_NAME) == 0,
		      "CircleWallRoom identity");
		checkDimensions(room, "CircleWallRoom dimensions");
	}
	paintSmoke<CircleWallRoom>("CircleWallRoom paint", 12);

	// -------------------------------------------------------------- Aquarium
	{
		SeedGuard guard(3);
		AquariumRoom room;
		check(std::strcmp(room.javaClassName(),
		                  AquariumRoom::JAVA_CLASS_NAME) == 0,
		      "AquariumRoom identity");
		checkDimensions(room, "AquariumRoom dimensions");
		check(room.minWidth() == spd::Math::max(room.sizeCat->minDim, 7),
		      "AquariumRoom minWidth = max(sizeCat, 7)");
		check(room.minHeight() == spd::Math::max(room.sizeCat->minDim, 7),
		      "AquariumRoom minHeight = max(sizeCat, 7)");
	}
	paintSmoke<AquariumRoom>("AquariumRoom paint", 13);

	// --------------------------------------------------------------- Burned
	{
		SeedGuard guard(4);
		BurnedRoom room;
		check(std::strcmp(room.javaClassName(), BurnedRoom::JAVA_CLASS_NAME) == 0,
		      "BurnedRoom identity");
		checkDimensions(room, "BurnedRoom dimensions");
	}
	paintSmoke<BurnedRoom>("BurnedRoom paint", 14);

	// ----------------------------------------------------------------- Cave
	{
		SeedGuard guard(5);
		CaveRoom room;
		check(std::strcmp(room.javaClassName(), CaveRoom::JAVA_CLASS_NAME) == 0,
		      "CaveRoom identity");
		checkDimensions(room, "CaveRoom dimensions");
		check(room.minWidth() == spd::Math::max(room.sizeCat->minDim, 5),
		      "CaveRoom minWidth = max(sizeCat, 5)");
	}
	paintSmoke<CaveRoom>("CaveRoom paint", 15);

	// -------------------------------------------------------- CavesFissure
	{
		SeedGuard guard(6);
		CavesFissureRoom room;
		check(std::strcmp(room.javaClassName(),
		                  CavesFissureRoom::JAVA_CLASS_NAME) == 0,
		      "CavesFissureRoom identity");
		checkDimensions(room, "CavesFissureRoom dimensions");
		check(room.minWidth() == spd::Math::max(room.sizeCat->minDim, 7),
		      "CavesFissureRoom minWidth = max(sizeCat, 7)");
		// paint() is a retry-until-pathable loop over PathFinder; it is not
		// driven here because a failure would spin rather than report. The
		// construction, dimensions and identity above are what this file
		// covers for it.
	}

	// ------------------------------------------------------------ CellBlock
	{
		SeedGuard guard(7);
		CellBlockRoom room;
		check(std::strcmp(room.javaClassName(),
		                  CellBlockRoom::JAVA_CLASS_NAME) == 0,
		      "CellBlockRoom identity");
		checkDimensions(room, "CellBlockRoom dimensions");
	}
	paintSmoke<CellBlockRoom>("CellBlockRoom paint", 17);

	// ---------------------------------------------------------- ChasmBridge
	{
		SeedGuard guard(8);
		ChasmBridgeRoom room;
		check(std::strcmp(room.javaClassName(),
		                  ChasmBridgeRoom::JAVA_CLASS_NAME) == 0,
		      "ChasmBridgeRoom identity");
		checkDimensions(room, "ChasmBridgeRoom dimensions");
		check(room.minWidth() == spd::Math::max(room.sizeCat->minDim, 5),
		      "ChasmBridgeRoom minWidth = max(sizeCat, 5)");
	}
	paintSmoke<ChasmBridgeRoom>("ChasmBridgeRoom paint", 18);

	// -------------------------------------------------------------- Chasm
	{
		SeedGuard guard(9);
		ChasmRoom room;
		check(std::strcmp(room.javaClassName(), ChasmRoom::JAVA_CLASS_NAME) == 0,
		      "ChasmRoom identity");
		checkDimensions(room, "ChasmRoom dimensions");
		check(room.minWidth() == spd::Math::max(room.sizeCat->minDim, 5),
		      "ChasmRoom minWidth = max(sizeCat, 5)");
	}
	paintSmoke<ChasmRoom>("ChasmRoom paint", 19);

	// -------------------------------------------------------- CircleBasin
	{
		SeedGuard guard(10);
		CircleBasinRoom room;
		check(std::strcmp(room.javaClassName(),
		                  CircleBasinRoom::JAVA_CLASS_NAME) == 0,
		      "CircleBasinRoom identity");
		checkDimensions(room, "CircleBasinRoom dimensions");
		check(room.minWidth() == room.sizeCat->minDim + 1,
		      "CircleBasinRoom minWidth = sizeCat + 1");

		// The resize shadow trims an even dimension (Rect::resize is
		// non-virtual, so this must be called on the concrete type).
		room.set(1, 1, 18, 18);
		room.resize(18, 18);
		check(room.width() % 2 == 1, "CircleBasinRoom resize keeps odd width");
		check(room.height() % 2 == 1, "CircleBasinRoom resize keeps odd height");
	}
	paintSmoke<CircleBasinRoom>("CircleBasinRoom paint", 20);

	// --------------------------------------------------------------- Fissure
	{
		SeedGuard guard(11);
		FissureRoom room;
		check(std::strcmp(room.javaClassName(),
		                  FissureRoom::JAVA_CLASS_NAME) == 0,
		      "FissureRoom identity");
		checkDimensions(room, "FissureRoom dimensions");
		check(room.minWidth() == spd::Math::max(room.sizeCat->minDim, 5),
		      "FissureRoom minWidth = max(sizeCat, 5)");
	}
	paintSmoke<FissureRoom>("FissureRoom paint", 21);

	// ----------------------------------------------------------- GrassyGrave
	{
		SeedGuard guard(12);
		GrassyGraveRoom room;
		check(std::strcmp(room.javaClassName(),
		                  GrassyGraveRoom::JAVA_CLASS_NAME) == 0,
		      "GrassyGraveRoom identity");
		checkDimensions(room, "GrassyGraveRoom dimensions");
		// paint() intentionally not driven: its tomb placement calls
		// Level::drop(), which is a loud stub at 552dd2c.
	}

	// -------------------------------------------------------------- Hallway
	{
		SeedGuard guard(13);
		HallwayRoom room;
		check(std::strcmp(room.javaClassName(),
		                  HallwayRoom::JAVA_CLASS_NAME) == 0,
		      "HallwayRoom identity");
		checkDimensions(room, "HallwayRoom dimensions");
		check(room.minWidth() == spd::Math::max(room.sizeCat->minDim, 5),
		      "HallwayRoom minWidth = max(sizeCat, 5)");
	}
	paintSmoke<HallwayRoom>("HallwayRoom paint", 23);

	if (failures != 0) {
		std::fprintf(stderr, "%d failure(s)\n", failures);
		return 1;
	}
	std::printf("wave34 std rooms A: all checks passed\n");
	return 0;
}
