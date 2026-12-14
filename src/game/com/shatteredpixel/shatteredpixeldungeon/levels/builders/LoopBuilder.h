// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.builders.LoopBuilder
// (SPN v4.0.3)
//
// Faithful port of the Java class: a RegularBuilder whose primary element is
// one core loop whose shape is a parametric curve. All curve math is kept in
// the Java types (double where Java is double, float where Java is float) so
// the RNG stream and the placement decisions match.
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

class LoopBuilder : public RegularBuilder {
public:
	LoopBuilder() = default;
	~LoopBuilder() override = default;

	LoopBuilder& setLoopShape(int exponent, float intensity, float offset);

	bool build(RoomList& rooms) override;

protected:
	float randomBranchAngle(rooms::Room& r) override;

private:
	float targetAngle(float percentAlong);
	double curveEquation(double x);

	int curveExponent = 0;
	float curveIntensity = 1.0f;
	float curveOffset = 0.0f;

	bool hasLoopCenter = false;
	spd::game::com::watabou::utils::PointF loopCenter;
};

}  // namespace builders
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
