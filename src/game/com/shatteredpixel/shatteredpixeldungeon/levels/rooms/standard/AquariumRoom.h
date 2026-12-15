// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.AquariumRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/AquariumRoom.java (80 lines)
//
// WHAT THIS IS: a nested-square water arena. Four Painter fills make a wall
// ring, a plain floor ring, a special-floor ring and a water pool; then
// (minDim-4)/3 piranhas are dropped on random water tiles that hold no mob.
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

class AquariumRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"AquariumRoom";

	AquariumRoom();

	// Java: @Override public int minWidth()/minHeight() (:32-40)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:42-45)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean canPlaceItem(Point p, Level l) (:47-50)
	bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                  Level& l) const override;

	// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
	// (:52-55)
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;

	// Java: @Override public void paint(Level level) (:57-78)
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
