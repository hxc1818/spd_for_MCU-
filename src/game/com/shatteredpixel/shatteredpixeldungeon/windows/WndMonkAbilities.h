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
//   * Targeting abilities start the real cell selector
//     (GameScene::selectCell); the listener holds the ability pointer because
//     the window is hidden before the selection completes.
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
