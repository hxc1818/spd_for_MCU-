// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.treasure.
// VaultTreasureRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/treasure/VaultTreasureRoom.java (125 lines)
//
// WHAT THIS IS: the abstract base of the vault's prize rooms. It limits every
// room to a single connection, caches the entrance Door, persists it, forbids
// random items/characters, and owns the T1/T2/T3 rotation that VaultLevel uses
// to hand out seven treasure rooms.
//
// PORTED
//   * maxConnections() = 1 (:36-39);
//   * entrance() with its lazy cache (:41-52);
//   * storeInBundle()/restoreFromBundle() for the cached door (:54-70);
//   * canPlaceItem()/canPlaceCharacter() = false (:72-80);
//   * generateRoomList()/nextRoom() (:82-123), including the
//     Collections.shuffle draws and the round-robin merge of the three tiers.
//
// REPRESENTATION DECISIONS
//   * Java's `ArrayList<Class<? extends VaultTreasureRoom>>` becomes
//     std::vector<const char*> holding the dotted JVM names -- exactly the
//     registry keys -- because the port has no reflection (VaultRoom.cpp does
//     the same for its room table).
//   * Java's field `private Door entrance` cannot be called `entrance` in C++:
//     a data member may not share its name with the entrance() method, so it is
//     `entrance_` (VaultFinalRoom documents the same rename for its local).
//   * nextRoom() instantiates through spd::newInstance() and verifies the
//     returned object's javaClassName() before the downcast, standing in for
//     Java's Reflection.newInstance + generic cast.
//
// UNPORTED DEPENDENCIES: none in this class. The concrete rooms' paint()
// methods document their own (VaultSentry/VaultLaser/VaultGhoul, VaultLevel's
// loot generators, Level::drop).
#pragma once

#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/quest/vault/VaultRoom.h"
#include "game/com/watabou/utils/Point.h"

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

class VaultTreasureRoom : public vault::VaultRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"treasure.VaultTreasureRoom";

	VaultTreasureRoom() = default;
	~VaultTreasureRoom() override = default;

	// Java: @Override public int maxConnections(int direction) (:36-39)
	int maxConnections(int direction) const override;

	// Java: public Door entrance() (:41-52)
	spd::Ref<Door> entrance();

	// Java: @Override public void storeInBundle(Bundle bundle) (:54-62)
	void storeInBundle(spd::Bundle& bundle) const override;
	// Java: @Override public void restoreFromBundle(Bundle bundle) (:64-70)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override public boolean canPlaceItem(Point p, Level l) (:72-75)
	bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                  Level& l) const override;
	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:77-80)
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;

	// Java: public static void generateRoomList() (:97-119)
	static void generateRoomList();
	// Java: public static VaultTreasureRoom nextRoom() (:121-123)
	static VaultTreasureRoom* nextRoom();

	// Registry identity.
	const char* javaClassName() const override;

private:
	// Java: private Door entrance; (:41). Renamed entrance_ -- see the header
	// note.
	spd::Ref<Door> entrance_;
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
