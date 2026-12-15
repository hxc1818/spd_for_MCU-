// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultCircleScanTreasureRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/treasure/VaultCircleScanTreasureRoom.java (181 lines)
//
// WHAT THIS IS: an 11x11 vault room built around a central sentry pedestal.
// The room is painted as nested rings (walls, a 2-margin floor, then two
// one-tile corridors), the entrance is opened inward, the sentry's scan
// direction is chosen clockwise/counter-clockwise from which side the
// entrance is on, and a sealed treasure pocket is opened behind the sentry.
//
// PORTED
//   * the complete terrain layout (:40-116): the ring fills, the entrance
//     draw, the centre pedestal, the four entrance-side statues/walls and the
//     treasure Rect bookkeeping (including the `right--`/`top++` style edge
//     adjustments) and the final EMPTY_SP fill;
//   * canPlaceGrass() = false (:171-174);
//   * the clockwise flag selection, which is pure geometry.
//
// UNPORTED DEPENDENCIES:
//   * the VaultSentry (Wave 33A; registry stub) and its scanLength/scanWidth/
//     scanDirs setup and reversal (:118-150);
//   * the treasure drops (:152-168): ((VaultLevel)level).createEquipment(1),
//     findT2SolveItem()/createConsumabe(1), DwarfToken and level.drop(...)
//     (Level::drop is a loud stub).
// The clockwise flag is computed exactly but has no sentry to land in, so it
// is discarded with a diagnostic. Java's canConnect(Point) override cannot be
// represented: Room::canConnect is non-virtual in the C++ base.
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

class VaultCircleScanTreasureRoom : public VaultTreasureRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultCircleScanTreasureRoom";

	VaultCircleScanTreasureRoom() = default;
	~VaultCircleScanTreasureRoom() override = default;

	// Java: @Override public void paint(Level level) (:38-169)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceGrass(Point p) (:171-174)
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
