// SPD C++17 port -- com.watabou.utils.PointF (SPN v4.0.3). See PointF.h.
//
// Header-only value type; this TU pins the float constants in one object file
// and serves as PointF.h's standalone-compilation check.
#include "game/com/watabou/utils/PointF.h"

#include <type_traits>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

// Java fields are `float`; the C++ type must not accidentally become double or
// gain hidden members, because callers take sizeof/serialise by hand.
static_assert(std::is_trivially_copyable<PointF>::value,
              "PointF must stay trivially copyable (Java value semantics)");
static_assert(sizeof(PointF) == 2 * sizeof(float),
              "PointF must be exactly two floats");

// Out-of-line definitions so the constants have one address in the program
// (C++17 makes constexpr static members implicitly inline, but defining them
// here keeps the symbol visible to a debugger and matches the Java static
// fields having storage).
constexpr float PointF::PI;
constexpr float PointF::PI2;
constexpr float PointF::G2R;

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
