// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   MiningLevel.java (395 lines)
//
// WHAT THIS IS: the CavesLevel for the Blacksmith's mining quest. It swaps the
// room script for the Mine* family (one giant, three large, 6-8 small, two
// secret rooms), uses a FigureEightBuilder and the MiningLevelPainter, reduces
// the mob limit by one, slows respawns, and gates the branch entrance behind
// the quest/pickaxe state.
//
// PORTED
//   * builder() (:123-126) -- FigureEightBuilder with setPathLength(0.8f,
//     {1}) and setTunnelLength({1}, {1});
//   * mobLimit() = super - 1 (:152-156);
//   * respawnCooldown() = 3 * TIME_TO_RESPAWN (:177-181) -- SHADOW, Level's is
//     non-virtual in the C++ base;
//   * rollForChampion() = no-op (:172-175) -- SHADOW;
//   * invalidHeroPos() = false (:341-344) -- SHADOW;
//   * tileName()/tileDesc() for MINE_CRYSTAL/MINE_BOULDER/WALL/WALL_DECO/
//     BARRICADE (:231-325), falling back to CavesLevel exactly like Java;
//   * painter() (:144-150) -- MiningLevelPainter with setGold(
//     Random.NormalIntRange(45, 47)) and the water/grass settings; the
//     Blacksmith quest type is unported, so the documented default branch
//     (water 0.35/6, grass 0.10/3) is used and logged.
//   * the BRANCH_ENTRANCE half of activateTransition() returns false, which is
//     what Java does in every path of that branch (:243-307).
//
// GUARDED (unported dependency, no silent skip)
//   * tilesTex() (:72-83): Blacksmith.Quest.Type()/Assets -> base nullptr.
//   * playLevelMusic() (:85-88): Music/Assets -> no-op.
//   * initRooms() (:90-121): the Mine* room family is unported; only the base
//     entrance room is added and the other rooms are logged as skipped. RNG
//     alignment is impossible without the real room constructors.
//   * build() (:128-142): super.build() runs, but the BorderTopDarken/
//     BorderWallsDarken custom tilemaps need noosa Tilemap/Image.
//   * createMob() (:158-170): Blacksmith quest type and the Bat/CrystalWisp/
//     GnollGuard/FungalSpinner mobs -> loud abort; SHADOW.
//   * createItems() (:183-223): Bones, Generator, Heap/drop, Torch, Challenges.
//   * randomDropCell() (:225-229): calls the base with the MineSmallRoom name;
//     while MineSmallRoom is unported the base finds no matching room, runs its
//     100 shuffles and returns -1 (documented deviation, SHADOW).
//   * activateTransition()'s BRANCH_ENTRANCE dialog (:243-303): Blacksmith
//     quest state, Pickaxe/DarkGold, GameScene windows -> logged, returns
//     false. Other transition types delegate to CavesLevel.
//   * addVisuals()/addWallVisuals() (:327-339): the noosa visual layer is
//     unported. The two nested CustomTilemap classes (:346-394) ARE ported
//     below and wired into build(); only their Assets.Environment.CAVES_QUEST
//     texture is a TODO(Assets).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CavesLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

class MiningLevel : public CavesLevel {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel";

	MiningLevel() = default;
	~MiningLevel() override = default;

	// Registry identity.
	const char* javaClassName() const override;

	// Java: @Override public String tilesTex() (:72-83). GUARDED.
	const char* tilesTex() const override;

	// Java: @Override public void playLevelMusic() (:85-88). GUARDED.
	void playLevelMusic() override;

	// Java: @Override public int mobLimit() (:152-156)
	int mobLimit() const override;

	// Java: @Override public float respawnCooldown() (:177-181). SHADOW.
	float respawnCooldown();

	// Java: @Override public Mob createMob() (:158-170). SHADOW + GUARDED.
	spd::Ref<actors::mobs::Mob> createMob();

	// Java: @Override public void rollForChampion(Mob m) (:172-175). SHADOW.
	void rollForChampion(spd::Ref<actors::mobs::Mob> m);

	// Java: @Override protected void createItems() (:183-223). GUARDED.
	void createItems() override;

	// Java: @Override public String tileName(int tile) (:231-241)
	spd::String tileName(int tile) override;
	// Java: @Override public String tileDesc(int tile) (:309-325)
	spd::String tileDesc(int tile) override;

	// Java: @Override public boolean activateTransition(Hero,
	// LevelTransition) (:243-307). PARTIAL.
	bool activateTransition(
		spd::Ref<actors::hero::Hero> hero,
		spd::Ref<features::LevelTransition> transition) override;

	// Java: @Override public boolean invalidHeroPos(int tile) (:341-344).
	// SHADOW -- solid tiles are fine for the hero to be in here.
	bool invalidHeroPos(int tile) const;

	// Java: public static class BorderTopDarken extends CustomTilemap
	// (:346-365) -- darkens the top map border row.
	class BorderTopDarken : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:348-350).
		BorderTopDarken();
		~BorderTopDarken() override = default;

		// Registry identity (the JVM binary name).
		const char* javaClassName() const override;

		// Java: @Override public Tilemap create() (:352-359)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		// Java: @Override public Image image(int tileX, int tileY) (:361-364).
		// SHADOW: CustomTilemap::image is non-virtual in the port, so a call
		// through a CustomTilemap& uses the base. Always null.
		spd::Ref<spd::game::com::watabou::noosa::Image> image(int x, int y);
	};

	// Java: public static class BorderWallsDarken extends CustomTilemap
	// (:367-394) -- darkens the left/right/bottom map border walls.
	class BorderWallsDarken : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:369-371).
		BorderWallsDarken();
		~BorderWallsDarken() override = default;

		// Registry identity (the JVM binary name).
		const char* javaClassName() const override;

		// Java: @Override public Tilemap create() (:373-388)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		// Java: @Override public Image image(int tileX, int tileY) (:390-393).
		// SHADOW, see BorderTopDarken. Always null.
		spd::Ref<spd::game::com::watabou::noosa::Image> image(int x, int y);
	};

protected:
	// Java: @Override protected ArrayList<Room> initRooms() (:90-121).
	// PARTIAL.
	RoomList initRooms() override;

	// Java: @Override protected Builder builder() (:123-126)
	spd::Ref<builders::Builder> builder() override;

	// Java: @Override protected Painter painter() (:144-150)
	spd::Ref<painters::Painter> painter() override;

	// Java: @Override protected int randomDropCell() (:225-229). SHADOW of
	// RegularLevel's protected non-virtual.
	int randomDropCell();

	// Java: @Override protected boolean build() (:128-142). PARTIAL.
	bool build() override;
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
