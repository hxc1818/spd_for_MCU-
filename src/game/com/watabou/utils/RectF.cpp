// SPD C++17 port -- com.watabou.utils.RectF (SPN v4.0.3). See RectF.h.
//
// Header-only; this TU is the standalone-compilation proof for RectF.h and pins
// the "every field is float, nothing is double" invariant that the determinism
// doc requires.
#include "game/com/watabou/utils/RectF.h"

#include <type_traits>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

static_assert(std::is_trivially_copyable<RectF>::value,
              "RectF must stay trivially copyable (Java value semantics)");
static_assert(sizeof(RectF) == 4 * sizeof(float),
              "RectF must be exactly four floats - no double, no hidden members");

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
