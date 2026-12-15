// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.PrisonLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   PrisonLevel.java (249 lines)
//
// WHAT THIS IS: the second-region level. Like SewerLevel it is RegularLevel
// with the region's palette, room counts, painter settings and descriptive
// text, plus the Wandmaker quest hooks (NPC spawning and quest music).
//
// WHAT IS PORTED
//   * the constructor colours (:63-66);
//   * standardRooms()/specialRooms() with Java's exact Random.chances draws
//     (:94-106);
//   * painter(): PrisonPainter configured for the WATER/GRASS feeling, exactly
//     the Java call chain (:108-114);
//   * occupyCell()'s hero check (:142-148), through Dungeon::heroChar();
//   * tileName()/tileDesc() via the class's message bundle entries
//     (:176-204).
//
// GUARDED (unported dependency, no silent skip)
//   * playLevelMusic() (:73-81): Music/Assets and Wandmaker.Quest are not
//     ported; documented no-op exactly like SewerLevel (Level's is a no-op).
//   * initRooms() (:83-86): Wandmaker.Quest.spawnRoom() is not ported; the base
//     room list is returned unchanged.
//   * createMobs() (:88-92): Wandmaker.Quest.spawnWandmaker() is not ported;
//     the base pass runs (it stops at Level::createMob, still a loud stub).
//   * trapClasses()/trapChances() (:126-140): the Trap subclasses are not
//     ported, so both return empty. painter() then calls setTraps(...), which
//     RegularPainter accepts without placing anything.
//   * tilesTex()/waterTex() (:116-124): Assets is not ported; both return
//     nullptr, the base class's safe value.
//   * updateWandmakerQuestMusic() (:150-174): Wandmaker.Quest, the render
//     thread and Music are not ported; documented no-op. The Java field
//     wandmakerQuestWasActive stays null (std::nullopt).
//   * occupyCell() (:142-148): Level::occupyCell() is NOT virtual in the port
//     (Level.h), so this hides it instead of overriding it and is only
//     reachable through a PrisonLevel&. Making the base method virtual is a
//     shared change this worker must not make; it is reported instead.
//
// MOBS: Skeleton, Thief, DM100 and Guard are NOT ported in this worktree
// (only Albino, Crab, Gnoll, Rat, Slime, Snake and Swarm are). No header for
// them is created or included; the prison mob table is a TODO for Wave 18A.
//
// NOT PORTED: addVisuals() (:206-211), addPrisonVisuals() (:213-223) and
// Torch (:225-248) -- VFX need the noosa emitter/particle layer
// (FlameParticle, WindParticle, Halo, Group) and Level has no `visuals` Group
// yet (Level.h lists it as unported).
#pragma once

#include <optional>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

class PrisonLevel : public RegularLevel {
public:
	// Java: the instance initializer (:63-66) sets color1/color2.
	PrisonLevel();
	~PrisonLevel() override = default;

	// The dotted Java name (the save registry key; Level::updateCellFlags()
	// compares names for its SewerLevel check, and this is what Bundle writes).
	const char* javaClassName() const override;

	// Java: @Override public void playLevelMusic() (:73-81). GUARDED.
	void playLevelMusic() override;

	// Java: @Override public String tilesTex() (:116-119) /
	// public String waterTex() (:121-124). GUARDED (Assets unported).
	const char* tilesTex() const override;
	const char* waterTex() const override;

	// Java: @Override public void occupyCell(Char ch) (:142-148).
	// NOTE: hides the non-virtual Level::occupyCell(); see the header note.
	void occupyCell(actors::Char& ch);

	// Java: public void updateWandmakerQuestMusic() (:152-174). GUARDED.
	void updateWandmakerQuestMusic();

	// Java: @Override public String tileName(int tile) (:176-188)
	spd::String tileName(int tile) override;
	// Java: @Override public String tileDesc(int tile) (:190-204)
	spd::String tileDesc(int tile) override;

protected:
	// Java: @Override protected ArrayList<Room> initRooms() (:83-86)
	RoomList initRooms() override;

	// Java: @Override protected void createMobs() (:88-92)
	void createMobs() override;

	// Java: @Override protected int standardRooms(boolean forceMax) (:94-99)
	int standardRooms(bool forceMax) override;
	// Java: @Override protected int specialRooms(boolean forceMax) (:101-106)
	int specialRooms(bool forceMax) override;

	// Java: @Override protected Painter painter() (:108-114)
	spd::Ref<painters::Painter> painter() override;

	// Java: @Override protected Class<?>[] trapClasses() (:126-132).
	// GUARDED: the Trap subclasses are unported -> empty.
	std::vector<const spd::Class*> trapClasses() override;
	// Java: @Override protected float[] trapChances() (:134-140).
	// GUARDED: matched to the empty trapClasses() -> empty.
	std::vector<float> trapChances() override;

private:
	// Java: private Boolean wandmakerQuestWasActive = null; (:150)
	// std::nullopt is Java's null.
	std::optional<bool> wandmakerQuestWasActive;
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
