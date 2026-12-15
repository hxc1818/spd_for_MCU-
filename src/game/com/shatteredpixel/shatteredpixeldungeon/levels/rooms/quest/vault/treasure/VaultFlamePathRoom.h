// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultFlamePathRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/treasure/VaultFlamePathRoom.java (195 lines)
//
// WHAT THIS IS: an 11x11 vault room whose walls are lined with moving flame
// jets. Depending on which side the entrance is on, three sides are filled
// with flames travelling around the room, a small gap is cut, and a 5x1 or 1x5
// treasure strip is painted inside. fillGroup() lays one direction of jets:
// for each row/column it picks a random phase offset (unique per group) and
// then walks the line incrementing the delay.
//
// PORTED
//   * the whole terrain layout (:40-106): wall fill, the four side Rects, the
//     entrance-side branch, the three fillGroup() calls, the single EMPTY_SP
//     gap cell, and the treasure strip;
//   * fillGroup() (:135-188) completely, including the `do { ofs =
//     Random.Int(5); } while (priorOffsets.contains(ofs));` draws and the
//     per-cell `delay++`.
//
// UNPORTED DEPENDENCIES:
//   * VaultLevel.VaultFlameTrap.setupTrap() (:146 etc.) -- the VaultFlameTraps
//     blob and VaultLevel.VaultFlameTrap are registry stubs, and Trap/Blob/
//     Level::setTrap are not usable here. The call is skipped; the offset and
//     delay bookkeeping that feeds it is still computed, so the RNG stream
//     matches Java.
//   * the treasure drops (:108-125): VaultLevel.createEquipment(1)/
//     findT2SolveItem()/createConsumabe(1), DwarfToken and level.drop(...)
//     (Level::drop is a loud stub).
// Java's canConnect(Point) override cannot be represented: Room::canConnect is
// non-virtual in the C++ base.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/treasure/VaultTreasureRoom.h"
#include "game/com/watabou/utils/Rect.h"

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

class VaultFlamePathRoom : public VaultTreasureRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultFlamePathRoom";

	VaultFlamePathRoom() = default;
	~VaultFlamePathRoom() override = default;

	// Java: @Override public void paint(Level level) (:39-127)
	void paint(Level& level) override;

	// Java: public void fillGroup(Level level, Rect space, int dir)
	// (:135-188)
	void fillGroup(Level& level,
	               const spd::game::com::watabou::utils::Rect& space, int dir);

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
