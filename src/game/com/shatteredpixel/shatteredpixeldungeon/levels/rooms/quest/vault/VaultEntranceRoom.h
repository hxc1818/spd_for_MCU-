// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultEntranceRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultEntranceRoom.java (190 lines)
//
// WHAT THIS IS: the 11x11 entrance room of the vault: a carpeted cross with
// four corner pillars, region decoration at the inner corners, a beacon
// pedestal placed at the candidate point farthest from every door, and the
// BRANCH_ENTRANCE transition at the centre.
//
// PORTED: the whole paint layout, both Carpet visuals (Carpet IS ported in
// this worktree), the nested QuestEntranceInternal CustomTilemap (registered
// on level.customTiles like Java), the AmbitiousImpRoom.WallBanners custom
// terrain, and the pedestal-candidate distance search.
//
// UNPORTED (TODO at each site in the .cpp): the Torch/VaultBeacon item drops
// (Level::drop is a loud stub) -- the Random.Int(3) choice is still drawn for
// RNG parity -- and the canConnect(Point) override (Room::canConnect is
// non-virtual in the frozen C++ base).
//
// The nested QuestEntranceInternal's `texture` is Assets.Environment.CITY_QUEST,
// which is unported: it stays null, so CustomTilemap::create() refuses loudly
// when reached (the WeakFloorRoom::HiddenWell policy).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace messages {
struct MessageClass;
}  // namespace messages

namespace levels {
namespace rooms {
namespace quest {
namespace vault {

class VaultEntranceRoom : public VaultRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultEntranceRoom";

	// Java: @Override public void paint(Level level) (:47-148)
	void paint(Level& level) override;

	// Java: @Override public boolean isEntrance() { return true; } (:151-153)
	bool isEntrance() const override;

	// Java: public static class QuestEntranceInternal extends CustomTilemap
	// (:160-190)
	class QuestEntranceInternal : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:162-166).
		QuestEntranceInternal();
		~QuestEntranceInternal() override = default;

		// Java: final int TEX_WIDTH = 256; (:168). An instance final field
		// with no per-object state; the port keeps it as a class constant.
		static constexpr int TEX_WIDTH = 256;

		// Java: @Override public Tilemap create() (:171-175)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		// Java: @Override public String name(int tileX, int tileY) (:180-183)
		const char* name(int x, int y) override;
		// Java: @Override public String desc(int tileX, int tileY) (:185-187)
		const char* desc(int x, int y) override;

		// Messages.get(this, ...) needs the runtime class; -fno-rtti has no
		// typeid, so the object names itself (the Buff.h/Trap.h idiom).
		const messages::MessageClass* messageClass() const;

		const char* javaClassName() const override;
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
