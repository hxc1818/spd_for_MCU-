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
// PORTED: the whole terrain layout, the centre Carpet (with its two pedestal
// overrides), the VaultTokenDoor mob and the nested TokenDoorFloor visual.
//
// UNPORTED (TODO at each site in the .cpp): the VaultMirror NPC (its
// createReward() reaches loud stubs), the VaultLevel equipment/consumable
// drops (Level::drop is a loud stub and there is no VaultLevel downcast seam)
// and the wandering enemy (VaultLevel::returnMob needs that same downcast).
// Java's canConnect(Point)/canConnect(Room) overrides cannot be represented:
// Room::canConnect is non-virtual in the C++ base.
//
// TokenDoorFloor's `texture` is Assets.Environment.CITY_QUEST, which is
// unported: it stays null, so CustomTilemap::create() refuses loudly when
// reached (the WeakFloorRoom::HiddenWell policy).
#pragma once

#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultLongRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"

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

	// Java: public static class TokenDoorFloor extends CustomTilemap
	// (:210-242) -- "basically just here so the floor looks like sp tiles".
	class TokenDoorFloor : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:212-215).
		TokenDoorFloor();
		~TokenDoorFloor() override = default;

		// Java: @Override public Tilemap create() (:217-224)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		const char* javaClassName() const override;

	protected:
		// Java: @Override protected boolean updateCell(int cell, int[] data)
		// (:226-235)
		bool updateCell(int cell, std::vector<int>& data) override;
		// Java: @Override protected void updateAll(int[] data) (:237-240)
		void updateAll(std::vector<int>& data) override;
	};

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
