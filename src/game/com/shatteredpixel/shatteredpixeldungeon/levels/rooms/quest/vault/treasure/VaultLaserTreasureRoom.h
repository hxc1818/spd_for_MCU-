// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultLaserTreasureRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/treasure/VaultLaserTreasureRoom.java (167 lines)
//
// WHAT THIS IS: the tier-1 laser vault room. A 9x5 (or 5x9) firing corridor is
// cut into the 11x11 room, laser sentries line one wall and fire across, a
// mirrored visual-only row sits on the far wall, and the far strip holds the
// treasure. An entrance corridor is drawn inward before the strip is painted.
//
// PORTED
//   * the complete corridor geometry (:47-143): GameMath.gate placement, the
//     9x5/5x9 EMPTY fill, the itemPlace Rect, and every pedestal cell
//     (Painter.set(level, sentry.pos, PEDESTAL)) in Java's loop order;
//   * the entrance draw (:145) and the itemPlace fill (:147).
//
// UNPORTED DEPENDENCIES:
//   * VaultLaser (Wave 33A; registry stub): the sentry objects and their
//     laserDirs/curCooldown/afterShotCooldown/giveWarning fields. The
//     pedestals they stand on ARE painted.
//   * the treasure drops (:148-164): VaultLevel.createEquipment(1)/
//     findT2SolveItem()/createConsumabe(1), DwarfToken and level.drop(...)
//     (Level::drop is a loud stub).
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

class VaultLaserTreasureRoom : public VaultTreasureRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultLaserTreasureRoom";

	VaultLaserTreasureRoom() = default;
	~VaultLaserTreasureRoom() override = default;

	// Java: @Override public void paint(Level level) (:39-166)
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
