// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoPlant.
// See WndInfoPlant.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoPlant.h"

#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

WndInfoPlant::WndInfoPlant(plants::Plant& plant)
    // TODO: Java's icon is TerrainFeaturesTilemap.tile(plant.pos,
    // Dungeon.level.map[plant.pos]); TerrainFeaturesTilemap is not ported.
    : WndTitledMessage(
          messages::Messages::titleCase(plant.name()).str(),
          plant.desc().str()) {}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
