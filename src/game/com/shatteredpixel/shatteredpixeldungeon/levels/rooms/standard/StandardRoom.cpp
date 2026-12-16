// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StandardRoom
// (SPN v4.0.3). See StandardRoom.h for the enum-with-data representation and
// the constructor-order caveat.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

#include <cstdint>
#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/AquariumRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/BurnedRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CaveRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CavesFissureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CellBlockRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/ChasmBridgeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/ChasmRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CircleBasinRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CirclePitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/FissureRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/GrassyGraveRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/HallwayRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/LibraryHallRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/LibraryRingRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/MinefieldRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PillarsRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PlantsRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PlatformRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RegionDecoBridgeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RegionDecoLineRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RegionDecoPatchRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RingRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RitualRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RuinsRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/SegmentedLibraryRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/SegmentedRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/SewerPipeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StatuesRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StripedRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StudyRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/SuspiciousChestRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/WaterBridgeRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/generated_standard_rooms.generated.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

namespace {

// Java int arithmetic wraps; C++ signed overflow is UB.
int32_t javaAdd(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) +
	                            static_cast<uint32_t>(b));
}
int32_t javaSub(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) -
	                            static_cast<uint32_t>(b));
}
int32_t javaMul(int32_t a, int32_t b) {
	return static_cast<int32_t>(static_cast<uint32_t>(a) *
	                            static_cast<uint32_t>(b));
}

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Static-archive linkage anchors (Armor.cpp/Food.cpp kLink* pattern): the
// rooms retired from generated_standard_rooms.generated.cpp live in their own
// TUs whose only global effect is their SPD_REGISTER_CLASS initializer. A
// static library drops an archive member that no one references, and the
// registry then refuses the room by name. These never-called thunks supply
// the missing constructor references; the volatile reads in the StandardRoom
// constructor stop the optimiser from discarding them.
spd::Ref<CircleWallRoom> (*volatile const kLinkCircleWallRoom)() = []() {
	return spd::makeRef<CircleWallRoom>();
};
spd::Ref<EmptyRoom> (*volatile const kLinkEmptyRoom)() = []() {
	return spd::makeRef<EmptyRoom>();
};
spd::Ref<SkullsRoom> (*volatile const kLinkSkullsRoom)() = []() {
	return spd::makeRef<SkullsRoom>();
};

}  // namespace

// ---------------------------------------------------------------------------
// SizeCategory (:36-51)
// ---------------------------------------------------------------------------

StandardRoom::SizeCategory::SizeCategory(const char* name, int minDim,
                                         int maxDim, int roomValue)
	: name(name), minDim(minDim), maxDim(maxDim), roomValue(roomValue) {}

const StandardRoom::SizeCategory StandardRoom::SizeCategory::NORMAL(
	"NORMAL", 4, 10, 1);
const StandardRoom::SizeCategory StandardRoom::SizeCategory::LARGE(
	"LARGE", 10, 14, 2);
const StandardRoom::SizeCategory StandardRoom::SizeCategory::GIANT(
	"GIANT", 14, 18, 3);

const std::array<const StandardRoom::SizeCategory*, 3>&
StandardRoom::SizeCategory::values() {
	static const std::array<const SizeCategory*, 3> kValues = {
		&NORMAL, &LARGE, &GIANT};
	return kValues;
}

// ---------------------------------------------------------------------------
// Construction and size category (:53-90)
// ---------------------------------------------------------------------------

// Java: { setSizeCat(); } -- the instance initialiser (:54). See the header's
// constructor-order caveat.
StandardRoom::StandardRoom() {
	// Linker anchors, not calls: see kLinkCircleWallRoom.
	(void)kLinkCircleWallRoom;
	(void)kLinkEmptyRoom;
	(void)kLinkSkullsRoom;
	setSizeCat();
}

// The DeferSizeCat form: the subclass calls setSizeCat() itself, so Java's
// single virtual-dispatch draw happens exactly once with the override table.
StandardRoom::StandardRoom(DeferSizeCat) {}

// Java: public float[] sizeCatProbs() (:58-61) -- always normal by default.
std::array<float, 3> StandardRoom::sizeCatProbs() const {
	return {1.0f, 0.0f, 0.0f};
}

// Java: public boolean setSizeCat() (:63-65)
bool StandardRoom::setSizeCat() {
	return setSizeCat(0, static_cast<int>(SizeCategory::values().size()) - 1);
}

// Java: public boolean setSizeCat(int maxRoomValue) (:68-70)
//   return setSizeCat(0, maxRoomValue-1);
bool StandardRoom::setSizeCat(int maxRoomValue) {
	return setSizeCat(0, javaSub(maxRoomValue, 1));
}

// Java: public boolean setSizeCat(int minOrdinal, int maxOrdinal) (:73-90)
bool StandardRoom::setSizeCat(int minOrdinal, int maxOrdinal) {
	std::array<float, 3> probs = sizeCatProbs();
	const std::array<const SizeCategory*, 3>& categories =
		SizeCategory::values();

	if (probs.size() != categories.size()) return false;

	for (int i = 0; i < minOrdinal; i++) {
		if (i < 0 || static_cast<size_t>(i) >= probs.size()) {
			// Java indexes the returned float[] unchecked.
			spd::throwJavaException("ArrayIndexOutOfBoundsException",
			                        "StandardRoom::setSizeCat: index %d", i);
		}
		probs[static_cast<size_t>(i)] = 0;
	}
	for (int32_t i = javaAdd(maxOrdinal, 1);
	     i < static_cast<int32_t>(categories.size()); i = javaAdd(i, 1)) {
		if (i < 0 || static_cast<size_t>(i) >= probs.size()) {
			spd::throwJavaException("ArrayIndexOutOfBoundsException",
			                        "StandardRoom::setSizeCat: index %d", i);
		}
		probs[static_cast<size_t>(i)] = 0;
	}

	const int ordinal = Random::chances(probs.data(), probs.size());

	if (ordinal != -1) {
		sizeCat = categories[static_cast<size_t>(ordinal)];
		return true;
	}
	return false;
}

// ---------------------------------------------------------------------------
// Geometry and weights (:92-121)
// ---------------------------------------------------------------------------

// Java: @Override public int minWidth() { return sizeCat.minDim; } (:92-94)
// (and the three siblings). A null sizeCat is Java's NPE.
int StandardRoom::minWidth() const {
	if (sizeCat == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "StandardRoom::minWidth(): sizeCat is null");
	}
	return sizeCat->minDim;
}

int StandardRoom::maxWidth() const {
	if (sizeCat == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "StandardRoom::maxWidth(): sizeCat is null");
	}
	return sizeCat->maxDim;
}

int StandardRoom::minHeight() const {
	if (sizeCat == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "StandardRoom::minHeight(): sizeCat is null");
	}
	return sizeCat->minDim;
}

int StandardRoom::maxHeight() const {
	if (sizeCat == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "StandardRoom::maxHeight(): sizeCat is null");
	}
	return sizeCat->maxDim;
}

// Java: public int sizeFactor() { return sizeCat.roomValue; } (:102-104)
int StandardRoom::sizeFactor() const {
	if (sizeCat == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "StandardRoom::sizeFactor(): sizeCat is null");
	}
	return sizeCat->roomValue;
}

// Java: public int mobSpawnWeight() (:106-111)
int StandardRoom::mobSpawnWeight() const {
	if (isEntrance()) {
		return 1;  // entrance rooms don't have higher mob spawns
	}
	return sizeFactor();
}

// Java: public int connectionWeight() (:113-115)
int StandardRoom::connectionWeight() const {
	const int f = sizeFactor();
	return javaMul(f, f);
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain) (:117-121)
bool StandardRoom::canMerge(Level& l, Room& other, const Point& p,
                            int mergeTerrain) {
	(void)other;
	(void)mergeTerrain;
	const int cell = l.pointToCell(pointInside(p, 1));
	if (cell < 0 || static_cast<size_t>(cell) >= l.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "StandardRoom::canMerge: cell %d, map %d", cell,
		                        static_cast<int>(l.map.size()));
	}
	const int32_t terrain = l.map[static_cast<size_t>(cell)];
	if (terrain < 0 || static_cast<size_t>(terrain) >= Terrain::flags.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "StandardRoom::canMerge: terrain %d outside "
		                        "Terrain.flags[256]",
		                        terrain);
	}
	return (Terrain::flags[static_cast<size_t>(terrain)] & Terrain::SOLID) ==
	       0;
}

// Java's `instanceof StandardRoom`: the class-name chain test (Room.h). All
// concrete standard rooms inherit this override.
bool StandardRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       Room::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Room family entry point (:190-192)
// ---------------------------------------------------------------------------

// Java: public static StandardRoom createRoom() { return Reflection
//   .newInstance(rooms.get(Random.chances(chances[Dungeon.depth]))); }
// (:190-192)
//
// The table and every per-depth chance row are Java's, verbatim; entries are
// JVM binary names so an unported room aborts with its exact Java name only
// when it is selected (the three ported entries -- CirclePitRoom,
// CircleWallRoom, SkullsRoom -- construct through the registry).
StandardRoom* StandardRoom::createRoom() {
	static const char* const kRoomNames[] = {
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SewerPipeRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RingRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.WaterBridgeRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RegionDecoPatchRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CircleBasinRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RegionDecoLineRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SegmentedRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.PillarsRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.ChasmBridgeRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CellBlockRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CaveRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RegionDecoBridgeRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CavesFissureRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CirclePitRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CircleWallRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.HallwayRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.LibraryHallRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.LibraryRingRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StatuesRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SegmentedLibraryRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RuinsRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RegionDecoPatchRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.ChasmRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SkullsRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.RitualRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.PlantsRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.AquariumRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.PlatformRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.BurnedRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.FissureRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.GrassyGraveRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StripedRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StudyRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SuspiciousChestRoom",
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.MinefieldRoom",
	};
	static_assert(sizeof(kRoomNames) / sizeof(kRoomNames[0]) == 35,
	              "StandardRoom.createRoom table must match the Java list");

	// Java rows; repeated rows share one array exactly like the Java aliases.
	static const float r1[] = {16, 8, 8, 4, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	                           0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 1,
	                           0, 1, 1, 0, 0};
	static const float r2[] = {16, 8, 8, 4, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	                           0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1,
	                           1, 1, 1, 1, 1};
	static const float r5[] = {16, 8, 8, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	                           0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	                           0, 0, 0, 0, 0};
	static const float r6[] = {0, 0, 0, 0, 0, 10, 10, 10, 5, 5, 0, 0, 0, 0, 0,
	                           0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1,
	                           1, 1, 1, 1, 1};
	static const float r11[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 16, 8, 8, 4, 4,
	                            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1,
	                            1, 1, 1, 1, 1};
	static const float r16[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	                            10, 10, 10, 5, 5, 0, 0, 0, 0, 0, 1, 1, 1, 1,
	                            1, 1, 1, 1, 1, 1};
	static const float r21[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	                            0, 0, 0, 0, 0, 10, 10, 10, 5, 5, 1, 1, 1, 1,
	                            1, 1, 1, 1, 1, 1};
	static const float* const kRows[27] = {
		nullptr, r1, r2, r2, r2, r5,  // 0-5
		r6, r6, r6, r6, r6, r11,      // 6-11
		r11, r11, r11, r11, r16, r16, // 12-17
		r16, r16, r16, r21, r21, r21, // 18-23
		r21, r21, r21,               // 24-26
	};

	const int depth = Dungeon::depth;
	if (depth < 0 || depth >= 27) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "StandardRoom::createRoom(): depth %d", depth);
	}
	const float* const row = kRows[depth];
	if (row == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"StandardRoom::createRoom(): no chance table for depth %d", depth);
	}
	const int index = Random::chances(row, 35);
	if (index < 0) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "StandardRoom::createRoom(): chances() = %d",
		                        index);
	}
	const char* const javaName = kRoomNames[index];

	// Every entry is constructed DIRECTLY (not through the registry): a
	// registry lookup is not a symbol reference, so the static library would
	// prune the room registration TUs. The switch follows the Java list order.
	StandardRoom* room = nullptr;
	switch (index) {
	case 0: room = new SewerPipeRoom(); break;
	case 1: room = new RingRoom(); break;
	case 2: room = new WaterBridgeRoom(); break;
	case 3: room = new RegionDecoPatchRoom(); break;
	case 4: room = new CircleBasinRoom(); break;
	case 5: room = new RegionDecoLineRoom(); break;
	case 6: room = new SegmentedRoom(); break;
	case 7: room = new PillarsRoom(); break;
	case 8: room = new ChasmBridgeRoom(); break;
	case 9: room = new CellBlockRoom(); break;
	case 10: room = new CaveRoom(); break;
	case 11: room = new RegionDecoBridgeRoom(); break;
	case 12: room = new CavesFissureRoom(); break;
	case 13: room = new CirclePitRoom(); break;
	case 14: room = new CircleWallRoom(); break;
	case 15: room = new HallwayRoom(); break;
	case 16: room = new LibraryHallRoom(); break;
	case 17: room = new LibraryRingRoom(); break;
	case 18: room = new StatuesRoom(); break;
	case 19: room = new SegmentedLibraryRoom(); break;
	case 20: room = new RuinsRoom(); break;
	case 21: room = new RegionDecoPatchRoom(); break;
	case 22: room = new ChasmRoom(); break;
	case 23: room = new SkullsRoom(); break;
	case 24: room = new RitualRoom(); break;
	case 25: room = new PlantsRoom(); break;
	case 26: room = new AquariumRoom(); break;
	case 27: room = new PlatformRoom(); break;
	case 28: room = new BurnedRoom(); break;
	case 29: room = new FissureRoom(); break;
	case 30: room = new GrassyGraveRoom(); break;
	case 31: room = new StripedRoom(); break;
	case 32: room = new StudyRoom(); break;
	case 33: room = new SuspiciousChestRoom(); break;
	case 34: room = new MinefieldRoom(); break;
	default:
		break;
	}
	if (room == nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"StandardRoom::createRoom() selected unknown room index %d "
			"(depth %d, class %s)", index, depth, javaName);
	}
	if (std::strcmp(room->javaClassName(), javaName) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"StandardRoom::createRoom(): entry %s built %s", javaName,
			room->javaClassName());
	}
	return room;
}

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

