// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndChooseSubclass
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndChooseSubclass.java
//
// WHAT THIS IS: the subclass picker opened by Tengu's Mask -- an IconTitle for
// the mask, a shuffle button (with the random-victory pulse), the explanatory
// message, one button per subclass with an info button, and cancel.
//
// PORT NOTES / SEAMS
//   * SEAM: WndInfoSubclass belongs to the other windows batch and is not in
//     this tree yet; both info paths are TODOs.
//   * SEAM: HeroIcon(HeroSubClass) is blocked (HeroSubClass::icon() is not
//     ported), so the confirmation WndOptions has a null icon; WndOptions'
//     IconTitle seam already drops icons.
//   * IconButton::hoverText() has no C++ counterpart, documented omission.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/TengusMask.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndChooseSubclass : public ui::Window {
public:
	// Java: private static final int WIDTH = 130; GAP = 2;
	static constexpr int WIDTH = 130;
	static constexpr float GAP = 2.0f;

	// Java: public WndChooseSubclass(final TengusMask tome, final Hero hero)
	WndChooseSubclass(items::TengusMask& tome, actors::hero::Hero& hero);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
