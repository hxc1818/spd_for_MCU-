// SPD C++17 port -- com.watabou.utils.Signal (SPN v4.0.3). See Signal.h.
//
// Signal is header-only. This TU instantiates the element types the game is
// known to use today (GLog.update is Signal<String>; noosa's KeyEvent /
// PointerEvent / ScrollEvent are Signal<Ref<...>> and will be added by whoever
// ports noosa, in their own TU -- adding them here would need those headers and
// they are outside this worker's ownership). Explicit instantiation is what
// makes the compiler actually compile the template body.
#include "game/com/watabou/utils/Signal.h"

#include "compat/compat.h"
#include "compat/java_string.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

template class Signal<spd::String>;
template class Signal<int>;

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
