// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultCrossRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultCrossRoom.java (68 lines)
//
// WHAT THIS IS: an 11x11 vault room painted as a cross of floor with a
// pedestal at the centre, guarded by a VaultSentry (Wave 33A, unported here).
//
// UNPORTED: the VaultSentry mob (construction, scan fields and level.mobs
// insertion) is a Wave 33A class; its registry entry at this commit is the
// generated unportedClass() stub, so paint skips it with a comment. The
// Java canConnect(Point) override cannot be represented: Room::canConnect is
// non-virtual in the frozen C++ base (see VaultRoom.h), and the brief forbids
// overriding a non-virtual base method.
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

class VaultCrossRoom : public VaultRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultCrossRoom";

	// Java: @Override public void paint(Level level) (:33-61)
	void paint(Level& level) override;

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
