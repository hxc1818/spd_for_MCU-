// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.StatusPane
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/StatusPane.java
//
// WHAT THIS IS: the hero HUD strip -- avatar, health/shield/DOT bars, exp bar,
// level label, buff icons, compass, busy spinner and its circling timer arc --
// in the compact and the large (boss/landscape) variant.
//
// PORT NOTES
//   * Java's constructor builds every child directly (it does not use
//     createChildren()), so the C++ constructor does the same. Nothing here
//     dispatches to a virtual of StatusPane itself, so no init() phase is
//     needed.
//   * interfaces/status_pane.png resolves through UiAtlas (Texture::get with a
//     retry). Without the HAL asset loader a cached 128x128 placeholder Texture
//     (the real sheet size) keeps every source rect from the Java file exact.
//   * java.awt-free math: ColorMath::interpolate(p, {colors}) replaces Java's
//     int... varargs, GameMath::gate() is unchanged.
//   * BitmapText replaces the GL pixel font (PixelScene.pixelFont has no C++
//     counterpart); the call sites are otherwise Java's.
//   * windows.WndHero and windows.WndKeyBindings ARE ported: the avatar-info
//     buttons open WndHero, and hoverText() looks up WndKeyBindings' message
//     class (Button has no hover hook yet, so the method has no caller).
//   * REMAINING SEAMS, each marked in the .cpp:
//       - Assets.Effects.SPECKS is injected by the host (Speck::setTexture);
//         showStarParticles() only fires once that texture exists.
//
// NAME NOTE: Java has no field/method name collisions in this class, so every
// field keeps its Java name. `buffBarRowMaxWidths`/`buffBarRowAdjusts` are
// Java float[]; std::vector<float> is the port's array (empty == null).
#pragma once

#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BusyIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Compass.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/NinePatch.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace effects {
class CircleArc;
}  // namespace effects

namespace ui {

class StatusPane : public watabou::noosa::ui::Component {
public:
	// Java: public static final float FLASH_RATE = (float)(Math.PI*1.5f);
	// (:57) -- 1.5 blinks per second.
	static constexpr float FLASH_RATE =
	    static_cast<float>(3.14159265358979323846 * 1.5f);

	// Java: public static float talentBlink; (:54)
	inline static float talentBlink = 0.0f;
	// Java: public static float heroPaneExtraWidth = 0; (:83)
	inline static float heroPaneExtraWidth = 0.0f;
	// Java: public static int hpBarMaxWidth = 50; (:86)
	inline static int hpBarMaxWidth = 50;
	// Java: public static float[] buffBarRowMaxWidths; (:89) -- empty == null.
	inline static std::vector<float> buffBarRowMaxWidths;
	// Java: public static float[] buffBarRowAdjusts; (:90) -- empty == null.
	inline static std::vector<float> buffBarRowAdjusts;

	// Java: public StatusPane( boolean large ) (:92-213)
	explicit StatusPane(bool large);

	// Java: @Override public void update() (:323-416)
	void update() override;

	// Java: public void updateAvatar() (:418-420)
	void updateAvatar();

	// Java: public void alpha( float value ) (:422-437)
	void alpha(float value);

	// Java: public void showStarParticles() (:439-444)
	void showStarParticles();

	// Port-only test view (Java keeps these Images private): the HP, shield,
	// DOT and exp bars plus the HP cutout, so a HUD test can pin their
	// status_pane.png source frames without RTTI.
	struct Bars {
		spd::Ref<watabou::noosa::Image> hp;
		spd::Ref<watabou::noosa::Image> shield;
		spd::Ref<watabou::noosa::Image> dot;
		spd::Ref<watabou::noosa::Image> exp;
		spd::Ref<watabou::noosa::Image> hpCutout;
	};
	Bars bars() const;

protected:
	// Java: @Override protected void layout() (:215-315)
	void layout() override;

private:
	// Java's two anonymous Button subclasses (:111-141, :169-189).
	class HeroInfoButton;
	class HeroInfoOnBarButton;

	// Java: private NinePatch bg; (:51)
	spd::Ref<watabou::noosa::NinePatch> bg;
	// Java: private Image avatar; (:52)
	spd::Ref<watabou::noosa::Image> avatar;
	// Java: private Button heroInfo; (:53)
	spd::Ref<Button> heroInfo;
	// Java: private float warning; (:55)
	float warning = 0.0f;
	// Java: private int lastTier = 0; (:59)
	int lastTier = 0;

	// Java: private Image shieldHP; (:61)
	spd::Ref<watabou::noosa::Image> shieldHP;
	// Java: private Image hp; (:62)
	spd::Ref<watabou::noosa::Image> hp;
	// Java: private Image Dot; (:63) -- a visual darkening over HP and shield
	// that shows total incoming DOT. The Java name is kept (no method Dot()).
	spd::Ref<watabou::noosa::Image> Dot;
	// Java: private BitmapText hpText; (:64)
	spd::Ref<watabou::noosa::BitmapText> hpText;
	// Java: private Button heroInfoOnBar; (:65)
	spd::Ref<Button> heroInfoOnBar;

	// Java: private Image exp; (:67)
	spd::Ref<watabou::noosa::Image> exp;
	// Java: private BitmapText expText; (:68)
	spd::Ref<watabou::noosa::BitmapText> expText;

	// Java: private int lastLvl = -1; (:70)
	int lastLvl = -1;

	// Java: private BitmapText level; (:72)
	spd::Ref<watabou::noosa::BitmapText> level;

	// Java: private BuffIndicator buffs; (:74)
	spd::Ref<BuffIndicator> buffs;
	// Java: private Compass compass; (:75)
	spd::Ref<Compass> compass;

	// Java: private BusyIndicator busy; (:77)
	spd::Ref<BusyIndicator> busy;
	// Java: private CircleArc counter; (:78)
	spd::Ref<effects::CircleArc> counter;

	// Java: private boolean large; (:80)
	bool large = false;

	// Java: private NinePatch heroPaneCutout; (:84)
	spd::Ref<watabou::noosa::NinePatch> heroPaneCutout;
	// Java: private Image hpCutout; (:87)
	spd::Ref<watabou::noosa::Image> hpCutout;

	// Java: private int oldHP = 0; oldShield = 0; oldMax = 0; (:319-321)
	int oldHP = 0;
	int oldShield = 0;
	int oldMax = 0;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
