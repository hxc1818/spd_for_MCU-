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
//   * ui::ItemButton, WndBag and WndInfoItem ARE ported. WndReforge builds the
//     two item buttons and opens the real WndBag selector; GameScene's
//     selectItem() itself is not ported, so the WndBag fallback path
//     (WndBag::getBag + GameScene::show) is inlined.
//   * ui::GameLog, Sample and Item::evoke() ARE ported: the pickaxe message and
//     the EVOKE call are wired. Assets::Sounds declares the paths, but the HAL
//     has no sample-loading entry point and Sample::play() takes a numeric id,
//     so a placeholder id is played.
//   * WndReforge applies Java's good-enchant/glyph upgrade, the Armor
//     BrokenSeal drop and the badge validation; the MissileWeapon
//     UpgradedSetTracker branch refuses loudly because its tracker is an
//     unported stub in MissileWeapon.h.
//   * CharSprite/BlacksmithSprite ARE ported, but Mob::sprite() is still a loud
//     refusal (no sprite factory) and Char::sprite is a raw pointer while
//     IconTitle::icon takes an owning Ref<Image>; the IconTitle keeps the text
//     half.
//   * The troll's name comes through the Messages class chain built from
//     troll.javaClassName(): Char::name() exists but walks the base
//     Object->Actor->Char chain, which cannot resolve Blacksmith's name.
//   * Java's anonymous WndOptions bodies become the file-local
//     LambdaOptions helper (a port-only convenience).
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Blacksmith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemButton.h"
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

		spd::Ref<ui::ItemButton> btnPressed;
		spd::Ref<ui::ItemButton> btnItem1;
		spd::Ref<ui::ItemButton> btnItem2;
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
