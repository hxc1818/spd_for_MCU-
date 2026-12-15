// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.MineSecretRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/MineSecretRoom.java (60 lines)
//
// WHAT THIS IS: the hidden room of the Blacksmith's mining branch. It is a
// SecretRoom capped at 7x7 whose interior is crystal, empty floor, high grass
// or (Gnoll quest) a DarkGold chest, followed by scattered WALL_DECO tiles.
//
// PORTED:
//   * maxWidth()/maxHeight() 7;
//   * paint()'s HIDDEN entrance, the four quest-type interior fills, the
//     WALL_DECO scatter loop (including Java's two separate random(1) draws --
//     one to test the cell, one to place the decoration), and the Gnoll
//     branch's early return.
//
// GUARDED:
//   * Blacksmith.Quest.Type() goes through the MineQuest seam
//     (MineEntrance.h).
//   * The Gnoll branch's `level.drop(new DarkGold()..., cell).type =
//     Heap.Type.CHEST` reaches Level::drop, a loud stub in this build
//     (Item/Heap are unported there), so it refuses after the exact
//     NormalIntRange(4,5) draw.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {

class MineSecretRoom : public secret::SecretRoom {
public:
	MineSecretRoom() = default;
	~MineSecretRoom() override = default;

	// Java: @Override public int maxWidth() (:35-38) / maxHeight() (:40-43)
	int maxWidth() const override;
	int maxHeight() const override;

	// Java: @Override public void paint(Level level) (:41-72)
	void paint(Level& level) override;

	const char* javaClassName() const override;
};

}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
