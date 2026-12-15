// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultTokensRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultTokensRoom.java (242 lines)
//
// WHAT THIS IS: the guaranteed token room of the vault. Its paint carves two
// long halves (depending on wide()) around a central diamond, places the
// locked token door, the mirror NPC and the wandering enemy, and hangs a
// Carpet + TokenDoorFloor visual over the centre.
//
// UNPORTED: the Carpet and TokenDoorFloor visuals (noosa Assets/Texture), the
// VaultTokenDoor / VaultMirror mobs (Wave 33A), Dungeon.hero, and the
// VaultLevel equipment/enemy block. The whole terrain layout is ported. Java's
// canConnect(Point)/canConnect(Room) overrides cannot be represented:
// Room::canConnect is non-virtual in the C++ base.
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

class VaultTokensRoom : public VaultLongRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultTokensRoom";

	// Java: @Override public void paint(Level level) (:46-163)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceItem(Point p, Level l)
	// (:199-201)
	bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                  Level& l) const override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:204-207): no random placement in the inner area.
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
