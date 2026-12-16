// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.ExitRoom
// (SPN v4.0.3). See ExitRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ExitRoom.h"

#include <cstdint>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/CaveExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/CavesFissureExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/CellBlockExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ChasmBridgeExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ChasmExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/CircleBasinExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/CircleWallExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/HallwayExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/LibraryHallExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/LibraryRingExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/PillarsExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/RegionDecoBridgeExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/RegionDecoLineExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/RegionDecoPatchExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/RingExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/RitualExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/RuinsExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/StatuesExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/WaterBridgeExitRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace exit {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

namespace {

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

}  // namespace

// Java: @Override public int minWidth() { return Math.max(super.minWidth(),5); }
// (:39-42)
int ExitRoom::minWidth() const {
	return spd::Math::max(StandardRoom::minWidth(), 5);
}

// Java: @Override public int minHeight() (:44-47)
int ExitRoom::minHeight() const {
	return spd::Math::max(StandardRoom::minHeight(), 5);
}

// Java: @Override public boolean isExit() { return true; } (:49-52)
bool ExitRoom::isExit() const {
	return true;
}

// Java: public void paint(Level level) (:54-66)
void ExitRoom::paint(Level& level) {
	// Room overloads: Java's virtual width()/height() are inclusive here.
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			// Java dereferences the null Door here.
			spd::throwJavaException(
				"NullPointerException",
				"ExitRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	const int exit = level.pointToCell(random(2));
	Painter::set(level, exit, Terrain::EXIT);
	level.transitions.add(
		spd::makeRef<features::LevelTransition>(
			level, exit, features::LevelTransition::Type::REGULAR_EXIT));
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l) (:68-71)
bool ExitRoom::canPlaceCharacter(const Point& p, Level& l) const {
	return Room::canPlaceCharacter(p, l) && l.pointToCell(p) != l.exit();
}

// Java: public static StandardRoom createExit() (:121-123)
//
// The table and per-depth chance rows are Java's verbatim, and every concrete
// exit variant in the table is ported, so the single weighted draw selects the
// same class Java would.
StandardRoom* ExitRoom::createExit() {
	static const char* const kRoomNames[] = {
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.WaterBridgeExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RegionDecoPatchExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RingExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.CircleBasinExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RegionDecoLineExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.ChasmBridgeExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.PillarsExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.CellBlockExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.CaveExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RegionDecoBridgeExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.CavesFissureExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.CircleWallExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.HallwayExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.StatuesExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.LibraryHallExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.LibraryRingExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RegionDecoPatchExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RuinsExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.ChasmExitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.RitualExitRoom",
	};
	static_assert(sizeof(kRoomNames) / sizeof(kRoomNames[0]) == 20,
	              "ExitRoom.createExit table must match the Java list");

	static const float e1[] = {4, 3, 0, 0, 0, 0, 0, 0, 0, 0,
	                          0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
	static const float e2[] = {4, 3, 2, 1, 0, 0, 0, 0, 0, 0,
	                          0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
	static const float e6[] = {0, 0, 0, 0, 4, 3, 2, 1, 0, 0,
	                          0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
	static const float e11[] = {0, 0, 0, 0, 0, 0, 0, 0, 4, 3,
	                           2, 1, 0, 0, 0, 0, 0, 0, 0, 0};
	static const float e16[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	                           0, 0, 4, 3, 2, 1, 0, 0, 0, 0};
	static const float e21[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	                           0, 0, 0, 0, 0, 0, 4, 3, 2, 1};
	static const float* const kRows[27] = {
		nullptr, e1, e2, e2, e2, e2,  // 0-5
		e6, e6, e6, e6, e6, e11,      // 6-11
		e11, e11, e11, e11, e16, e16, // 12-17
		e16, e16, e16, e21, e21, e21, // 18-23
		e21, e21, e21,               // 24-26
	};

	const int depth = Dungeon::depth;
	if (depth < 0 || depth >= 27) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "ExitRoom::createExit(): depth %d", depth);
	}
	const float* const row = kRows[depth];
	if (row == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ExitRoom::createExit(): no chance table for depth %d", depth);
	}
	const int index = Random::chances(row, 20);
	if (index < 0) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "ExitRoom::createExit(): chances() = %d", index);
	}
	// The selected Java class, used by the default branch below if the
	// switch ever falls out of sync with the table.
	const char* const javaName = kRoomNames[index];

	switch (index) {
	case 0: return new WaterBridgeExitRoom();
	case 1: return new RegionDecoPatchExitRoom();
	case 2: return new RingExitRoom();
	case 3: return new CircleBasinExitRoom();
	case 4: return new RegionDecoLineExitRoom();
	case 5: return new ChasmBridgeExitRoom();
	case 6: return new PillarsExitRoom();
	case 7: return new CellBlockExitRoom();
	case 8: return new CaveExitRoom();
	case 9: return new RegionDecoBridgeExitRoom();
	case 10: return new CavesFissureExitRoom();
	case 11: return new CircleWallExitRoom();
	case 12: return new HallwayExitRoom();
	case 13: return new StatuesExitRoom();
	case 14: return new LibraryHallExitRoom();
	case 15: return new LibraryRingExitRoom();
	case 16: return new RegionDecoPatchExitRoom();
	case 17: return new RuinsExitRoom();
	case 18: return new ChasmExitRoom();
	case 19: return new RitualExitRoom();
	default:
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"ExitRoom::createExit(): no port for index %d (%s)", index,
			javaName);
	}
}

const char* ExitRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.ExitRoom",
	ExitRoom);

}  // namespace

}  // namespace exit
}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
