// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoPlant (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndInfoPlant.java
//
// WHAT THIS IS: the plant inspection window -- a titled message with the
// plant's title-cased name and its description.
//
// PORT NOTES / SEAMS
//   * Java passes TerrainFeaturesTilemap.tile(plant.pos, Dungeon.level.map[...])
//     as the icon. TerrainFeaturesTilemap is not ported, so the icon is
//     dropped (the WndTitledMessage text path) with a TODO at the call site.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndInfoPlant : public WndTitledMessage {
public:
	explicit WndInfoPlant(plants::Plant& plant);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
