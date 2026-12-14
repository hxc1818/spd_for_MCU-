// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.builders.LineBuilder
// (SPN v4.0.3)
//
// Faithful port of the Java class: a RegularBuilder that lays the main path
// out along one direction with pathVariance jitter.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/RegularBuilder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace builders {

class LineBuilder : public RegularBuilder {
public:
	LineBuilder() = default;
	~LineBuilder() override = default;

	bool build(RoomList& rooms) override;
};

}  // namespace builders
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
