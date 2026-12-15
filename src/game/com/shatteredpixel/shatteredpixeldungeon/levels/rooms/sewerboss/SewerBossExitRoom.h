// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.
// SewerBossExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   sewerboss/SewerBossExitRoom.java (137 lines)
//
// WHAT THIS IS: the Goo boss floor's exit room. It is a regular ExitRoom with
// an 8x8 minimum: a walled, emptied rectangle whose centre gets a small
// walled alcove, a spiky landing row and the LOCKED_EXIT tile, with a
// REGULAR_EXIT transition widened by one cell on the left/right and raised by
// one on top.
//
// GUARDED (unported dependency, no silent skip)
//   * SewerExit / SewerExitOverhang (:79-137) extend CustomTilemap and only
//   draw the exit texture (noosa Tilemap/Image + Assets). CustomTilemap is not
//   ported, so neither nested class is invented here; the map painting and the
//   transition -- the game state -- are ported in full.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ExitRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace sewerboss {

class SewerBossExitRoom : public standard::exit::ExitRoom {
public:
	SewerBossExitRoom() = default;
	~SewerBossExitRoom() override = default;

	// Java: @Override public int minWidth() (:39-42) / minHeight() (:44-47)
	int minWidth() const override;
	int minHeight() const override;

	// Java: public void paint(Level level) (:49-77)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace sewerboss
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
