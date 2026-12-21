// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.CavesLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   CavesLevel.java (326 lines)
//
// WHAT THIS IS: the third-region level. Like SewerLevel and PrisonLevel it is
// RegularLevel with the region's palette, room counts, painter settings and
// descriptive text, plus the Blacksmith quest hooks (quest room, branch
// transition) that this region carries.
//
// WHAT IS PORTED
//   * the constructor colours (:70-73);
//   * standardRooms()/specialRooms() with Java's exact Random.chances draws
//     (:94-106);
//   * painter(): CavesPainter configured for the WATER/GRASS feeling, exactly
//     the Java call chain (:108-114);
//   * tileName()/tileDesc() via the class's message bundle entries
//     (:193-230);
//   * playLevelMusic() (:80-87): the caves playlist (CAVES_TRACK_LIST/
//     CAVES_TRACK_CHANCES) and the amulet tense override, through Music.
//
// FEELING / MOBS / PLANTS / NMobs: the Java class does NOT override feel(),
// nMobs(), createMobs() or any plant hook -- the only feeling dependency is
// painter()'s setWater/setGrass choice, which is ported. So there is nothing
// extra to port for them here; the base RegularLevel passes stay in charge.
//
// GUARDED (unported dependency, no silent skip)
//   * initRooms() (:89-92): Blacksmith.Quest.spawn() is not ported; the base
//     room list is returned unchanged.
//   * activateTransition() (:116-165): every BRANCH_EXIT transition is refused
//     loudly. The Java branch reads Blacksmith.Quest.given()/completed()/
//     started(), searches Actor.chars() for the Blacksmith NPC, reads the
//     hero's Pickaxe and opens GameScene windows; none of that is ported, and
//     the quest state cannot even be observed here, so the outcome cannot be
//     decided faithfully. Non-BRANCH_EXIT transitions delegate to
//     Level::activateTransition() exactly like Java's else branch.
//   * trapClasses()/trapChances() (:177-191): all Trap subclasses are ported,
//     so both return Java's exact tables (14 entries, declaration order).
//   * tilesTex()/waterTex() (:167-175): Assets is not ported; both return
//     nullptr, the base class's safe value.
//
// NOT PORTED: addVisuals() (:232-237), addCavesVisuals() (:239-249), Vein
// (:251-305) and Sparkle (:307-325) -- VFX need the noosa emitter/particle
// layer (PixelParticle, Group, DungeonTilemap) and Level has no `visuals`
// Group yet (Level.h lists it as unported).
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

class CavesLevel : public RegularLevel {
public:
	// Java: the instance initializer (:70-73) sets color1/color2.
	CavesLevel();
	~CavesLevel() override = default;

	// The dotted Java name (the save registry key).
	const char* javaClassName() const override;

	// Java: @Override public void playLevelMusic() (:80-87)
	void playLevelMusic() override;

	// Java: public static final String[] CAVES_TRACK_LIST (:75-78)
	static const std::array<const char*, 6> CAVES_TRACK_LIST;
	// Java: public static final float[] CAVES_TRACK_CHANCES (:78)
	static const std::array<float, 6> CAVES_TRACK_CHANCES;

	// Java: @Override public String tilesTex() (:167-170) /
	// public String waterTex() (:172-175). GUARDED (Assets unported).
	const char* tilesTex() const override;
	const char* waterTex() const override;

	// Java: @Override public boolean activateTransition(Hero,
	// LevelTransition) (:116-165). The BRANCH_EXIT branch is GUARDED.
	bool activateTransition(
		spd::Ref<actors::hero::Hero> hero,
		spd::Ref<features::LevelTransition> transition) override;

	// Java: @Override public String tileName(int tile) (:193-208)
	spd::String tileName(int tile) override;
	// Java: @Override public String tileDesc(int tile) (:210-230)
	spd::String tileDesc(int tile) override;

protected:
	// Java: @Override protected ArrayList<Room> initRooms() (:89-92)
	RoomList initRooms() override;

	// Java: @Override protected int standardRooms(boolean forceMax) (:94-99)
	int standardRooms(bool forceMax) override;
	// Java: @Override protected int specialRooms(boolean forceMax) (:101-106)
	int specialRooms(bool forceMax) override;

	// Java: @Override protected Painter painter() (:108-114)
	spd::Ref<painters::Painter> painter() override;

	// Java: @Override protected Class<?>[] trapClasses() (:177-183).
	std::vector<const spd::Class*> trapClasses() override;
	// Java: @Override protected float[] trapChances() (:185-191).
	std::vector<float> trapChances() override;
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
