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
//   * StatsTab uses the real IconTitle with HeroSprite::avatar(), StatusPane's
//     talent-blink reset is wired, and buff clicks open the real WndInfoBuff.
//   * TalentsPane/TalentButton are ported, but TalentsPane's constructor
//     asserts a live hero (Java would NPE): the Talents tab builds its pane
//     only when Dungeon.hero exists, which is also what keeps this window
//     constructible on the title screen and in the headless test.
//   * PixelScene::renderTextBlock returns BitmapText in this tree;
//     ui::RenderedTextBlock is used directly where token layout is needed.
//   * Java overrides Window.onSignal for the HERO_INFO key; Window has no
//     virtual onSignal in the port, so WndHero registers its own key listener
//     (the WndTabbed tab-listener pattern).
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
	// Java binary name (SPD_REGISTER_WINDOW / makeRestorableWindow key).
	static constexpr const char* JAVA_NAME =
	    "com.shatteredpixel.shatteredpixeldungeon.windows.WndHero";

	WndHero();
	~WndHero() override;

	void destroy() override;

	// Java: @Override public void offset( int xOffset, int yOffset ).
	void offset(int xOffset, int yOffset);

	// Java: public static int lastIdx = 0;
	static int lastIdx;

private:
	class StatsTab;
	class TalentsTab;
	class BuffsTab;
	class InfoKeyListener;

	static constexpr int WIDTH = 120;
	static constexpr int HEIGHT = 120;

	spd::Ref<watabou::input::KeyEvent::Listener> infoListener_;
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
