// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.SewerPipeRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/SewerPipeRoom.java (322 lines)
//
// WHAT THIS IS: a standard room painted as a network of water pipes. One or two
// doors (when the second is a normal-size room) are joined through the room
// centre; otherwise the doors are chained by the shortest pairwise path. It
// also knows how to refuse connections next to corners and to weld two
// SewerPipeRooms' doors together.
#pragma once

#include <array>
#include <optional>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class SewerPipeRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"SewerPipeRoom";

	SewerPipeRoom();

	// Java: @Override public int minWidth()/minHeight() (:40-47)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:50-52)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean canMerge(...) (:55-57)
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	// Java: @Override public boolean canConnect(Point p) (:60-63).
	// C++ SHADOW, NOT AN OVERRIDE: Room::canConnect(Point) is non-virtual in the
	// port (Room.h), so this hides it. Direct calls on a SewerPipeRoom dispatch
	// here; a call through Room& would not, exactly like Mimic::beckon.
	bool canConnect(const spd::game::com::watabou::utils::Point& p) const;

	// Java: @Override public void paint(Level level) (:66-205)
	void paint(Level& level) override;

	// Java: @Override public boolean canPlaceWater(Point p) (:216-218)
	bool canPlaceWater(const spd::game::com::watabou::utils::Point& p)
		const override;

	// Registry identity.
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: protected Rect getConnectionSpace() (:209-213)
	virtual spd::game::com::watabou::utils::Rect getConnectionSpace();

	// Java: protected final Point getDoorCenter() (:221-236)
	spd::game::com::watabou::utils::Point getDoorCenter();

private:
	// Java: private int spaceBetween(int a, int b) (:238-240)
	int spaceBetween(int a, int b) const;

	// Java: private int distanceBetweenPoints(Point a, Point b) (:243-260)
	int distanceBetweenPoints(const spd::game::com::watabou::utils::Point& a,
	                          const spd::game::com::watabou::utils::Point& b)
		const;

	// Java: private void fillBetweenPoints(Level level, Point from, Point to,
	//                                      int floor) (:265-320)
	void fillBetweenPoints(Level& level,
	                       const spd::game::com::watabou::utils::Point& from,
	                       const spd::game::com::watabou::utils::Point& to,
	                       int floor);

	// Java: private Point[] corners; (:262) -- null until first needed.
	std::optional<std::array<spd::game::com::watabou::utils::Point, 4>> corners;
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
