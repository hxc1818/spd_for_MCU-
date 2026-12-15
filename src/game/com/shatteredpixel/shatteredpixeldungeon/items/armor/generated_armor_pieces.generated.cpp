// SPD-MCU -- umbrella TU for the hand-ported concrete armour pieces
// (SPN v4.0.3). The classes are defined next to their own headers now, so
// this TU only keeps the umbrella header compiled.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/generated_armor_pieces.generated.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {

// Deliberately empty: every armour piece is defined in its own .cpp, and the
// umbrella header forwards to them. Nothing may be defined here twice.

}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
