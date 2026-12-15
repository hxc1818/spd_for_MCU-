// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.
// VaultLasersRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultLasersRoom.java (93 lines)
//
// WHAT THIS IS: an 11x11 vault room with a 2-tile floor margin. Along every
// open column/row edge a VaultLaser is placed on a pedestal and aimed across
// the room.
//
// UNPORTED: VaultLaser (Wave 33A). The terrain half of each laser site IS
// ported -- the Random.Int(2) pedestal choice paints the same cell Java does --
// and the cooldown draws are kept (and discarded) so the RNG stream stays
// aligned with Java. The laser object, its laserDirs/pos and cooldowns cannot
// be set without the Wave 33A header.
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

class VaultLasersRoom : public VaultRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultLasersRoom";

	// Java: @Override public void paint(Level level) (:35-86)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:89-91)
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;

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
