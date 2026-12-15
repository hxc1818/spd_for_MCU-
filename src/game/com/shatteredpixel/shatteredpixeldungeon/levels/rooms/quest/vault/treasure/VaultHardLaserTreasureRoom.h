// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultHardLaserTreasureRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/treasure/VaultHardLaserTreasureRoom.java (172 lines)
//
// WHAT THIS IS: an 11x11 vault room with a 9x5 (or 5x9) firing corridor. One
// wall of the corridor is lined with laser sentries that fire across it; a
// mirrored row on the far side is visual only (cooldown MAX_VALUE, zero
// shots). The strip at the end holds the tier-3 treasure.
//
// PORTED
//   * the complete corridor geometry (:48-152): GameMath.gate placement, the
//     9x5/5x9 EMPTY_SP fill, the itemPlace Rect on the far side, and every
//     pedestal cell (Painter.set(level, sentry.pos, PEDESTAL)) in Java's loop
//     order;
//   * the itemPlace fill (:154).
//
// UNPORTED DEPENDENCIES:
//   * VaultLaser (Wave 33A; registry stub): the sentry objects and their
//     laserDirs/curCooldown/afterShotCooldown/shotsAfterCooldown/giveWarning
//     fields (:54-73 etc.). The pedestals they stand on ARE painted.
//   * the treasure drops (:155-168): VaultLevel.createEquipment(3)/
//     createConsumabe(3), DwarfToken and level.drop(...) (Level::drop is a
//     loud stub). The trailing level.addItemToSpawn(new StoneOfBlink()) IS
//     ported.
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

class VaultHardLaserTreasureRoom : public VaultTreasureRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultHardLaserTreasureRoom";

	VaultHardLaserTreasureRoom() = default;
	~VaultHardLaserTreasureRoom() override = default;

	// Java: @Override public void paint(Level level) (:39-171)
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
