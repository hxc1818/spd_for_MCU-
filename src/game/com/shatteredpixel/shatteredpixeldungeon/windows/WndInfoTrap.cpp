// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoTrap.
// See WndInfoTrap.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoTrap.h"

#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/TerrainFeaturesTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

WndInfoTrap::WndInfoTrap(levels::traps::Trap& trap)
    // Java's icon is TerrainFeaturesTilemap.tile(trap.pos,
    // Dungeon.level.map[trap.pos]). For a trap cell getTileVisual's trap
    // branch returns exactly the trap's colour/shape frame, so getTrapVisual()
    // is the same image and does not need a live level/tilemap instance (the
    // static helper lazily creates the texture-only one).
    : WndTitledMessage(tiles::TerrainFeaturesTilemap::getTrapVisual(trap),
                       messages::Messages::titleCase(trap.name()).str(),
                       trap.desc().str()) {}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
