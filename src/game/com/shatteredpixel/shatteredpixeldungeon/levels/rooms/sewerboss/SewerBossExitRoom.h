// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.
// SewerBossExitRoom (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   sewerboss/SewerBossExitRoom.java (137 lines)
//
// WHAT THIS IS: the Goo boss floor's exit room. It is a regular ExitRoom with
// an 8x8 minimum: a walled, emptied rectangle whose centre gets a small
// walled alcove, a spiky landing row and the LOCKED_EXIT tile, with a
// REGULAR_EXIT transition widened by one cell on the left/right and raised by
// one on top.
//
// PORTED
//   * minWidth()/minHeight(), paint()'s terrain/transition painting (:48-78).
//   * the nested SewerExit (:80-109) and SewerExitOverhang (:111-136):
//     instance initialisers (tileW/tileH), the static layout arrays, create()
//     and image().
//
// SEAM
//   * paint()'s two `customTiles/customWalls.add(vis)` calls (:70-76) are
//     deliberately NOT wired yet: tests/levels/test_sewer_boss_level.cpp pins
//     both lists empty after paint(). The visuals are rendering-only; wiring
//     them belongs with that test's update in the rendering wave.
//
// UNPORTED DEPENDENCIES (TODO at each site in the .cpp):
//   * Assets.Environment.SEWER_BOSS -- there is no C++ texture pipeline, so
//     both nested classes keep `texture` null and CustomTilemap::create()
//     refuses loudly when reached; the layout maps after it are kept.
//
// REPRESENTATION DECISIONS
//   * CustomTilemap::create() is virtual in the port, so both nested create()
//     methods override it. CustomTilemap::image() is NOT virtual, so both
//     image() methods SHADOW it (the Mob::beckon rule): calls through a
//     CustomTilemap& use the base, direct calls on the nested class use these.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/exit/ExitRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace sewerboss {

class SewerBossExitRoom : public standard::exit::ExitRoom {
public:
	SewerBossExitRoom() = default;
	~SewerBossExitRoom() override = default;

	// Java: @Override public int minWidth() (:39-42) / minHeight() (:44-47)
	int minWidth() const override;
	int minHeight() const override;

	// Java: public void paint(Level level) (:48-78)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

	// Java: public static class SewerExit extends CustomTilemap (:80-109)
	class SewerExit : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:82-87): texture = SEWER_BOSS (TODO:
		// see the .cpp); tileW = tileH = 3.
		SewerExit();
		~SewerExit() override = default;

		// Java: private static final int[] layout = new int[]{...} (:89-93)
		inline static constexpr int layout[] = {
			21, -1, 22,
			23, 23, 23,
			24, 24, 24,
		};

		// Java: @Override public Tilemap create() (:95-100)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		// Java: @Override public Image image(int tileX, int tileY) (:102-108).
		// SHADOW of the non-virtual CustomTilemap::image (see the header note).
		spd::Ref<spd::game::com::watabou::noosa::Image> image(int x, int y);

		// Registry identity.
		const char* javaClassName() const override;
	};

	// Java: public static class SewerExitOverhang extends CustomTilemap
	// (:111-136)
	class SewerExitOverhang : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:113-118): texture = SEWER_BOSS (TODO:
		// see the .cpp); tileW = 3; tileH = 2.
		SewerExitOverhang();
		~SewerExitOverhang() override = default;

		// Java: private static final int[] layout = new int[]{...} (:120-123)
		inline static constexpr int layout[] = {
			16, 17, 18,
			19, -1, 20,
		};

		// Java: @Override public Tilemap create() (:125-130)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		// Java: @Override public Image image(int tileX, int tileY) (:132-135).
		// SHADOW of the non-virtual CustomTilemap::image (see the header note).
		spd::Ref<spd::game::com::watabou::noosa::Image> image(int x, int y);

		// Registry identity.
		const char* javaClassName() const override;
	};
};

}  // namespace sewerboss
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
