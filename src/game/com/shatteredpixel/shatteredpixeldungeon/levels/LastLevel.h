// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.LastLevel (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/
//   LastLevel.java (385 lines)
//
// WHAT THIS IS: the final floor after Yog-Dzewa, where the Amulet sits on a
// pedestal. It is a tall 16x64 hall: a chasm-filled map with a central
// corridor running down to the entrance room at the bottom and a plinth area
// above it. The lower part of the map is deliberately unreachable/invisible.
//
// WHAT IS PORTED
//   * the constructor (:47-52): colors and viewDistance = min(4, viewDistance);
//   * build() (:122-172): setSize(16, 64), Arrays.fill(map, CHASM), every
//     Painter.fill() of the corridor, the entrance room and the plinth, the
//     entrance transition with left--/right++/bottom += 2, the EMPTY_DECO
//     sprinkle, feeling NONE and viewDistance 4;
//   * buildFlagMaps() (:73-83): chasms and the strip below the entrance are
//     forced solid/non-passable/non-avoid;
//   * cleanWalls() (:85-96) and updateCellFlags() (:98-115): the lower strip's
//     discoverability and forced visibility;
//   * createMob() (:174-177, null), createMobs() (:179-181, empty) and
//     addRespawner() (:183-185, null);
//   * createItems() (:187-190): the Amulet pedestal drop, resolved through the
//     save registry by its dotted name and refused loudly when Amulet is not
//     available (it is ported in parallel by w27a-boss-rewards);
//   * randomRespawnCell() (:192-209);
//   * tileName()/tileDesc() (:211-247) through the HallsLevel message chain;
//   * playLevelMusic() (:54-61): THEME_FINALE, or end() once the amulet is
//     obtained, through the Music facade.
//
// GUARDED / UNPORTED DEPENDENCIES (each named at its site in the .cpp)
//   * tilesTex()/waterTex() (:63-71): Assets is unported -> nullptr.
//   * addVisuals() (:249-254): the noosa visual layer is unported. The nested
//     CustomTilemap classes (CustomFloor, CenterPieceVisuals, CenterPieceWalls,
//     :256-384) ARE ported below and wired into build() like Java; only their
//     Assets.Environment.HALLS_SP texture is a TODO(Assets).
//   * Level::drop() is still a loud stub (Item/Heap), so createItems() is loud
//     even once Amulet resolves.
//
// SHADOWING, NOT OVERRIDING: Level declares cleanWalls(), updateCellFlags(),
// createMob() and addRespawner() non-virtual; Java @Overrides them. Calls
// through a Level& keep Level's body (documented in LevelTransition.h the same
// way); calls on a LastLevel reach these. buildFlagMaps() is virtual and is a
// real override.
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

class LastLevel : public Level {
private:
	// Java: private static final int ROOM_TOP = 10 / WIDTH = 16 /
	// MID = WIDTH/2 (:117-119). Kept private like Java; AMULET_POS below is
	// the one Java exposes.
	static constexpr int32_t ROOM_TOP = 10;
	static constexpr int32_t WIDTH = 16;
	static constexpr int32_t MID = WIDTH / 2;

public:
	// Java: public static int AMULET_POS = 12*WIDTH + MID; (:120)
	inline static int32_t AMULET_POS = 12 * WIDTH + MID;

	// Java: the instance initializer (:47-52).
	LastLevel();
	~LastLevel() override = default;

	// The dotted Java name (the save registry key).
	const char* javaClassName() const override;

	// Java: @Override protected boolean build() (:122-172)
	bool build() override;

	// Java: @Override public void buildFlagMaps() (:73-83)
	void buildFlagMaps() override;

	// Java: @Override public void cleanWalls() (:85-96).
	// C++ SHADOW of Level's non-virtual method.
	void cleanWalls();

	// Java: @Override public void updateCellFlags(int cell) (:98-115).
	// C++ SHADOW of Level's non-virtual method.
	void updateCellFlags(int cell);

	// Java: @Override public Mob createMob() (:174-177) -- null.
	// C++ SHADOW of Level's non-virtual method.
	spd::Ref<actors::mobs::Mob> createMob();

	// Java: @Override protected void createMobs() (:179-181) -- empty.
	void createMobs() override;

	// Java: public Actor addRespawner() (:183-185) -- null.
	// C++ SHADOW of Level's non-virtual method.
	spd::Ref<actors::Actor> addRespawner();

	// Java: @Override protected void createItems() (:187-190)
	void createItems() override;

	// Java: @Override public int randomRespawnCell(Char ch) (:192-209)
	int randomRespawnCell(actors::Char* ch) override;

	// Java: @Override public String tileName(int tile) (:211-229)
	spd::String tileName(int tile) override;
	// Java: @Override public String tileDesc(int tile) (:231-247)
	spd::String tileDesc(int tile) override;

	// Java: @Override public void playLevelMusic() (:54-61)
	void playLevelMusic() override;

	// Java: @Override public String tilesTex() (:63-66) /
	// public String waterTex() (:68-71). GUARDED (Assets unported).
	const char* tilesTex() const override;
	const char* waterTex() const override;

	// Java: public static class CustomFloor extends CustomTilemap (:256-325)
	// -- the candle-lined floor around the Amulet pedestal.
	class CustomFloor : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:258-260).
		CustomFloor();
		~CustomFloor() override = default;

		// Registry identity (the JVM binary name).
		const char* javaClassName() const override;

		// Java: @Override public Tilemap create() (:272-323)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

	private:
		// Java: private static final int[] CANDLES (:262-270), 7x7.
		static const std::vector<int32_t> CANDLES;
	};

	// Java: public static class CenterPieceVisuals extends CustomTilemap
	// (:327-355) -- the 16x10 central plinth overlay.
	class CenterPieceVisuals : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:329-334).
		CenterPieceVisuals();
		~CenterPieceVisuals() override = default;

		// Registry identity (the JVM binary name).
		const char* javaClassName() const override;

		// Java: @Override public Tilemap create() (:349-354)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

	private:
		// Java: private static final int[] map (:336-347), 16x10.
		static const std::vector<int32_t> map;
	};

	// Java: public static class CenterPieceWalls extends CustomTilemap
	// (:357-384) -- the 16x9 wall overlay above the plinth.
	class CenterPieceWalls : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:359-364).
		CenterPieceWalls();
		~CenterPieceWalls() override = default;

		// Registry identity (the JVM binary name).
		const char* javaClassName() const override;

		// Java: @Override public Tilemap create() (:378-383)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

	private:
		// Java: private static final int[] map (:366-376), 16x9.
		static const std::vector<int32_t> map;
	};
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
