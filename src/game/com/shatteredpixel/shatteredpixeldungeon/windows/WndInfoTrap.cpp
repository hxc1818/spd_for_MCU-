// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoTrap.
// See WndInfoTrap.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoTrap.h"

#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

WndInfoTrap::WndInfoTrap(levels::traps::Trap& trap)
    // TODO: Java's icon is TerrainFeaturesTilemap.tile(trap.pos,
    // Dungeon.level.map[trap.pos]); TerrainFeaturesTilemap is not ported.
    : WndTitledMessage(messages::Messages::titleCase(trap.name()).str(),
                       trap.desc().str()) {}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
