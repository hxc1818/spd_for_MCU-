// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndBlacksmith
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndBlacksmith.java
//
// WHAT THIS IS: the troll blacksmith's main window -- a title, the favour
// prompt, and the stack of 6 px multiline RedButtons (pickaxe, reforge, harden,
// upgrade, smith, cash out) whose enabled state is driven by
// Blacksmith.Quest.favor and its per-service counters. The nested WndReforge
// and WndSmith windows are declared too.
//
// PORT NOTES / SEAMS
//   * SEAM: ItemButton and WndBag are not ported, so WndReforge's two item
//     slots and every item-selector flow are TODOs; both nested windows keep
//     their titles, messages and button geometry.
//   * SEAM: GLog, Sample and Item.evoke() are not ported; those lines are
//     TODOs and the surrounding state changes are real.
//   * The troll's name comes through the Messages class chain built from
//     troll.javaClassName(): Char::name() is not declared in the port.
//   * Java's anonymous WndOptions bodies become the file-local
//     LambdaOptions helper (a port-only convenience).
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Blacksmith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndBlacksmith : public ui::Window {
public:
	// Java: private static final int WIDTH_P = 120; WIDTH_L = 180; GAP = 2;
	static constexpr int WIDTH_P = 120;
	static constexpr int WIDTH_L = 180;
	static constexpr int GAP = 2;

	// Java: public WndBlacksmith( Blacksmith troll, Hero hero )
	WndBlacksmith(actors::mobs::npcs::Blacksmith& troll,
	              actors::hero::Hero& hero);

	// Java: protected static class WndReforge extends Window
	class WndReforge : public ui::Window {
	public:
		WndReforge(actors::mobs::npcs::Blacksmith& troll,
		           WndBlacksmith& wndParent);

	private:
		static constexpr int WIDTH = 120;
		static constexpr int BTN_SIZE = 32;
		static constexpr float GAP = 2.0f;
		static constexpr float BTN_GAP = 5.0f;

		spd::Ref<ui::RedButton> btnReforge;
	};

	// Java: public static class WndSmith extends Window
	class WndSmith : public ui::Window {
	public:
		WndSmith(actors::mobs::npcs::Blacksmith& troll,
		         actors::hero::Hero& hero);

		// Java: @Override public void onBackPressed() { /* do nothing */ }
		void onBackPressed() override;

	private:
		static constexpr int WIDTH = 128;
		static constexpr int BTN_SIZE = 28;
		static constexpr int BTN_GAP = 4;
		static constexpr int GAP = 2;
	};
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
