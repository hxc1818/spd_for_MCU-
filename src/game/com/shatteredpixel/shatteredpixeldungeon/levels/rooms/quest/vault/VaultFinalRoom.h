// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault.VaultFinalRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   quest/vault/VaultFinalRoom.java (683 lines)
//
// WHAT THIS IS: the vault's 21x21 exit room. It paints an elliptical arena, an
// entry corridor and a treasure strip with seven pedestals, places the imp
// statue and the imp's reward options, remembers the two magic doors, and
// tracks the hero's approach to spawn the elemental boss and lock the doors.
//
// REPRESENTATION DECISIONS
//   * Java's `public Point entryDoor/lockedDoor` are nullable. Point has no
//     null in C++, so std::optional<Point> carries Java's null; storeInBundle
//     and processHeroStep throw the NullPointerException Java would hit when
//     they are empty.
//   * Java's local `Door entrance = entrance()` collides with the method in
//     C++ (the local name would hide it inside its own initialiser), so the
//     local is `entranceDoor`.
//
// UNPORTED: the Carpet / MarkerTiles / FinalRoomDoor / FinalRoomDoorOverhang /
// VaultTreasure custom visuals (Assets, noosa, DungeonTileSheet), the item
// drops (Level::drop is a loud stub; Imp.Quest and the Imp NPC are unported),
// the elemental-boss spawn and door locking (VaultBossElemental is a Wave 33A
// stub, GameScene.updateMap does not exist in the headless port), and the
// render-thread preparation warning (ShatteredPixelDungeon/ImpSprite/Sample).
// Java's canConnect(Point)/canConnect(Room) overrides cannot be represented:
// Room::canConnect is non-virtual in the C++ base.
#pragma once

#include <optional>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace hero {
class Hero;
}  // namespace hero
}  // namespace actors

namespace levels {
namespace rooms {
namespace quest {
namespace vault {

class VaultFinalRoom : public special::SpecialRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.quest.vault."
		"VaultFinalRoom";

	VaultFinalRoom() = default;
	~VaultFinalRoom() override = default;

	// Java: @Override public int minWidth()/maxWidth()/minHeight()/maxHeight()
	// (:68-86) -- always 21x21.
	int minWidth() const override;
	int maxWidth() const override;
	int minHeight() const override;
	int maxHeight() const override;

	// Java: @Override public boolean isExit() { return true; } (:88-91)
	bool isExit() const override;

	// Java: @Override public boolean canPlaceGrass/Water/Item (:124-137)
	bool canPlaceGrass(const spd::game::com::watabou::utils::Point& p) const override;
	bool canPlaceWater(const spd::game::com::watabou::utils::Point& p) const override;
	bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                  Level& l) const override;

	// Java: public Point entryDoor; public Point lockedDoor; (:139-140)
	std::optional<spd::game::com::watabou::utils::Point> entryDoor;
	std::optional<spd::game::com::watabou::utils::Point> lockedDoor;

	// Java: @Override public void paint(Level level) (:142-261)
	void paint(Level& level) override;

	// Java: public void processHeroStep(Hero hero) (:266-363). PARTIAL: the
	// distance/warn-state chain is ported; the boss branch is documented in
	// the .cpp.
	void processHeroStep(actors::hero::Hero& hero);

	// Java: public boolean elementalWasSummoned() (:365-367)
	bool elementalWasSummoned() const;

	// Java: public void unlock() (:369-381). PARTIAL: the door terrain and the
	// ring identification are ported; GameScene.updateMap is unported.
	void unlock();

	// Java: @Override public void storeInBundle(Bundle) (:390-402)
	void storeInBundle(spd::Bundle& bundle) const override;
	// Java: @Override public void restoreFromBundle(Bundle) (:404-418)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Registry identity.
	const char* javaClassName() const override;

private:
	// Java: private int warnState = 0; private boolean lockTriggered = false;
	// (:263-264)
	int warnState = 0;
	bool lockTriggered = false;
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
