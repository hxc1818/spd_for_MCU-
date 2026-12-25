// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.entrance.
// EntranceRoom (SPN v4.0.3). See EntranceRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/EntranceRoom.h"

#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/GuidePage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/journal/Guidebook.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
// The concrete variants the factory at the bottom constructs. Constructed
// DIRECTLY, not through the registry: a registry lookup is not a symbol
// reference, so the static library would prune their registration TUs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/CaveEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/CavesFissureEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/CellBlockEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/ChasmBridgeEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/ChasmEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/CircleBasinEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/HallwayEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/LibraryHallEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/LibraryRingEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/PillarsEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/RegionDecoBridgeEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/RegionDecoLineEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/RegionDecoPatchEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/RingEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/RitualEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/RuinsEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/StatueLineEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/StatuesEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/entrance/WaterBridgeEntranceRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/CircleWallEntranceRoom.h"
#include "game/com/watabou/utils/Point.h"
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
// (:102-133). Uses a separate generator so meta progression does not affect
// level generation.
void EntranceRoom::placeEarlyGuidePages(Level& level, Room& r) {
	using watabou::utils::Point;
	using watabou::utils::Random;

	Random::pushGenerator();

	// places the first guidebook page on floor 1
	if (Dungeon::depth == 1 &&
	    (!journal::Document::isPageRead(
	         journal::Document::ADVENTURERS_GUIDE,
	         spd::String(journal::Document::GUIDE_INTRO)) ||
	     SPDSettings::intro())) {
		int pos;
		do {
			// can't be on bottom row of tiles
			const int32_t x = Random::IntRange(r.left + 1, r.right - 1);
			const int32_t y = Random::IntRange(r.top + 1, r.bottom - 2);
			pos = level.pointToCell(Point(x, y));
		} while (pos == level.entrance() ||
		         level.map[static_cast<size_t>(pos)] == Terrain::REGION_DECO);
		level.drop(spd::makeRef<items::journal::Guidebook>(), pos);
		journal::Document::deletePage(
		    journal::Document::ADVENTURERS_GUIDE,
		    spd::String(journal::Document::GUIDE_INTRO));
	}

	// places the third guidebook page on floor 2
	if (Dungeon::depth == 2 &&
	    !journal::Document::isPageFound(
	        journal::Document::ADVENTURERS_GUIDE,
	        spd::String(journal::Document::GUIDE_SEARCHING))) {
		int pos;
		do {
			// can't be on bottom row of tiles
			const int32_t x = Random::IntRange(r.left + 1, r.right - 1);
			const int32_t y = Random::IntRange(r.top + 1, r.bottom - 2);
			pos = level.pointToCell(Point(x, y));
		} while (pos == level.entrance() ||
		         level.map[static_cast<size_t>(pos)] == Terrain::REGION_DECO);
		spd::Ref<items::journal::GuidePage> p =
		    spd::makeRef<items::journal::GuidePage>();
		p->page(spd::String(journal::Document::GUIDE_SEARCHING));
		level.drop(p, pos);
	}

	Random::popGenerator();
}

// Java: public static StandardRoom createEntrance() (:184-186)
//
// The 20-entry table and every per-depth chance row are Java's, verbatim. The
// ported variants are constructed DIRECTLY, not through the registry: a
// registry lookup is not a symbol reference, so the static library would prune
// their registration TUs (the StandardRoom::createRoom pattern). Index 11 is
// CircleWallEntranceRoom, which lives in the standard.exit package but is
// returned from here exactly like Java.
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

	// The selected Java class, checked against the constructed object so the
	// table cannot drift unnoticed.
	const char* const javaName = kRoomNames[index];

	// Ported entries are constructed DIRECTLY (not through the registry): a
	// registry lookup is not a symbol reference, so the static library would
	// prune their registration TUs.
	StandardRoom* room = nullptr;
	switch (index) {
	case 0:
		room = new WaterBridgeEntranceRoom();
		break;
	case 1:
		room = new RegionDecoPatchEntranceRoom();
		break;
	case 2:
		room = new RingEntranceRoom();
		break;
	case 3:
		room = new CircleBasinEntranceRoom();
		break;
	case 4:
		room = new RegionDecoLineEntranceRoom();
		break;
	case 5:
		room = new ChasmBridgeEntranceRoom();
		break;
	case 6:
		room = new PillarsEntranceRoom();
		break;
	case 7:
		room = new CellBlockEntranceRoom();
		break;
	case 8:
		room = new CaveEntranceRoom();
		break;
	case 9:
		room = new RegionDecoBridgeEntranceRoom();
		break;
	case 10:
		room = new CavesFissureEntranceRoom();
		break;
	case 11:
		room = new exit::CircleWallEntranceRoom();
		break;
	case 12:
		room = new HallwayEntranceRoom();
		break;
	case 13:
		room = new StatuesEntranceRoom();
		break;
	case 14:
		room = new LibraryHallEntranceRoom();
		break;
	case 15:
		room = new LibraryRingEntranceRoom();
		break;
	case 16:
		room = new RegionDecoPatchEntranceRoom();
		break;
	case 17:
		room = new RuinsEntranceRoom();
		break;
	case 18:
		room = new ChasmEntranceRoom();
		break;
	case 19:
		room = new RitualEntranceRoom();
		break;
	default:
		break;
	}
	if (room == nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"EntranceRoom::createEntrance() selected unported room class %s "
			"(depth %d, index %d)", javaName, depth, index);
	}
	if (std::strcmp(room->javaClassName(), javaName) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"EntranceRoom::createEntrance(): entry %s built %s", javaName,
			room->javaClassName());
	}
	return room;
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
