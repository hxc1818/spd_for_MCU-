// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultEntranceRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultEntranceRoom.java (190 lines)
//
// WHAT THIS IS: the 11x11 entrance room of the vault: a carpeted cross with
// four corner pillars, region decoration at the inner corners, a beacon
// pedestal placed at the candidate point farthest from every door, and the
// BRANCH_ENTRANCE transition at the centre.
//
// UNPORTED: the two Carpet visuals and the nested QuestEntranceInternal
// CustomTilemap (Assets/Texture are unported), AmbitiousImpRoom.WallBanners,
// the Torch/VaultBeacon item drops (VaultBeacon and Level::drop are unported),
// and the canConnect(Point) override (Room::canConnect is non-virtual in the
// frozen C++ base). The Random.Int(3) drop choice is still drawn for RNG
// parity.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {
namespace vault {

class VaultEntranceRoom : public VaultRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultEntranceRoom";

	// Java: @Override public void paint(Level level) (:47-148)
	void paint(Level& level) override;

	// Java: @Override public boolean isEntrance() { return true; } (:151-153)
	bool isEntrance() const override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace vault
}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
