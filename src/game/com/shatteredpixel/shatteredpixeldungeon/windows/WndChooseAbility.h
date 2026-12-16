// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndChooseAbility
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndChooseAbility.java
//
// WHAT THIS IS: the armor-ability picker -- an IconTitle for the crown/armor,
// a shuffle button (with the random-victory pulse), the explanatory body,
// one button per class armor ability, and cancel.
//
// PORT NOTES / SEAMS
//   * SEAM: HeroClass::armorAbilities() is not ported, so the ability-button
//     loop is a TODO and the shuffle confirmation cannot pick an ability.
//     Everything else (title, body, cancel, button geometry) is real.
//   * SEAM: HeroIcon(ArmorAbility) exists; WndInfoArmorAbility is ported in
//     this batch.
//   * IconButton::hoverText() has no C++ counterpart in the ported Button, so
//     that override is a documented omission.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KingsCrown.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndChooseAbility : public ui::Window {
public:
	// Java: private static final int WIDTH = 130; private static final float GAP = 2;
	static constexpr int WIDTH = 130;
	static constexpr float GAP = 2.0f;

	// Java: public WndChooseAbility(final KingsCrown crown,
	//                                final Armor armor, final Hero hero)
	// `crown` and `armor` may be null (Java allows exactly one to be set).
	WndChooseAbility(items::KingsCrown* crown, items::armor::Armor* armor,
	                 actors::hero::Hero& hero);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
