// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.SewerBossLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   SewerBossLevel.java (232 lines)
//
// WHAT THIS IS: the fifth-floor Goo boss level. It is a SewerLevel with the
// sewers palette, a FigureEight layout whose landmark is one of the four Goo
// arenas, a fixed 3 standard rooms, no traps, no roaming mobs, and a sealed
// entrance that opens when the boss dies (Goo calls seal()/unseal()).
//
// WHAT IS PORTED
//   * the constructor colours (:56-59);
//   * initRooms() (:80-100): SewerBossEntranceRoom + SewerBossExitRoom, three
//     normal-size standard rooms, a random GooBossRoom wired as the
//     FigureEightBuilder landmark;
//   * standardRooms() (:102-107) with Java's exact Random.chances draw;
//   * builder() (:109-116): FigureEightBuilder, loop shape, path and tunnel
//     lengths;
//   * painter() (:118-124): SewerPainter with the boss water/grass values, and
//     nTraps() == 0 (:126-128);
//   * randomRespawnCell() (:151-161);
//   * seal()/unseal() (:163-202) and restoreFromBundle() (:216-220).
//   * createItems() (:131-144): Java's push/pop of a separate generator (one
//     Long drawn from the current one) and the bones-remains drop (Bones::get,
//     the entrance-room position draw and Level::drop with REMAINS heaps).
//   * playLevelMusic() (:60-78): the boss track while sealed, and the Goo-alive
//     scan choosing between end() and the sewers playlist.
//
// GUARDED (unported dependency, no silent skip)
//   * seal()/unseal()'s GameScene.updateMap/ripple: visual only, skipped. The
//     Music callbacks ARE wired inline (no render thread in the port).
//     Statistics.qualifiedForBossChallengeBadge and the entrance
//     WATER/ENTRANCE tile change are applied.
//   * addVisuals() (:204-214): VFX (PrisonLevel.Torch) are unported and Level
//     has no visuals Group, so there is nothing to override.
//   * initRooms()'s `new RatKingRoom()` (:98): the secret room is unported, so
//     it is skipped after the Goo arena (it draws no RNG in its constructor).
//
// C++ SHADOWS (not overrides)
//   Level::addRespawner() is non-virtual in the frozen base, so it only binds
//   on a SewerBossLevel (or a subclass). seal()/unseal() ARE overrides:
//   Level declares them virtual (Wave 68), so a call through Level& (Goo's
//   Dungeon.level.seal()) reaches the bodies below.
//
// NAME-TEST LIMITATION
//   Level::updateCellFlags() tests the exact class name for SewerLevel's
//   region decorations. SewerBossLevel overrides javaClassName() to its own
//   registry identity (required for save/restore), so that exact-name test
//   does not see it as a SewerLevel. buildFlagMaps() (inherited from
//   SewerLevel) still marks the whole map, so generation is unaffected.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/SewerLevel.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

class SewerBossLevel : public SewerLevel {
public:
	SewerBossLevel();
	~SewerBossLevel() override = default;

	// The dotted Java name (also the save-registry key). It is a Level
	// subclass identity, not a Room one.
	const char* javaClassName() const override;

	// Java: @Override public void playLevelMusic() (:60-78)
	void playLevelMusic() override;

	// Java: @Override public void seal() (:163-181). Override of Level::seal().
	void seal() override;

	// Java: @Override public void unseal() (:183-202). Override of
	// Level::unseal().
	void unseal() override;

	// Java: public Actor addRespawner() (:146-149) -- null for boss levels.
	// C++ SHADOW of Level::addRespawner().
	spd::Ref<actors::Actor> addRespawner();

	// Java: @Override public int randomRespawnCell(Char ch) (:151-161)
	int randomRespawnCell(actors::Char* ch) override;

	// Java: @Override public void restoreFromBundle(Bundle bundle)
	// (:216-220). storeInBundle is NOT overridden in Java and stays
	// RegularLevel's; the round-trip test drives both.
	void restoreFromBundle(spd::Bundle& bundle) override;

protected:
	// Java: @Override protected ArrayList<Room> initRooms() (:80-100)
	RoomList initRooms() override;

	// Java: @Override protected int standardRooms(boolean forceMax) (:102-107)
	int standardRooms(bool forceMax) override;

	// Java: protected Builder builder() (:109-116)
	spd::Ref<builders::Builder> builder() override;

	// Java: @Override protected Painter painter() (:118-124)
	spd::Ref<painters::Painter> painter() override;

	// Java: protected int nTraps() (:126-128) -- 0.
	int nTraps() override;

	// Java: @Override protected void createMobs() (:130-132) -- empty.
	void createMobs() override;

	// Java: @Override protected void createItems() (:134-144)
	void createItems() override;
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
