// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CavesFissureRoom
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/
//   standard/CavesFissureRoom.java (324 lines)
//
// WHAT THIS IS: the caves fissure arena. It picks 2-4 random angles that are
// far enough from every door and from each other, carves a chasm line along
// each, optionally opens a chasm at the centre, then draws bridges over the
// chasms. The whole paint is retried until the door can reach every non-chasm
// tile (PathFinder), and the room degrades to a plain empty room when fewer
// than two lines could be placed.
//
// FLOAT DETAILS: Java's `(int)` casts go through spd::Math::toInt (saturating,
// NaN -> 0), and Java's float `% 1` is std::fmod on the float. The trig is done
// in double exactly like Math.cos/sin/atan, then narrowed to float.
//
// CONSTRUCTOR: sizeCatProbs() is overridden, so the constructor uses
// StandardRoom's DeferSizeCat tag and calls setSizeCat() once -- Java's
// virtual instance initialiser consumes exactly one draw (StandardRoom.h).
#pragma once

#include <array>

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

class CavesFissureRoom : public StandardRoom {
public:
	// Dotted Java name, shared with the save registry.
	static constexpr const char* JAVA_CLASS_NAME =
		"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		"CavesFissureRoom";

	// Java: private static final double A = 180 / Math.PI; (:310)
	static constexpr double A = 180.0 / 3.14159265358979323846;

	CavesFissureRoom();

protected:
	// Forwards StandardRoom's deferred size-category tag so a subclass
	// that overrides sizeCatProbs() gets Java's single draw with its own
	// table instead of this class's.
	using DeferSizeCat = StandardRoom::DeferSizeCat;
	explicit CavesFissureRoom(DeferSizeCat tag) : StandardRoom(tag) {}

public:

	// Java: @Override public int minWidth()/minHeight() (:37-45)
	int minWidth() const override;
	int minHeight() const override;

	// Java: @Override public float[] sizeCatProbs() (:47-50)
	std::array<float, 3> sizeCatProbs() const override;

	// Java: @Override public boolean canMerge(Level l, Room other, Point p,
	//                                          int mergeTerrain) (:52-60)
	bool canMerge(Level& l, Room& other,
	              const spd::game::com::watabou::utils::Point& p,
	              int mergeTerrain) override;

	// Java: @Override public boolean canPlaceItem/Character(Point p, Level l)
	// (:62-70)
	bool canPlaceItem(const spd::game::com::watabou::utils::Point& p,
	                  Level& l) const override;
	bool canPlaceCharacter(const spd::game::com::watabou::utils::Point& p,
	                       Level& l) const override;

	// Java: @Override public void paint(Level level) (:72-241)
	void paint(Level& level) override;

	// Registry identity.
	const char* javaClassName() const override;

protected:
	// Java: protected static float angleBetweenPoints(PointF from, PointF to)
	// (:312-318)
	static float angleBetweenPoints(
		const spd::game::com::watabou::utils::PointF& from,
		const spd::game::com::watabou::utils::PointF& to);

	// Java: protected int xyToRoomCoords(int x, int y) (:320-322)
	int xyToRoomCoords(int x, int y) const;

private:
	// Java: private void buildBridge(Level level, float fisssureAngle,
	//                                PointF center, int centerMargin)
	// (:243-308)
	void buildBridge(Level& level, float fissureAngle,
	                 const spd::game::com::watabou::utils::PointF& center,
	                 int centerMargin);
};

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
