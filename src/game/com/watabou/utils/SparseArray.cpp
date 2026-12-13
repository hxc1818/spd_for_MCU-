// Out-of-line definition for the fatal "value-type key miss" path, and the
// explicit instantiations that make the template body actually compile.
//
// SparseArray.h is a template: without an explicit instantiation the compiler
// never checks most of its body, which is how a template can be "written" and
// still not compile. The instantiations below cover every element type the game
// is known to use.
#include "game/com/watabou/utils/SparseArray.h"

#include <cstdint>

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

namespace {
// NOTE: no `typeid(T).name()` -- RTTI is compiled out (-fno-rtti) on every
// target, so the element type cannot be named at runtime. The message is
// static and points at the rule instead.
void reportValueMiss() {
	throwJavaException("NullPointerException",
	                   "SparseArray::get miss on a value element type: this type "
	                   "cannot hold Java's null. Use get(key, default), "
	                   "containsKey or find() instead.");
}
}  // namespace

template <class T>
void SparseArray<T>::missingAssert() {
	reportValueMiss();
}

// Identity element type: Level.heaps / plants / traps, Actor.ids,
// TargetedCell.cells, FloatingText.stacks, Dungeon.droppedItems.
template class SparseArray<spd::Ref<int>>;

// Value element types: Statistics.floorsExplored is SparseArray<Float>, and
// Dungeon.droppedItems is SparseArray<ArrayList<Item>> in an earlier revision.
template class SparseArray<float>;
template class SparseArray<int32_t>;
template class SparseArray<spd::ArrayList<int>>;

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
