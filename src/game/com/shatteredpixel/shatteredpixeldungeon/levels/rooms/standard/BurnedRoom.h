// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.BurnedRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/BurnedRoom.java (135 lines) on PatchRoom.
//
// WHAT THIS IS: a scorched patch room. Its fill shrinks as the room grows, and
// every patch tile becomes plain floor, embers, a hidden/revealed burning trap
// or an inactive trap.
//
// PatchRoom supplies the patch generation (fill/clustering/ensurePath/
// cleanEdges are the four template hooks this class fills in), the diagonal
// edge cleanup and xyToPatchCoords. paint() then walks the patch exactly like
// Java and writes Terrain.EMPTY/EMBERS/TRAP/SECRET_TRAP/INACTIVE_TRAP, placing
// BurningTrap through an inlined Level::setTrap (see BurnedRoom.cpp).
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// PatchRoom's forwarded DeferSizeCat tag and calls setSizeCat() once --
// Java's virtual instance initialiser consumes exactly one draw
// (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PatchRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class BurnedRoom : public PatchRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"BurnedRoom";

	BurnedRoom();

	// Java: @Override public float[] sizeCatProbs() (:35-38)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean canMerge(Level l, Room other, Point p,
	//                                          int mergeTerrain) (:40-44)
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	// Java: @Override public boolean canPlaceWater/Grass/Trap(Point p)
	// (:120-133) -- true outside the room, else the patch bit.
	bool canPlaceWater(const spd::game::com::watabou::utils::Point& p) const override;
	bool canPlaceGrass(const spd::game::com::watabou::utils::Point& p) const override;
	bool canPlaceTrap(const spd::game::com::watabou::utils::Point& p) const override;

	// Java: @Override public void paint(Level level) (:68-118)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java's PatchRoom template hooks (:46-66).
	float fill() const override;
	int clustering() const override;
	bool ensurePath() const override;
	bool cleanEdges() const override;

private:
	// PatchRoom::xyToPatchCoords is non-const while the canPlace* overrides are
	// const (Room.h); this forwarder keeps the one piece of index arithmetic in
	// PatchRoom. The cast only computes an index, so it cannot mutate.
	int patchIndex(const spd::game::com::watabou::utils::Point& p) const;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
