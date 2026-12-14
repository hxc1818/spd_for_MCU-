// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.builders.BranchesBuilder
// (SPN v4.0.3)
//
// Faithful port of the Java class: a RegularBuilder that creates only
// branches, angling each toward the entrance.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/builders/RegularBuilder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace builders {

class BranchesBuilder : public RegularBuilder {
public:
	BranchesBuilder() = default;
	~BranchesBuilder() override = default;

	bool build(RoomList& rooms) override;

protected:
	float randomBranchAngle(rooms::Room& r) override;
};

}  // namespace builders
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
