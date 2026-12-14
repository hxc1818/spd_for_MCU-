// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.
// WalkwayRoom (SPN v4.0.3)
//
// Faithful port: a PerimeterRoom over chasm, cutting chasm between adjacent
// bridge-like rooms.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/PerimeterRoom.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace connection {

class WalkwayRoom : public PerimeterRoom {
public:
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection."
		"WalkwayRoom";

	void paint(Level& level) override;
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace connection
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
