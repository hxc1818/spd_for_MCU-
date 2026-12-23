// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndClericSpells
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndClericSpells.java
//
// WHAT THIS IS: the Cleric's spell picker / spell info window. It shows a
// title (HolyTome sprite or INFO icon), a toggle button between cast and info
// modes, a description, then one row of 20 px spell buttons per talent tier,
// with separators between tiers.
//
// PORT NOTES / SEAMS
//   * QuickSlotButton and RightClickMenu are ported: the right-click menu is
//     built and useTargeting() is called, and the "no_spell" warning goes
//     through the ported GLog.
//   * HeroIcon(ClericSpell) is blocked, but ClericSpell::icon() is ported, so
//     the button uses HeroIcon(spell.icon()) -- the same frame id.
//   * IconButton::hoverText() feeds Button's Tooltip hook (Tooltip is
//     ported).
//   * Java hides the button before acting; the port acts first and hides last
//     (the WndOptions.cpp rule), because hide() destroys the button.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/noosa/NinePatch.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndClericSpells : public ui::Window {
public:
	// Java: protected static final int WIDTH = 120;
	static constexpr int WIDTH = 120;
	// Java: public static int BTN_SIZE = 20;
	inline static int BTN_SIZE = 20;

	// Java: public WndClericSpells(HolyTome tome, Hero cleric, boolean info)
	WndClericSpells(items::artifacts::HolyTome& tome,
	                actors::hero::Hero& cleric, bool info);

	// Java: public class SpellButton extends IconButton (inner, non-static).
	class SpellButton : public ui::IconButton {
	public:
		SpellButton(WndClericSpells* parent,
		            actors::hero::spells::ClericSpell& spell,
		            items::artifacts::HolyTome& tome, bool info);

	protected:
		void onPointerDown() override;
		void onPointerUp() override;
		void layout() override;
		void onClick() override;
		bool onLongClick() override;
		void onRightClick() override;

	private:
		// Shared by onClick() and the right-click menu's cast entry.
		void castSpell();
		void showSpellInfo();
		void quickCast();
		WndClericSpells* parent_;
		actors::hero::spells::ClericSpell* spell_;
		items::artifacts::HolyTome* tome_;
		bool info_;
		spd::Ref<watabou::noosa::NinePatch> bg_;
	};
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
