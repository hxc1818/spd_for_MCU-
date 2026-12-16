// Explicit instantiations that make the template body actually compile.
//
// SparseArray.h is a template: without an explicit instantiation the compiler
// never checks most of its body, which is how a template can be "written" and
// still not compile. The instantiations below cover every element type the game
// is known to use. missingAssert() is defined in the header, so an unlisted
// element type still links.
#include "game/com/watabou/utils/SparseArray.h"

#include <cstdint>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

// Identity element type: Level.heaps / plants / traps, Actor.ids,
// TargetedCell.cells, FloatingText.stacks, Dungeon.droppedItems.
template class SparseArray<spd::Ref<int>>;

// Value element types: Statistics.floorsExplored is SparseArray<Float>, and
// Dungeon.droppedItems is SparseArray<ArrayList<Item>> in an earlier revision.
// jchar is Java's Character: ArabicUtils' shaping map is SparseArray<jchar>.
template class SparseArray<float>;
template class SparseArray<int32_t>;
template class SparseArray<char32_t>;
template class SparseArray<spd::ArrayList<int>>;

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
