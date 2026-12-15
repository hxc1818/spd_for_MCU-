// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.ChasmBridgeRoom
// (SPN v4.0.3). See ChasmBridgeRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/ChasmBridgeRoom.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

// Java: protected int maxBridgeWidth(int roomDimension) (:28-30)
int ChasmBridgeRoom::maxBridgeWidth(int roomDimension) {
	return roomDimension >= 7 ? 2 : 1;
}

// Java: protected int spaceTile() (:32-34)
int ChasmBridgeRoom::spaceTile() {
	return Terrain::CHASM;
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
