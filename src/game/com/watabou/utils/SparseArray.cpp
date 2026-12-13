// SPD C++17 port -- com.watabou.utils.SparseArray (SPN v4.0.3). See SparseArray.h.
//
// SparseArray is a header-only template (it must be, to be instantiated for
// Heap/Plant/Trap/Item/ArrayList<Item>/...). This TU instantiates the element
// types the game is known to use, which is what actually compiles the template:
// a template header with zero instantiations is never checked by the compiler.
#include "game/com/watabou/utils/SparseArray.h"

#include <cstdint>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

// An identity-carrying element (the typical case: Level.heaps is
// SparseArray<Ref<Heap>> once the item classes are ported) and a value element
// (Statistics.floorsExplored is SparseArray<Float>, i.e. float here).
template class SparseArray<spd::Ref<int>>;
template class SparseArray<float>;
template class SparseArray<int32_t>;
template class SparseArray<spd::ArrayList<int32_t>>;

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
