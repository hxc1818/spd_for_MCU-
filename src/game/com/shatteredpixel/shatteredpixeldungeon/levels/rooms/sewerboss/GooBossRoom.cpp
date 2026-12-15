// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.GooBossRoom
// (SPN v4.0.3). See GooBossRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/GooBossRoom.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/DiamondGooRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/ThickPillarsGooRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/ThinPillarsGooRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/sewerboss/WalledGooRoom.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace sewerboss {

using spd::game::com::watabou::utils::Random;

// Java: the implicit constructor runs StandardRoom's `{ setSizeCat(); }`
// initialiser, which dispatches VIRTUALLY to this class's sizeCatProbs().
// A C++ base constructor cannot, so StandardRoom(DeferSizeCat) draws nothing
// and the one draw happens here, with the {0,1,0} table -- same RNG count as
// Java (see StandardRoom.h).
GooBossRoom::GooBossRoom() : StandardRoom(DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() (:39-42)
std::array<float, 3> GooBossRoom::sizeCatProbs() const {
	return {0.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain) (:44-47)
bool GooBossRoom::canMerge(Level& l, Room& other,
                           const spd::game::com::watabou::utils::Point& p,
                           int mergeTerrain) {
	(void)l;
	(void)other;
	(void)p;
	(void)mergeTerrain;
	return false;
}

// Java: public static GooBossRoom randomGooRoom() (:49-60)
spd::Ref<GooBossRoom> GooBossRoom::randomGooRoom() {
	switch (Random::Int(4)) {
	case 1:
		return spd::makeRef<WalledGooRoom>();
	case 2:
		return spd::makeRef<ThinPillarsGooRoom>();
	case 3:
		return spd::makeRef<ThickPillarsGooRoom>();
	case 0:
	default:
		// Java shares this body with `default`.
		return spd::makeRef<DiamondGooRoom>();
	}
}

// Java: protected void setupGooNest(Level level) (:62-68)
void GooBossRoom::setupGooNest(Level& level) {
	// unported: GooNest extends CustomTilemap and needs the noosa Tilemap/Image
	// layer plus Assets.Environment.SEWER_BOSS. There is no representable
	// custom-tile object in the port, so nothing is added to level.customTiles.
	(void)level;
}

// Java's nested `public static class GooNest extends CustomTilemap` (:70-125)
// is not ported: CustomTilemap itself does not exist in the C++ tree, and the
// class is pure visuals (create() only builds a Tilemap, image() returns null).

}  // namespace sewerboss
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
