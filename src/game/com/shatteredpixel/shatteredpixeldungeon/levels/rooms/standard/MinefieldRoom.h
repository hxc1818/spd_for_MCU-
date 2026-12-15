// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.MinefieldRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/MinefieldRoom.java (98 lines)
//
// WHAT THIS IS: an open room seeded with explosive traps. The trap count is
// sqrt(room area) adjusted by the size category, embers are scattered around
// each mine, and a trinket-dependent chance reveals some of them.
//
// UNPORTED DEPENDENCIES (documented at their call sites)
//   * TrapMechanism (trinket) is not ported: with no trinket equipped Java's
//     revealHiddenTrapChance() is exactly 0f, so the port uses 0f.
//   * Level::setTrap() is not ported; its ported part is inlined in the .cpp
//     using Level::traps and Trap::set().
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// StandardRoom's DeferSizeCat tag and calls setSizeCat() once (StandardRoom.h).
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

class MinefieldRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"MinefieldRoom";

	MinefieldRoom();

	// Java: @Override public float[] sizeCatProbs() (:36-39)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean canMerge(Level l, Room other, Point p,
	//                                          int mergeTerrain) (:41-45)
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	// Java: @Override public void paint(Level level) (:47-97)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
