// SPD C++17 port -- com.watabou.utils.Rect (SPN v4.0.3). See Rect.h.
//
// Rect is header-only (all methods are a handful of int operations). This TU is
// the standalone-compilation proof for Rect.h and pins the value-semantics
// invariants that the rest of the port relies on.
#include "game/com/watabou/utils/Rect.h"

#include <type_traits>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

static_assert(std::is_trivially_copyable<Rect>::value,
              "Rect must stay trivially copyable (Java value semantics)");
static_assert(sizeof(Rect) == 4 * sizeof(int),
              "Rect must be exactly four ints (left, top, right, bottom)");

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
