// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoPlant.
// See WndInfoPlant.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoPlant.h"

#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/TerrainFeaturesTilemap.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

WndInfoPlant::WndInfoPlant(plants::Plant& plant)
    // Java's icon is TerrainFeaturesTilemap.tile(plant.pos,
    // Dungeon.level.map[plant.pos]). For a plant cell getTileVisual's plant
    // branch returns exactly plant.image + 7*16, so getPlantVisual() is the
    // same image and does not need a live level/tilemap instance (the static
    // helper lazily creates the texture-only one).
    : WndTitledMessage(
          tiles::TerrainFeaturesTilemap::getPlantVisual(plant),
          messages::Messages::titleCase(plant.name()).str(),
          plant.desc().str()) {}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
