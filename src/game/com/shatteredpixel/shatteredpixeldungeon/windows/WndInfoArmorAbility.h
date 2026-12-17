// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoArmorAbility
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndInfoArmorAbility.java
//
// WHAT THIS IS: the armor-ability description window. It is a
// WndTitledMessage with a HeroIcon title and the ability description; Java
// then appends the tier-4 talent pane and shrinks the target height by 40.
//
// PORT NOTES
//   * The tier-4 talent pane is the real TalentsPane::TalentTierPane
//     (TalentButton::Mode::INFO), fed by Talent::initArmorTalents(ability,
//     list); `Ratmogrify.useRatroicEnergy` is set from the ability's exact
//     binary class name (no RTTI).
//   * `cls` is unused by the Java constructor itself (the pane reads the
//     ability), kept for signature fidelity.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndInfoArmorAbility : public WndTitledMessage {
public:
	// Java: public WndInfoArmorAbility(HeroClass cls, ArmorAbility ability)
	WndInfoArmorAbility(actors::hero::HeroClass cls,
	                    actors::hero::abilities::ArmorAbility& ability);

protected:
	float targetHeight() override;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
