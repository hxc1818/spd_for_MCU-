// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.ChasmBridgeRoom
// (SPN v4.0.3). See ChasmBridgeRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/ChasmBridgeRoom.h"

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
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

namespace {

// Java indexes level.map unchecked (ArrayIndexOutOfBoundsException there);
// a std::vector index would be undefined behaviour, so reproduce the throw.
int32_t mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "ChasmBridgeRoom: map index %d (length %d)", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: StandardBridgeRoom overrides these with Math.max(5, super.X).
int ChasmBridgeRoom::minWidth() const {
	return spd::Math::max(5, StandardRoom::minWidth());
}

int ChasmBridgeRoom::minHeight() const {
	return spd::Math::max(5, StandardRoom::minHeight());
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain)
// (StandardBridgeRoom :48-52)
bool ChasmBridgeRoom::canMerge(Level& l, Room& other, const Point& p,
                               int mergeTerrain) {
	(void)other;
	(void)mergeTerrain;
	const int cell = l.pointToCell(pointInside(p, 1));
	return mapAt(l, cell) != spaceTile();
}

// Java: @Override public boolean canPlaceItem(Point p, Level l)
// (StandardBridgeRoom :54-57). spaceRect is only assigned by the unported
// paint(), so it is null here and Java's extra test is a no-op.
bool ChasmBridgeRoom::canPlaceItem(const Point& p, Level& l) const {
	return StandardRoom::canPlaceItem(p, l);
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (StandardBridgeRoom :59-62).
bool ChasmBridgeRoom::canPlaceCharacter(const Point& p, Level& l) const {
	return StandardRoom::canPlaceCharacter(p, l);
}

// Java: @Override public void paint(Level level) -- StandardBridgeRoom's
// bridge layout needs the unported base class (and would draw Random values in
// a fixed order); refuse loudly instead of inventing one.
void ChasmBridgeRoom::paint(Level& level) {
	(void)level;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"ChasmBridgeRoom::paint() needs the unported StandardBridgeRoom base "
		"class; StandardBridgeRoom.java is not ported at this commit");
}

// Java: protected int maxBridgeWidth(int roomDimension) (:28-30)
int ChasmBridgeRoom::maxBridgeWidth(int roomDimension) {
	return roomDimension >= 7 ? 2 : 1;
}

// Java: protected int spaceTile() (:32-34)
int ChasmBridgeRoom::spaceTile() {
	return Terrain::CHASM;
}

// Java: protected int bridgeTile() (StandardBridgeRoom :180-183) -- defaults
// to special terrain.
int ChasmBridgeRoom::bridgeTile() {
	return Terrain::EMPTY_SP;
}

const char* ChasmBridgeRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredChasmBridgeRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"ChasmBridgeRoom",
	ChasmBridgeRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
