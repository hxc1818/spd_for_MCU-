// SPD C++17 port -- com.watabou.utils.Point (SPN v4.0.3). See Point.h.
//
// Point is a header-only value type: every Java method is small enough to
// inline and there is no state beyond x/y. This translation unit exists so the
// file pairing (`Point.java` <-> `Point.h` + `Point.cpp`) holds for the
// coverage checker, and its real job is to be the *standalone-TU test* for
// Point.h: including it as the only include here proves the header has every
// dependency it needs (`<cmath>` for std::sqrt, `<cstdint>` for int32_t).
#include "game/com/watabou/utils/Point.h"

#include <type_traits>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

// Java's Point is a plain mutable struct with no identity, so the C++ type must
// stay trivially copyable: that is what makes `clone()` a plain copy and what
// lets Point be stored by value in ArrayList<Point> / HashMap keys.
static_assert(std::is_trivially_copyable<Point>::value,
              "Point must stay trivially copyable (Java value semantics)");
static_assert(sizeof(Point) == 2 * sizeof(int),
              "Point must be exactly two ints, no padding, no hidden state");

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
