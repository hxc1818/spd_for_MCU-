// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// EntranceRoom (SPN v4.0.3). See EntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/EntranceRoom.h"

#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {
namespace entrance {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

// Java: @Override public int minWidth() { return Math.max(super.minWidth(),5); }
// (:44-47)
int EntranceRoom::minWidth() const {
	return spd::Math::max(StandardRoom::minWidth(), 5);
}

// Java: @Override public int minHeight() (:49-52)
int EntranceRoom::minHeight() const {
	return spd::Math::max(StandardRoom::minHeight(), 5);
}

// Java: @Override public boolean isEntrance() { return true; } (:54-57)
bool EntranceRoom::isEntrance() const {
	return true;
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain) (:59-66)
bool EntranceRoom::canMerge(Level& l, Room& other, const Point& p,
                            int mergeTerrain) {
	if (Dungeon::depth <= 2) {
		return false;
	}
	return StandardRoom::canMerge(l, other, p, mergeTerrain);
}

// Java: @Override public boolean canPlaceTrap(Point p) (:68-75)
bool EntranceRoom::canPlaceTrap(const Point& p) const {
	if (Dungeon::depth == 1) {
		return false;
	}
	return StandardRoom::canPlaceTrap(p);
}

// Java: public void paint(Level level) (:77-100)
void EntranceRoom::paint(Level& level) {
	// Room overloads: Java's virtual width()/height() are inclusive here.
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			// Java dereferences the null Door here.
			spd::throwJavaException(
				"NullPointerException",
				"EntranceRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	int entrance;
	do {
		entrance = level.pointToCell(random(2));
	} while (level.findMob(entrance) != nullptr);
	Painter::set(level, entrance, Terrain::ENTRANCE);

	if (Dungeon::depth == 1) {
		level.transitions.add(spd::makeRef<features::LevelTransition>(
			level, entrance, features::LevelTransition::Type::SURFACE));
	} else {
		level.transitions.add(spd::makeRef<features::LevelTransition>(
			level, entrance,
			features::LevelTransition::Type::REGULAR_ENTRANCE));
	}

	placeEarlyGuidePages(level, *this);
}

// Java: public static void placeEarlyGuidePages(Level level, Room r)
// (:102-133)
//
// TODO: port Document (ADVENTURERS_GUIDE, GUIDE_INTRO, GUIDE_SEARCHING),
// Guidebook, GuidePage, SPDSettings.intro() and Level::drop(). Until then the
// guide pages cannot be placed, and the method is a no-op: it draws no random
// numbers, so the generator stack stays balanced and level generation is not
// perturbed. The Java body pushes a separate generator around its two
// placements; restore that push/pop together with the page code.
void EntranceRoom::placeEarlyGuidePages(Level& level, Room& r) {
	(void)level;
	(void)r;
}

// Java: public static StandardRoom createEntrance() (:184-186)
//
// The 20-entry table and every per-depth chance row are Java's, verbatim. No
// concrete entrance variant is ported yet, so after making Java's single
// weighted draw the port returns the base EntranceRoom instead of aborting
// the whole level: the base paint() is the variant paint minus its decoration.
// TODO: when a variant lands, add its index to a switch here and return it
// directly (the StandardRoom::createRoom pattern) -- the indices are:
//   0 WaterBridge, 1 RegionDecoPatch, 2 Ring, 3 CircleBasin,
//   4 RegionDecoLine, 5 ChasmBridge, 6 Pillars, 7 CellBlock,
//   8 Cave, 9 RegionDecoBridge, 10 CavesFissure, 11 CircleWall (exit pkg),
//   12 Hallway, 13 Statues, 14 LibraryHall, 15 LibraryRing,
//   16 RegionDecoPatch (again), 17 Ruins, 18 Chasm, 19 Ritual.
StandardRoom* EntranceRoom::createEntrance() {
	static const char* const kRoomNames[] = {
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.WaterBridgeEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RegionDecoPatchEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RingEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.CircleBasinEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RegionDecoLineEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.ChasmBridgeEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.PillarsEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.CellBlockEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.CaveEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RegionDecoBridgeEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.CavesFissureEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.exit.CircleWallEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.HallwayEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.StatuesEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.LibraryHallEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.LibraryRingEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RegionDecoPatchEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RuinsEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.ChasmEntranceRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.RitualEntranceRoom",
	};
	static_assert(sizeof(kRoomNames) / sizeof(kRoomNames[0]) == 20,
	              "EntranceRoom.createEntrance table must match the Java list");

	static const float e1[] = {4, 3, 0, 0, 0, 0, 0, 0, 0, 0,
	                          0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
	static const float e3[] = {4, 3, 2, 1, 0, 0, 0, 0, 0, 0,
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
		nullptr, e1, e1, e3, e3, e3,  // 0-5
		e6, e6, e6, e6, e6, e11,      // 6-11
		e11, e11, e11, e11, e16, e16, // 12-17
		e16, e16, e16, e21, e21, e21, // 18-23
		e21, e21, e21,               // 24-26
	};

	const int depth = Dungeon::depth;
	if (depth < 0 || depth >= 27) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"EntranceRoom::createEntrance(): depth %d", depth);
	}
	const float* const row = kRows[depth];
	if (row == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"EntranceRoom::createEntrance(): no chance table for depth %d",
			depth);
	}
	const int index = Random::chances(row, 20);
	if (index < 0) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"EntranceRoom::createEntrance(): chances() = %d", index);
	}

	// The selected Java class (kept so the table cannot drift unnoticed).
	const char* const javaName = kRoomNames[index];
	(void)javaName;

	return new EntranceRoom();
}

bool EntranceRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       StandardRoom::isInstanceOf(javaClassName);
}

const char* EntranceRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.EntranceRoom",
	EntranceRoom);

}  // namespace

}  // namespace entrance
}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
