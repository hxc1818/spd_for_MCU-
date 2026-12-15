// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.BurnedRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/BurnedRoom.java (135 lines)
//
// WHAT THIS IS: a scorched patch room. Its fill shrinks as the room grows, and
// every patch tile becomes plain floor, embers, a hidden/revealed burning trap
// or an inactive trap.
//
// GUARDED (unported dependency, loud fallback):
//   * Java extends PatchRoom, whose patch generation, PathFinder validation,
//     edge cleanup and `patch` array are not ported at 552dd2c. This class
//     therefore derives directly from StandardRoom, keeps the PatchRoom hooks
//     and geometry overrides that do not need the array, and refuses loudly in
//     setupPatch()/canPlace*() instead of guessing at a patch. The trap loop
//     also needs Level::setTrap(), which this build does not have.
//   * Once PatchRoom is ported, this class should extend it again and the
//     fallbacks become the real overrides.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// StandardRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's
// virtual instance initialiser consumes exactly one draw (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class BurnedRoom : public StandardRoom {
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
	// (:120-133) -- need PatchRoom's patch array, see the header note.
	bool canPlaceWater(const spd::game::com::watabou::utils::Point& p) const override;
	bool canPlaceGrass(const spd::game::com::watabou::utils::Point& p) const override;
	bool canPlaceTrap(const spd::game::com::watabou::utils::Point& p) const override;

	// Java: @Override public void paint(Level level) (:68-118)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java's PatchRoom template hooks (:46-66). They are plain methods here
	// because PatchRoom is not ported yet; they keep Java's bodies so the
	// eventual PatchRoom base can adopt them unchanged.
	float fill();
	int clustering();
	bool ensurePath();
	bool cleanEdges();

	// Java's PatchRoom.setupPatch(Level) (:40-92) -- loud fallback.
	void setupPatch(Level& level);

	// Java's PatchRoom.xyToPatchCoords(int, int) (:136-138).
	int xyToPatchCoords(int x, int y) const;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
