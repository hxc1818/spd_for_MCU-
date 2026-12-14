// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.builders.FigureEightBuilder
// (SPN v4.0.3)
//
// Faithful port of the Java class: a RegularBuilder with two loops around a
// landmark room. Like LoopBuilder it keeps Java's float/double split so the
// curve and placement decisions match.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/RegularBuilder.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace builders {

class FigureEightBuilder : public RegularBuilder {
public:
	FigureEightBuilder() = default;
	~FigureEightBuilder() override = default;

	FigureEightBuilder& setLoopShape(int exponent, float intensity,
	                                 float offset);
	FigureEightBuilder& setLandmarkRoom(const RoomRef& room);

	bool build(RoomList& rooms) override;

protected:
	float randomBranchAngle(rooms::Room& r) override;

private:
	float targetAngle(float percentAlong);
	double curveEquation(double x);

	int curveExponent = 0;
	float curveIntensity = 1.0f;
	float curveOffset = 0.0f;

	RoomRef landmarkRoom;

	RoomList firstLoop;
	RoomList secondLoop;
	bool hasFirstLoopCenter = false;
	bool hasSecondLoopCenter = false;
	spd::game::com::watabou::utils::PointF firstLoopCenter;
	spd::game::com::watabou::utils::PointF secondLoopCenter;
};

}  // namespace builders
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
