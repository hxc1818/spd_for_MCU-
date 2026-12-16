// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndHero (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndHero.java
//
// WHAT THIS IS: the hero-info window -- three tabs: Stats (class/level title,
// STR/health/exp, gold/depth/seed lines), Talents and Buffs.
//
// PORT NOTES / SEAMS
//   * IconTitle is not ported: the title text is drawn through
//     WndTitledMessage's TextTitleBar, without the hero avatar.
//   * TalentsPane/TalentButton are not ported: the Talents tab keeps Java's
//     structure but its pane is a documented TODO.
//   * ui.StatusPane is not ported (the talent-blink reset is skipped).
//   * WndInfoBuff is not ported: clicking a buff slot stops at a TODO.
//   * RenderedTextBlock is replaced by BitmapText.
//   * Java overrides Window.onSignal for the HERO_INFO key; the port's Window
//     owns a private key listener, so the shortcut is not overridable (TODO).
//   * WndHero::offset SHADOWS the non-virtual Window::offset; it re-lays out
//     the talent and buff tabs exactly like Java.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTabbed.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndHero : public WndTabbed {
public:
	WndHero();

	// Java: @Override public void offset( int xOffset, int yOffset ).
	void offset(int xOffset, int yOffset);

	// Java: public static int lastIdx = 0;
	static int lastIdx;

private:
	class StatsTab;
	class TalentsTab;
	class BuffsTab;

	static constexpr int WIDTH = 120;
	static constexpr int HEIGHT = 120;

	spd::Ref<StatsTab> stats;
	spd::Ref<TalentsTab> talents;
	spd::Ref<BuffsTab> buffs;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
