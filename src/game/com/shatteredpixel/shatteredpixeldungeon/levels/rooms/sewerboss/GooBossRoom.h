// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.GooBossRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   sewerboss/GooBossRoom.java (125 lines)
//
// WHAT THIS IS: the abstract base of the four Goo boss arenas. It forces the
// LARGE size category (a single sizeCat draw, exactly Java's virtual instance
// initialiser), refuses to merge with other rooms, and picks one of the four
// concrete arenas for SewerBossLevel.
//
// GUARDED (unported dependency, no silent skip)
//   * GooNest (:70-125) and setupGooNest (:62-68): GooNest is a nested
//   CustomTilemap whose only purpose is drawing the nest texture. CustomTilemap
//   and the noosa Tilemap/Image layer are unported, so the class is not
//   invented here and setupGooNest stays a documented no-op.
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace sewerboss {

class GooBossRoom : public standard::StandardRoom {
public:
	GooBossRoom();
	~GooBossRoom() override = default;

	// Java: @Override public float[] sizeCatProbs() (:39-42) -- always LARGE.
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean canMerge(Level l, Room other, Point p,
	//                                          int mergeTerrain) (:44-47)
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	// Java: public static GooBossRoom randomGooRoom() (:49-60). Returns an
	// owned room: the caller (initRooms / a test) is the owner, like Java's
	// returned reference.
	static spd::Ref<GooBossRoom> randomGooRoom();

protected:
	// Java: protected void setupGooNest(Level level) (:62-68). No-op while
	// CustomTilemap is unported (see the header note).
	void setupGooNest(Level& level);
};

}  // namespace sewerboss
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
