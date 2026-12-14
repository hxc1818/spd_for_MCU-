// SPD-MCU -- constants of
// com.shatteredpixel.shatteredpixeldungeon.mechanics.Ballistica (SPN v4.0.3).
//
// PARTIAL: only the collision-flag constants (:42-51) are ported. The
// trajectory class itself (path building, collision scanning) is not: no
// caller in this build casts a bolt, and Wand's targeting path is a documented
// stub. The flags are data -- Wand::collisionProperties stores one -- so they
// keep their Java names and values.
#pragma once

#include <cstdint>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace mechanics {

class Ballistica {
public:
	// Java (:42-45): parameters to specify the colliding cell.
	static constexpr int32_t STOP_TARGET = 1;
	static constexpr int32_t STOP_CHARS = 2;
	static constexpr int32_t STOP_SOLID = 4;
	static constexpr int32_t IGNORE_SOFT_SOLID = 8;

	// Java (:47-51).
	static constexpr int32_t PROJECTILE = STOP_TARGET | STOP_CHARS | STOP_SOLID;
	static constexpr int32_t MAGIC_BOLT = STOP_CHARS | STOP_SOLID;
	static constexpr int32_t WONT_STOP = 0;
};

}  // namespace mechanics
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
