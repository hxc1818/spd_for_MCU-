// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.
// PerimeterRoom (SPN v4.0.3)
//
// Faithful port of the Java class: tunnels along the room's perimeter,
// connecting doors by the shortest perimeter path. Base of WalkwayRoom.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/connection/ConnectionRoom.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace connection {

class PerimeterRoom : public ConnectionRoom {
public:
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection."
		"PerimeterRoom";

	void paint(Level& level) override;

	// Java: public static void fillPerimiterPaths( Level l, Room r, int floor )
	static void fillPerimiterPaths(Level& l, Room& r, int floor);

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	static int spaceBetween(int a, int b);
	static int distanceBetweenPoints(Room& r,
	                                 const spd::game::com::watabou::utils::Point& a,
	                                 const spd::game::com::watabou::utils::Point& b);
	static void fillBetweenPoints(Level& level, Room& r,
	                              const spd::game::com::watabou::utils::Point& from,
	                              const spd::game::com::watabou::utils::Point& to,
	                              int floor);

	// Java: private static Point[] corners;
	static bool cornersValid;
	static spd::game::com::watabou::utils::Point corners[4];
};

}  // namespace connection
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
