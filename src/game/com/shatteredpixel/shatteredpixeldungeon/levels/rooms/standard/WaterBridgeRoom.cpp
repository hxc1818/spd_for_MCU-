// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.WaterBridgeRoom
// (SPN v4.0.3). See WaterBridgeRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/WaterBridgeRoom.h"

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

// Java: protected int maxBridgeWidth(int roomDimension)
//   { return roomDimension >= 8 ? 3 : 2; } (:29-31)
int WaterBridgeRoom::maxBridgeWidth(int roomDimension) {
	return roomDimension >= 8 ? 3 : 2;
}

// Java: protected int spaceTile() { return Terrain.WATER; } (:33-35)
int WaterBridgeRoom::spaceTile() {
	return Terrain::WATER;
}

// Java: @Override public boolean canPlaceWater(Point p) { return false; }
// (:37-40)
bool WaterBridgeRoom::canPlaceWater(const Point& p) const {
	(void)p;
	return false;
}

const char* WaterBridgeRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredWaterBridgeRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"WaterBridgeRoom",
	WaterBridgeRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
