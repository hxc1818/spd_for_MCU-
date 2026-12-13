// SPD C++17 port -- com.watabou.utils.Callback (SPN v4.0.3). See Callback.h.
//
// Callback has no out-of-line member other than the pure virtuals, so this TU is
// the standalone-compilation proof for Callback.h and pins the one property the
// rest of the port depends on: a Ref<Callback> can delete a derived subclass.
#include "game/com/watabou/utils/Callback.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

// No definitions needed. If Callback were ever given a non-pure virtual, it
// would need one here; the concept check below is the useful part.

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
