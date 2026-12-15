// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.BurnedRoom
// (SPN v4.0.3). See BurnedRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/BurnedRoom.h"

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

using spd::game::com::watabou::utils::Point;

using painters::Painter;

namespace {

// Java indexes level.map unchecked (ArrayIndexOutOfBoundsException there);
// a std::vector index would be undefined behaviour, so reproduce the throw.
int32_t mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "BurnedRoom: map index %d (length %d)", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

[[noreturn]] void unportedPatch(const char* method) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s needs the unported PatchRoom base class (patch generation, "
		"PathFinder validation, edge cleanup); PatchRoom.java is not ported at "
		"this commit", method);
}

}  // namespace

// Java: { setSizeCat(); } reached through the virtual sizeCatProbs() override;
// see the header.
BurnedRoom::BurnedRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{4, 1, 0}; }
// (:35-38)
std::array<float, 3> BurnedRoom::sizeCatProbs() const {
	return {4.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain) (:40-44)
bool BurnedRoom::canMerge(Level& l, Room& other, const Point& p,
                          int mergeTerrain) {
	(void)other;
	(void)mergeTerrain;
	const int cell = l.pointToCell(pointInside(p, 1));
	return mapAt(l, cell) == Terrain::EMPTY;
}

// Java: @Override protected float fill() (:46-51)
// past 8x8 each point of width/height decreases fill by 3%, e.g. a 14x14 burned
// room has a fill of 54%.
float BurnedRoom::fill() {
	return spd::Math::min(1.0f, 1.48f - (width() + height()) * 0.03f);
}

// Java: @Override protected int clustering() (:53-56)
int BurnedRoom::clustering() {
	return 2;
}

// Java: @Override protected boolean ensurePath() (:58-61)
bool BurnedRoom::ensurePath() {
	return false;
}

// Java: @Override protected boolean cleanEdges() (:63-66)
bool BurnedRoom::cleanEdges() {
	return false;
}

// Java: @Override public boolean canPlaceWater(Point p) (:120-123)
bool BurnedRoom::canPlaceWater(const Point& p) const {
	if (!inside(p)) return true;
	unportedPatch("BurnedRoom::canPlaceWater()");
}

// Java: @Override public boolean canPlaceGrass(Point p) (:125-128)
bool BurnedRoom::canPlaceGrass(const Point& p) const {
	if (!inside(p)) return true;
	unportedPatch("BurnedRoom::canPlaceGrass()");
}

// Java: @Override public boolean canPlaceTrap(Point p) (:130-133)
bool BurnedRoom::canPlaceTrap(const Point& p) const {
	if (!inside(p)) return true;
	unportedPatch("BurnedRoom::canPlaceTrap()");
}

// Java's PatchRoom.setupPatch(Level) (:40-92) -- loud fallback, see the header.
void BurnedRoom::setupPatch(Level& level) {
	(void)level;
	unportedPatch("BurnedRoom::setupPatch()");
}

// Java's PatchRoom.xyToPatchCoords(int, int) (:136-138)
int BurnedRoom::xyToPatchCoords(int x, int y) const {
	return (x - left - 1) + ((y - top - 1) * (width() - 2));
}

// Java: @Override public void paint(Level level) (:68-118)
void BurnedRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"BurnedRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	setupPatch(level);

	// Java then walks the patch and writes EMPTY/EMBERS/TRAP/SECRET_TRAP/
	// INACTIVE_TRAP, calling TrapMechanism.revealHiddenTrapChance() and
	// Level.setTrap(new BurningTrap()). Both are unported in this build, and
	// the patch array does not exist without PatchRoom, so the loop cannot be
	// expressed; setupPatch() above refuses loudly first.
}

const char* BurnedRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredBurnedRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"BurnedRoom",
	BurnedRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
