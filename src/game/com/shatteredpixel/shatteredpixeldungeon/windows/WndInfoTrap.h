// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoTrap (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndInfoTrap.java
//
// WHAT THIS IS: the trap inspection window -- a titled message with the
// trap's title-cased name and its description.
//
// PORT NOTES / SEAMS
//   * Java passes TerrainFeaturesTilemap.tile(trap.pos, Dungeon.level.map[...])
//     as the icon. TerrainFeaturesTilemap is not ported, so the icon is
//     dropped (the WndTitledMessage text path) with a TODO at the call site.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndInfoTrap : public WndTitledMessage {
public:
	explicit WndInfoTrap(levels::traps::Trap& trap);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
