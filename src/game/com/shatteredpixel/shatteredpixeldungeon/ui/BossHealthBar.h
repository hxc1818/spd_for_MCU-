// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.BossHealthBar (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   BossHealthBar.java
//
// WHAT THIS IS: the boss HP widget at the top of the screen: the boss bar
// frame, shield/HP/incoming-DOT overlays, an HP text, an info button, the
// boss's buff icons, a skull portrait and a blood emitter while the boss is
// bleeding.
//
// PORT NOTES / SEAMS
//   * boss is `spd::Ref<Mob>` instead of Java's raw static reference: the
//     level owns the mob, and the Ref is how the port keeps it alive across
//     the assignBoss() callbacks (same ownership decision as Level::mobs).
//   * Assets.Interfaces.BOSSHP resolves through UiAtlas (Texture::get with a
//     retry); without the HAL asset loader a neutral placeholder with the real
//     128x64 atlas dimensions keeps every frame rectangle Java-exact (same
//     policy as Icons).
//   * The skull is the boss's sprite, like Java (`skull = boss.sprite()`):
//     Mob::newSprite() creates a fresh instance from Mob.cpp's sprite
//     registry. When the boss's spriteClass has no C++ sprite yet, the small
//     atlas frame is kept as the documented fallback.
//   * WndInfoMob is ported: the boss info button opens it for the assigned
//     boss.
//   * ShatteredPixelDungeon.runOnRenderThread has no counterpart in the
//     single-threaded port; the callbacks run inline (documented at the call).
//   * The info button's hover text is the boss's name, resolved through
//     Mob::messageClass() (Char::name() alone uses the base Char chain); it
//     overrides Button's virtual hover hook.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace mobs {
class Mob;
}
}  // namespace actors

namespace ui {

class BossHealthBar : public watabou::noosa::ui::Component {
public:
	// Java's implicit constructor (Component's createChildren runs in Java).
	BossHealthBar();

	// makeRef + init().
	static spd::Ref<BossHealthBar> create();

	// Java: @Override public synchronized void destroy() (:69-74)
	void destroy() override;
	// Java: @Override public void update() (:177-231)
	void update() override;

	// Java: public static void assignBoss( Mob boss ) (:233-235)
	static void assignBoss(const spd::Ref<actors::mobs::Mob>& boss);
	// Java: public static void assignBoss( Mob boss, boolean forceSpriteRefresh )
	// (:237-282)
	static void assignBoss(const spd::Ref<actors::mobs::Mob>& boss,
	                       bool forceSpriteRefresh);

	// Java: public static boolean isAssigned() (:284-286)
	static bool isAssigned();

	// Java: public static void bleed( boolean value ) (:288-290)
	static void bleed(bool value);
	// Java: public static boolean isBleeding() (:292-294)
	static bool isBleeding();

	// Port-only test view (Java keeps these Images private): the bar, the
	// shield/HP/DOT overlays and the skull, so a HUD test can pin their
	// interfaces/boss_hp.png source frames without RTTI (the StatusPane::bars
	// precedent).
	struct Frames {
		spd::Ref<watabou::noosa::Image> bar;
		spd::Ref<watabou::noosa::Image> shield;
		spd::Ref<watabou::noosa::Image> hp;
		spd::Ref<watabou::noosa::Image> dot;
		spd::Ref<watabou::noosa::Image> skull;
	};
	Frames frames() const;

protected:
	// Java: @Override protected void createChildren() (:76-139)
	void createChildren() override;
	// Java: @Override protected void layout() (:141-175)
	void layout() override;

private:
	// Java's anonymous Button in createChildren() (:101-117).
	class BossInfoButton;

	// Java: private Image bar; shieldHP; hp; Dot; BitmapText hpText;
	// Button bossInfo; BuffIndicator buffs; Image skull; Emitter blood;
	// (:41-54)
	spd::Ref<watabou::noosa::Image> bar;
	spd::Ref<watabou::noosa::Image> shieldHP;
	spd::Ref<watabou::noosa::Image> hp;
	spd::Ref<watabou::noosa::Image> Dot;
	spd::Ref<watabou::noosa::BitmapText> hpText;
	spd::Ref<Button> bossInfo;
	spd::Ref<BuffIndicator> buffs;
	spd::Ref<watabou::noosa::Image> skull;
	spd::Ref<watabou::noosa::particles::Emitter> blood;

	// Java: private static Mob boss; (:51)
	static spd::Ref<actors::mobs::Mob> boss;

	// Java: private static BossHealthBar instance; (:58)
	static BossHealthBar* instance;
	// Java: private static boolean bleeding; (:59)
	static bool bleeding;

	// Java: private boolean large; (:61)
	bool large = false;

	bool initialized_ = false;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
