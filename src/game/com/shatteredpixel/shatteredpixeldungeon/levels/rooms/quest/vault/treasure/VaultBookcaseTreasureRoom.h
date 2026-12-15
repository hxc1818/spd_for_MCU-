// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultBookcaseTreasureRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/treasure/VaultBookcaseTreasureRoom.java (100 lines)
//
// WHAT THIS IS: an 11x11 vault treasure room that lines one wall with a 9x5
// bookshelf block, cuts two 3x3 EMPTY_SP pockets, and puts two pedestals in
// them for the prize items. The shelf is gated to stay next to the entrance.
//
// PORTED
//   * the whole terrain layout (:40-75): wall fill, the vertical/horizontal
//     bookcase placement with GameMath.gate, the two EMPTY_SP pockets and the
//     two PEDESTAL cells (including which entrance side gets which item cell);
//   * the entrance door being turned REGULAR and drawInside() (:42-43, :96).
//
// UNPORTED DEPENDENCIES: the item drops (:77-94) --
//   * level.findPrizeItem() (Level's prize search is a loud stub),
//   * ((VaultLevel)level).createEquipment(2) and findT3SolveItem()/
//     createConsumabe(2) (VaultLevel's loot tables need Generator categories,
//     the Wand/Ring families and the whole item hierarchy),
//   * level.drop(...) (Level::drop is a loud stub) for the equipment chest,
//     the solve item, and the DwarfToken.
// The block is skipped with a diagnostic after the two pedestals are painted;
// it draws no RNG in Java, so the terrain stream is unaffected. The trailing
// level.addItemToSpawn(new PotionOfLiquidFlame()) IS ported.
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

class VaultBookcaseTreasureRoom : public VaultTreasureRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultBookcaseTreasureRoom";

	VaultBookcaseTreasureRoom() = default;
	~VaultBookcaseTreasureRoom() override = default;

	// Java: @Override public void paint(Level level) (:38-98)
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
