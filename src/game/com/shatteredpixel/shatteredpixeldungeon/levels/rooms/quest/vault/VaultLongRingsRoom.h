// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.
// VaultLongRingsRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultLongRingsRoom.java (91 lines)
//
// WHAT THIS IS: the long vault room with an inner wall ring and one open
// crossing band, a prize item at the centre and two wandering enemies.
//
// UNPORTED: the two-enemy loop calls VaultLevel/Level::createMob and the
// Wave 33A mob family; it is skipped (its randomWander() helper is still
// ported below for the wave that enables it). Java's canConnect(Room)
// override cannot be represented: Room::canConnect(Room&) is non-virtual in
// the C++ base, and the brief forbids overriding a non-virtual base method.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultLongRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace quest {
namespace vault {

class VaultLongRingsRoom : public VaultLongRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultLongRingsRoom";

	// Java: @Override public void paint(Level level) (:36-73)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

private:
	// Java: private int randomWander(Level level, int previous) (:75-83)
	int randomWander(Level& level, int previous);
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
