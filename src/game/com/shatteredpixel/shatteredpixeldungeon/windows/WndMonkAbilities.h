// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndMonkAbilities
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndMonkAbilities.java
//
// WHAT THIS IS: the Monk's ability list -- a title and one multiline, left
// justified RedButton per unarmed ability (name, energy cost, description).
// Each button is enabled only when the MonkEnergy buff says the ability is
// usable, and runs the ability when clicked.
//
// PORT NOTES / SEAMS
//   * RenderedTextBlock is replaced by BitmapText.
//   * CellSelector is not ported: for an ability with a targeting prompt the
//     port records the pending ability and closes the window, but cannot start
//     cell selection yet (TODO).
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MonkEnergy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndMonkAbilities : public ui::Window {
public:
	explicit WndMonkAbilities(actors::buffs::MonkEnergy& energyBuff);

private:
	// Java: MonkEnergy.MonkAbility abilityBeingUsed;
	actors::buffs::MonkEnergy::MonkAbility* abilityBeingUsed = nullptr;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
