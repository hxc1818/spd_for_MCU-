// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   HallsBossLevel.java (491 lines)
//
// WHAT THIS IS: the Demon Halls boss arena -- a 32x32 hall whose central room
// holds the exit portal and where the Yog-Dzewa fight happens. build() carves
// five vertical chambers, scatters statues/region decoration by distance from
// the boss cell, floods some of it with water, paints the central room and
// verifies a path from the entrance to the exit. seal() spawns Yog-Dzewa and
// unseal() reopens the arena and turns the exit into a real EXIT tile.
//
// WHAT IS PORTED
//   * the constructor (:64-69): colors and viewDistance = min(4, viewDistance);
//   * build() (:106-197): all five chamber ranges with Java's exact RNG draws,
//     the entrance transition, the two Patch passes, the statue / region-deco
//     / water / empty-deco passes, the central room and wall decorations, the
//     exit transition (top--, left--, right++), REGION_DECO_ALT variants and
//     the final PathFinder.getStep() reachability check;
//   * createMobs() (:200-201, empty) and addRespawner() (:203-205, null);
//   * createItems() (:208-221): Java's Random.pushGenerator(Random.Long())
//     bracket is replayed so the main generator advances exactly once; the
//     Bones payload is guarded (Bones unported);
//   * randomRespawnCell() (:224-240): the eight neighbours of the entrance,
//     passable / unoccupied / LARGE-aware;
//   * occupyCell() (:243-250): seals when the hero has stepped away from the
//     entrance while the exit is still locked;
//   * seal() (:253-284): the boss counter flag, the entrance tile change, the
//     Yog-Dzewa spawn and the "push any char already there away" block;
//   * unseal() (:287-322): entrance/exit tile restoration;
//   * restoreFromBundle() (:325-332): refreshes Yog-Dzewa's visibility;
//   * activateTransition() (:335-364): the REGULAR_ENTRANCE + Amulet prompt
//     condition is evaluated (Amulet by dotted name, AscensionChallenge by
//     dotted buff name) and refused loudly because the window is unported;
//   * tileName()/tileDesc() (:367-402) through the HallsLevel message chain.
//
// GUARDED / UNPORTED DEPENDENCIES (each named at its site in the .cpp)
//   * playLevelMusic() (:80-93): Music/Assets/BossHealthBar are unported.
//   * tilesTex()/waterTex() (:96-103): Assets is unported -> nullptr.
//   * CellEmitter / Pushing / Music callbacks in seal()/unseal(): VFX, audio
//     and the visual push actor are unported; the push itself is reproduced by
//     moving the char.
//   * Bones in createItems(): the bones payload cannot be read.
//   * addVisuals() (:404-409): the noosa visual layer is unported, so no visual
//     group is returned. The nested CustomTilemap classes themselves
//     (CenterPieceVisuals/CenterPieceWalls, :411-490) ARE ported below; only
//     their Assets.Environment.HALLS_SP texture is a TODO(Assets).
//   * Dungeon.observe() is a loud stub in this build; seal()/unseal() call it
//     faithfully and tests install Dungeon::setObserveHookForTest.
//
// SHADOWING, NOT OVERRIDING: Java @Overrides occupyCell()/seal()/unseal()/
// addRespawner(), but the ported Level declares those non-virtual (they are
// plain methods there). A call through a Level& therefore runs Level's body,
// exactly like every other non-virtual Java-shaped method in this port; calls
// on a HallsBossLevel (or reference to one) reach these. Level::seal() is a
// loud stub while `locked` is false (Buff::affect was not ported when Level was
// written), so the unit test sets `locked = true` before calling seal() and
// clears it before unseal().
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

class HallsBossLevel : public Level {
public:
	// Java: the instance initializer (:64-69).
	HallsBossLevel();
	~HallsBossLevel() override = default;

	// The dotted Java name (the save registry key).
	const char* javaClassName() const override;

	// Java: @Override protected boolean build() (:106-197)
	bool build() override;

	// Java: @Override protected void createMobs() (:200-201) -- empty.
	void createMobs() override;

	// Java: public Actor addRespawner() (:203-205). C++ SHADOW of Level's
	// non-virtual method; returns null like Java.
	spd::Ref<actors::Actor> addRespawner();

	// Java: @Override protected void createItems() (:208-221)
	void createItems() override;

	// Java: @Override public int randomRespawnCell(Char ch) (:224-240)
	int randomRespawnCell(actors::Char* ch) override;

	// Java: @Override public void occupyCell(Char ch) (:243-250).
	// C++ SHADOW of Level's non-virtual method.
	void occupyCell(actors::Char& ch);

	// Java: @Override public void seal() (:253-284).
	// C++ SHADOW of Level's non-virtual method.
	void seal();

	// Java: @Override public void unseal() (:287-322).
	// C++ SHADOW of Level's non-virtual method.
	void unseal();

	// Java: @Override public void restoreFromBundle(Bundle bundle)
	// (:325-332)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override public boolean activateTransition(Hero hero,
	// LevelTransition transition) (:335-364)
	bool activateTransition(
		spd::Ref<actors::hero::Hero> hero,
		spd::Ref<features::LevelTransition> transition) override;

	// Java: @Override public String tileName(int tile) (:367-384)
	spd::String tileName(int tile) override;
	// Java: @Override public String tileDesc(int tile) (:387-402)
	spd::String tileDesc(int tile) override;

	// Java: @Override public void playLevelMusic() (:80-93). GUARDED.
	void playLevelMusic() override;

	// Java: @Override public String tilesTex() (:96-98) /
	// public String waterTex() (:101-103). GUARDED (Assets unported).
	const char* tilesTex() const override;
	const char* waterTex() const override;

	// Java: public static class CenterPieceVisuals extends CustomTilemap
	// (:411-448) -- the 9x8 central-floor overlay of the arena.
	class CenterPieceVisuals : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:413-418).
		CenterPieceVisuals();
		~CenterPieceVisuals() override = default;

		// Registry identity (the JVM binary name).
		const char* javaClassName() const override;

		// Java: @Override public Tilemap create() (:431-436)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

	private:
		// Java: private static final int[] map (:420-429). 9 columns, 8 rows.
		static const std::vector<int32_t> map;

		// Java: private void updateState() (:438-447). Private in Java, but
		// the enclosing class reads it in unseal(); C++ gives a nested class's
		// privates only to itself, so the outer class is a friend.
		void updateState();
		friend class HallsBossLevel;
	};

	// Java: public static class CenterPieceWalls extends CustomTilemap
	// (:450-490) -- the 9x9 wall overlay above the central room.
	class CenterPieceWalls : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:452-457).
		CenterPieceWalls();
		~CenterPieceWalls() override = default;

		// Registry identity (the JVM binary name).
		const char* javaClassName() const override;

		// Java: @Override public Tilemap create() (:470-475)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

	private:
		// Java: private static final int[] map (:459-468). tileH is 9 in the
		// initializer while the literal holds 8 rows -- Java's exact quirk,
		// preserved here.
		static const std::vector<int32_t> map;

		// Java: private void updateState() (:477-488); see the note above.
		void updateState();
		friend class HallsBossLevel;
	};
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
