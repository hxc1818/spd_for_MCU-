// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultManyScansRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/treasure/VaultManyScansRoom.java (87 lines)
//
// WHAT THIS IS: an 11x11 vault room whose inner area is EMPTY_SP, with eight
// scanning sentries at the corners/edge midpoints (all but the centre), each
// aimed at the room centre. A pedestal in the centre holds the final treasure.
//
// PORTED
//   * the terrain layout (:43-44, :75): the wall fill, the 1-margin EMPTY_SP
//     fill and the centre PEDESTAL;
//   * the eight corner cell table (:46-57) and the entrance distance filter
//     (:62-63, trueDistance >= 2), which is pure geometry.
//
// UNPORTED DEPENDENCIES:
//   * VaultSentry (Wave 33A; registry stub) and its scanLength/scanWidth/
//     scanDirs setup (:64-72). The distance filter is still evaluated so the
//     terrain stream and the loop structure match Java.
//   * the treasure drops (:76-81): VaultLevel.createEquipment(3)/
//     createConsumabe(3), DwarfToken and level.drop(...) (Level::drop is a
//     loud stub). The trailing
//     level.addItemToSpawn(new PotionOfInvisibility()) IS ported.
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

class VaultManyScansRoom : public VaultTreasureRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultManyScansRoom";

	VaultManyScansRoom() = default;
	~VaultManyScansRoom() override = default;

	// Java: @Override public void paint(Level level) (:41-85)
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
