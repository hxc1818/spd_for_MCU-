// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultMultipleEnemyTreasureRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/treasure/VaultMultipleEnemyTreasureRoom.java (121 lines)
//
// WHAT THIS IS: an 11x11 vault room with a cross-shaped EMPTY_SP arena, three
// VaultGhoul guards (no token drop), and a pedestal at the far end holding a
// tier-3 chest and a consumable.
//
// PORTED
//   * the arena layout (:40-52, :75-77): the wall fill, the 9x3 and 3x5 (or
//     3x9 and 5x3) EMPTY_SP strips from GameMath.gate;
//   * the treasure pedestal cell computation (:65-71, :90-96) and
//     Painter.set(treasurePos, PEDESTAL) (:100).
//
// UNPORTED DEPENDENCIES:
//   * the three VaultGhoul instances and their maxLvl = 0 / pos setup
//     (:54-72, :79-97) -- VaultGhoul is a Wave 33A registry stub.
//   * the treasure drops (:102-111): VaultLevel.createEquipment(3)/
//     createConsumabe(3) and level.drop(...) (Level::drop is a loud stub).
// Java's canConnect(Point) override cannot be represented: Room::canConnect is
// non-virtual in the C++ base.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultTreasureRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {
namespace vault {
namespace treasure {

class VaultMultipleEnemyTreasureRoom : public VaultTreasureRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultMultipleEnemyTreasureRoom";

	VaultMultipleEnemyTreasureRoom() = default;
	~VaultMultipleEnemyTreasureRoom() override = default;

	// Java: @Override public void paint(Level level) (:38-113)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace treasure
}  // namespace vault
}  // namespace quest
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
