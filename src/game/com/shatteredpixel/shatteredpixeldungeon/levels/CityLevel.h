// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.CityLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   CityLevel.java (369 lines)
//
// WHAT THIS IS: the fourth-region level. Like SewerLevel, PrisonLevel and
// CavesLevel it is RegularLevel with the region's palette, room counts,
// painter settings and descriptive text, plus the Imp quest hooks (quest room
// and branch-transition window) that this region carries.
//
// WHAT IS PORTED
//   * the constructor colours (:73-76);
//   * standardRooms()/specialRooms() with Java's exact Random.chances draws
//     (:92-104);
//   * painter(): CityPainter configured for the WATER/GRASS feeling, exactly
//     the Java call chain (:116-122);
//   * tileName()/tileDesc() via the class's message bundle entries
//     (:196-233);
//   * playLevelMusic() (:83-90): the city playlist (CITY_TRACK_LIST/
//     CITY_TRACK_CHANCES) and the amulet tense override, through Music.
//
// FEELING / MOBS / PLANTS / NMobs: the Java class does NOT override feel(),
// nMobs(), createMobs(), createItems() or any plant hook -- the only feeling
// dependency is painter()'s setWater/setGrass choice, which is ported. So
// there is nothing extra to port for them here; the base RegularLevel passes
// stay in charge.
//
// GUARDED (unported dependency, no silent skip)
//   * initRooms() (:191-194): Imp.Quest.spawn() is not ported; the base room
//     list is returned unchanged.
//   * activateTransition() (:140-189): every BRANCH_EXIT transition is
//     refused loudly. The Java branch reads Imp.Quest state, the hero's
//     AscensionChallenge/LostInventory buffs and belongings, and opens a
//     GameScene WndOptions that resets the hero, stores the belongings in an
//     EscapeCrystal and equips ClothArmor; Imp, those buffs, EscapeCrystal
//     and the window UI are not ported. Java returns false for BRANCH_EXIT in
//     every case; the non-BRANCH_EXIT path delegates to
//     Level::activateTransition() exactly like Java's else branch.
//   * trapClasses()/trapChances() (:124-138): the Trap subclasses are now all
//     ported, so both return Java's exact tables (17 entries in declaration
//     order, which drives the weighted selection). painter() passes them to
//     setTraps(...).
//   * tilesTex()/waterTex() (:106-114): Assets is not ported; both return
//     nullptr, the base class's safe value.
//
// NOT PORTED: addVisuals() (:235-240), addCityVisuals() (:242-248),
// addWallVisuals() (:250-255), addCityWallVisuals() (:257-263), GreenFlame
// (:265-299), GreenFlameParticle (:301-308), Smoke (:311-341) and
// SmokeParticle (:343-368) -- VFX need the noosa emitter/particle layer
// (Emitter, PixelParticle, Group, DungeonTilemap, ElmoParticle) and Level has
// no `visuals` Group yet (Level.h lists it as unported).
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

class CityLevel : public RegularLevel {
public:
	// Java: the instance initializer (:73-76) sets color1/color2.
	CityLevel();
	~CityLevel() override = default;

	// The dotted Java name (the save registry key).
	const char* javaClassName() const override;

	// Java: @Override public void playLevelMusic() (:83-90)
	void playLevelMusic() override;

	// Java: public static final String[] CITY_TRACK_LIST (:78-81)
	static const std::array<const char*, 6> CITY_TRACK_LIST;
	// Java: public static final float[] CITY_TRACK_CHANCES (:81)
	static const std::array<float, 6> CITY_TRACK_CHANCES;

	// Java: @Override public String tilesTex() (:106-109) /
	// public String waterTex() (:111-114). GUARDED (Assets unported).
	const char* tilesTex() const override;
	const char* waterTex() const override;

	// Java: @Override public boolean activateTransition(Hero,
	// LevelTransition) (:140-189). The BRANCH_EXIT branch is GUARDED.
	bool activateTransition(
		spd::Ref<actors::hero::Hero> hero,
		spd::Ref<features::LevelTransition> transition) override;

	// Java: @Override public String tileName(int tile) (:196-209)
	spd::String tileName(int tile) override;
	// Java: @Override public String tileDesc(int tile) (:211-233)
	spd::String tileDesc(int tile) override;

protected:
	// Java: @Override protected ArrayList<Room> initRooms() (:191-194)
	RoomList initRooms() override;

	// Java: @Override protected int standardRooms(boolean forceMax) (:92-97)
	int standardRooms(bool forceMax) override;
	// Java: @Override protected int specialRooms(boolean forceMax) (:99-104)
	int specialRooms(bool forceMax) override;

	// Java: @Override protected Painter painter() (:116-122)
	spd::Ref<painters::Painter> painter() override;

	// Java: @Override protected Class<?>[] trapClasses() (:124-130).
	std::vector<const spd::Class*> trapClasses() override;
	// Java: @Override protected float[] trapChances() (:132-138).
	std::vector<float> trapChances() override;
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
