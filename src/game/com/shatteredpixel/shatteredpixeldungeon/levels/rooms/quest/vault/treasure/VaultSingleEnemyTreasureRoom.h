// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultSingleEnemyTreasureRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/treasure/VaultSingleEnemyTreasureRoom.java (90 lines)
//
// WHAT THIS IS: an 11x11 vault room painted as a 3-margin ellipse, with the
// entrance corridor drawn inward. One tier-2 enemy guards the centre and the
// treasure pedestal is offset away from the entrance.
//
// PORTED
//   * the terrain layout (:40-44): wall fill, the 3-margin ellipse and the
//     entrance draw;
//   * the treasure-position bookkeeping (:50-63) and the neighbour search
//     (:68-71), including its Random.Int draw and the wall/enemy exclusion,
//     so the RNG stream matches Java even though the drops are guarded;
//   * the final entrance().set(REGULAR) (:76);
//   * canPlaceGrass() = false (:80-83).
//
// UNPORTED DEPENDENCIES:
//   * the enemy spawn (:46-48): Random.oneOf(VaultLevel.T2Mobs) and
//     Reflection.newInstance -- the vault mobs are Wave 33A registry stubs.
//     The Random.oneOf draw is NOT taken (there is no class table to pick
//     from); the enemy cell is still tracked for the neighbour search.
//   * the treasure drops (:65-74): VaultLevel.createEquipment(2)/
//     createConsumabe(2) and level.drop(...) (Level::drop is a loud stub).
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

class VaultSingleEnemyTreasureRoom : public VaultTreasureRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultSingleEnemyTreasureRoom";

	VaultSingleEnemyTreasureRoom() = default;
	~VaultSingleEnemyTreasureRoom() override = default;

	// Java: @Override public void paint(Level level) (:38-78)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceGrass(Point p) (:80-83)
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
