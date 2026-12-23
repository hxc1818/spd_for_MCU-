// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.SewerLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   SewerLevel.java (311 lines)
//
// WHAT THIS IS: the first-region level. It is RegularLevel with the sewers'
// palette, room counts, painter settings and descriptive text, plus a handful
// of region-decoration behaviours (barrels burn into water/floor, decorations
// are flamable).
//
// WHAT IS PORTED
//   * the constructor colours (:65-68);
//   * standardRooms()/specialRooms() with Java's exact Random.chances draws
//     (:87-99);
//   * painter(): SewerPainter configured for the WATER/GRASS feeling, exactly
//     the Java call chain (:101-107);
//   * buildFlagMaps()'s REGION_DECO/REGION_DECO_ALT -> flamable loop
//     (:186-194);
//   * destroy()'s REGION_DECO -> WATER and REGION_DECO_ALT -> EMPTY_SP
//     remapping, then the base behaviour (:196-208);
//   * tileName()/tileDesc() via the class's message bundle entries
//     (:218-244);
//   * trapClasses()/trapChances() (:119-137) with the depth-1 and deeper
//     lists, and the hand registration in the save registry.
//   * playLevelMusic() (:75-85): the sewers playlist (SEWER_TRACK_LIST/
//     SEWER_TRACK_CHANCES), the Ghost-quest/amulet tense override and the
//     THEME_FINALE special case at depth 1, through the Music facade.
//
// GUARDED (unported dependency, no silent skip)
//   * tilesTex()/waterTex() (:109-117): both return the real Assets path
//     nullptr, the base class's safe value.
//   * createMobs() (:139-143): Ghost.Quest.spawn() is not ported; the base
//     pass (whose MobSpawner rotation and placement are now wired) runs.
//   * addVisuals()/Sink/WaterParticle (:179-216, :246-310): VFX are not
//     ported, and Level has no visuals Group yet, so there is nothing to
//     override here (see Level.h "visuals ... unported").
//
// PORTED: activateTransition() (:145-177) -- the SURFACE branch shows the
// WndMessage when the hero has no Amulet, and otherwise sets
// Statistics.ascended, switches to SurfaceScene with a callback that validates
// the happy end, wins the game, deletes the run and saves badges. Other
// transition types delegate to Level::activateTransition().
#pragma once

#include <array>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

class SewerLevel : public RegularLevel {
public:
	// Java: the instance initializer (:65-68) sets color1/color2.
	SewerLevel();
	~SewerLevel() override = default;

	// The dotted Java name (Level::updateCellFlags() tests for it when burning
	// region decorations, mirroring Java's `this instanceof SewerLevel`).
	const char* javaClassName() const override;

	// Java: @Override public void playLevelMusic() (:75-85)
	void playLevelMusic() override;

	// Java: public static final String[] SEWER_TRACK_LIST (:70-73)
	static const std::array<const char*, 6> SEWER_TRACK_LIST;
	// Java: public static final float[] SEWER_TRACK_CHANCES (:73)
	static const std::array<float, 6> SEWER_TRACK_CHANCES;

	// Java: @Override public String tilesTex() (:109-112) /
	// public String waterTex() (:114-117).
	const char* tilesTex() const override;
	const char* waterTex() const override;

	// Java: @Override public boolean activateTransition(Hero,
	// LevelTransition) (:145-177).
	bool activateTransition(
		spd::Ref<actors::hero::Hero> hero,
		spd::Ref<features::LevelTransition> transition) override;

	// Java: @Override public void buildFlagMaps() (:186-194)
	void buildFlagMaps() override;

	// Java: @Override public void destroy(int pos) (:196-208)
	void destroy(int pos) override;

	// Java: @Override public String tileName(int tile) (:218-229)
	spd::String tileName(int tile) override;
	// Java: @Override public String tileDesc(int tile) (:231-244)
	spd::String tileDesc(int tile) override;

protected:
	// Java: @Override protected int standardRooms(boolean forceMax) (:87-92)
	int standardRooms(bool forceMax) override;
	// Java: @Override protected int specialRooms(boolean forceMax) (:94-99)
	int specialRooms(bool forceMax) override;

	// Java: @Override protected Painter painter() (:101-107)
	spd::Ref<painters::Painter> painter() override;

	// Java: @Override protected Class<?>[] trapClasses() (:119-127).
	// GUARDED: the Trap subclasses are unported -> empty.
	std::vector<const spd::Class*> trapClasses() override;
	// Java: @Override protected float[] trapChances() (:129-137).
	// GUARDED: matched to the empty trapClasses() -> empty.
	std::vector<float> trapChances() override;

	// Java: @Override protected void createMobs() (:139-143)
	void createMobs() override;
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
