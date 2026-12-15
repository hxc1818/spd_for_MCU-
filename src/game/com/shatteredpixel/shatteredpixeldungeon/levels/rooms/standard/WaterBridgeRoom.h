// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.WaterBridgeRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/WaterBridgeRoom.java (42 lines)
//
// WHAT THIS IS: the concrete StandardBridgeRoom whose space strip is water and
// whose bridge is special floor. It refuses extra water placement (the strip is
// already the room's water).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardBridgeRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class WaterBridgeRoom : public StandardBridgeRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"WaterBridgeRoom";

	// Java: @Override public boolean canPlaceWater(Point p) (:38-40)
	bool canPlaceWater(const spd::game::com::watabou::utils::Point& p)
		const override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: protected int maxBridgeWidth(int roomDimension) (:29-31)
	int maxBridgeWidth(int roomDimension) override;

	// Java: protected int spaceTile() (:33-35)
	int spaceTile() override;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
