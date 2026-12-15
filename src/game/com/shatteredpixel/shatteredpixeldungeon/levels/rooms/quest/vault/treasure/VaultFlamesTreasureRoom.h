// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultFlamesTreasureRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/treasure/VaultFlamesTreasureRoom.java (116 lines)
//
// WHAT THIS IS: an 11x11 vault room painted as an ellipse of floor dotted with
// flame jets. Three pedestals are chosen next to the entrance side (the
// treasurePositions array deliberately repeats cells 0/1 at the end), the
// middle one holds the equipment chest, and the room is opened inward.
//
// PORTED
//   * the terrain layout (:39-67): wall fill, 2-margin ellipse, the six-cell
//     position table, the entrance-side treasureIdx choice, and the three
//     PEDESTAL cells;
//   * the flame-trap sweep (:72-79): every EMPTY cell in the inner area is
//     visited in Java's x-then-y order;
//   * the entrance draw (:81-85) with its distance-based width choice, and the
//     final entrance().set(REGULAR) (:101);
//   * canPlaceGrass() = false (:105-108).
//
// UNPORTED DEPENDENCIES:
//   * VaultLevel.VaultFlameTrap.setupTrap() (:76) -- VaultFlameTraps and the
//     trap are registry stubs.
//   * the item drops (:69-70, :87-99): VaultLevel.createEquipment(2)/
//     findT3SolveItem()/createConsumabe(2), DwarfToken and level.drop(...)
//     (Level::drop is a loud stub). The trailing
//     level.addItemToSpawn(new PotionOfPurity()) IS ported.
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

class VaultFlamesTreasureRoom : public VaultTreasureRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultFlamesTreasureRoom";

	VaultFlamesTreasureRoom() = default;
	~VaultFlamesTreasureRoom() override = default;

	// Java: @Override public void paint(Level level) (:37-103)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceGrass(Point p) (:105-108)
	bool canPlaceGrass(
		const spd::game::com::watabou::utils::Point& p) const override;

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
