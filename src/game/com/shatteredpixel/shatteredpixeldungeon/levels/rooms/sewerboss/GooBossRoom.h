// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.sewerboss.GooBossRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   sewerboss/GooBossRoom.java (125 lines)
//
// WHAT THIS IS: the abstract base of the four Goo boss arenas. It forces the
// LARGE size category (a single sizeCat draw, exactly Java's virtual instance
// initialiser), refuses to merge with other rooms, picks one of the four
// concrete arenas for SewerBossLevel, and adds the GooNest visual to the level.
//
// PORTED
//   * sizeCatProbs(), canMerge(), randomGooRoom().
//   * setupGooNest(Level) (:59-64): the nest rectangle and the customTiles add.
//   * the nested GooNest CustomTilemap (:66-124): its instance initialiser
//     (tileW/tileH stay at the base default 1), create()'s full data loop and
//     image().
//
// UNPORTED DEPENDENCIES (TODO at each site in the .cpp):
//   * Assets.Environment.SEWER_BOSS -- there is no C++ texture pipeline, so
//     GooNest::texture stays null and CustomTilemap::create() refuses loudly
//     when it is reached. The data loop after it is kept for fidelity.
//
// REPRESENTATION DECISIONS
//   * CustomTilemap::create() is virtual in the port, so GooNest::create()
//     overrides it. CustomTilemap::image() is NOT virtual, so GooNest::image()
//     SHADOWS it (the Mob::beckon rule): calls through a CustomTilemap& use the
//     base, direct calls on a GooNest use this one.
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/CustomTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace sewerboss {

class GooBossRoom : public standard::StandardRoom {
public:
	GooBossRoom();
	~GooBossRoom() override = default;

	// Java: @Override public float[] sizeCatProbs() (:39-42) -- always LARGE.
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean canMerge(Level l, Room other, Point p,
	//                                          int mergeTerrain) (:44-47)
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	// Java: public static GooBossRoom randomGooRoom() (:49-60). Returns an
	// owned room: the caller (initRooms / a test) is the owner, like Java's
	// returned reference.
	static spd::Ref<GooBossRoom> randomGooRoom();

	// Java: public static class GooNest extends CustomTilemap (:66-124)
	class GooNest : public tiles::CustomTilemap {
	public:
		// Java's instance initializer (:68-70): texture = SEWER_BOSS (TODO:
		// see the .cpp); tileW/tileH keep the base default 1.
		GooNest();
		~GooNest() override = default;

		// Java: @Override public Tilemap create() (:72-118)
		spd::Ref<spd::game::com::watabou::noosa::Tilemap> create() override;

		// Java: @Override public Image image(int tileX, int tileY) (:120-123).
		// SHADOW of the non-virtual CustomTilemap::image (see the header note).
		spd::Ref<spd::game::com::watabou::noosa::Image> image(int x, int y);

		// Registry identity.
		const char* javaClassName() const override;
	};

protected:
	// Java: protected void setupGooNest(Level level) (:59-64)
	void setupGooNest(Level& level);
};

}  // namespace sewerboss
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
