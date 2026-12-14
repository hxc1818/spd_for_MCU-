// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StandardRoom
// (SPN v4.0.3). See StandardRoom.h for the enum-with-data representation and
// the constructor-order caveat.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

#include <cstdint>
#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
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
StandardRoom* StandardRoom::createRoom() {
	unportedMethod(
		"StandardRoom::createRoom",
		"the full concrete standard room table (only EmptyRoom, "
		"CircleWallRoom, SkullsRoom and CirclePitRoom are ported so far), "
		"Dungeon.depth-dependent selection and Reflection");
}

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

