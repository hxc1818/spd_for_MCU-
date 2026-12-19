// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.scenes.PixelScene
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   PixelScene.java
//
// PixelScene is the base class of every screen: it sizes the virtual display,
// installs the pixel-perfect cameras, and provides the device-pixel align
// helpers, the text helper seam and the fade-in overlay.
//
// M1 deviations from Java (all platform/settings layers that are not ported):
//   * Zoom selection: Java consults SPDSettings.scale(), density, interface
//     size and safe insets. M1 derives the zoom from the game size only and
//     clamps it to at least 1x (Java clamps to at least 2 on devices).
//   * The pixel font, texture-cache flush, cursor and controller pointer are
//     not ported; renderTextBlock() returns the self-contained BitmapText.
//   * Java's PixelCamera is replaced by a plain fullscreen Camera: the
//     software renderer has no GL matrix to patch, and createFullscreen()
//     already centres the virtual screen.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

class PixelScene : public watabou::noosa::Scene {
public:
	// Java: public static final float MIN_WIDTH_P = 135; (:68).
	static constexpr float MIN_WIDTH_P = 135.0f;
	static constexpr float MIN_HEIGHT_P = 225.0f;
	// Java (:72-73) uses 240x160; the port uses 228x170 so the 480x320
	// target resolves to exactly zoom 1.
	static constexpr float MIN_WIDTH_L = 228.0f;
	static constexpr float MIN_HEIGHT_L = 170.0f;

	// Java: public static int defaultZoom/maxDefaultZoom; float minZoom/maxZoom
	// (:82-85). Floats here: the port's zoom math is float end-to-end
	// (Camera::zoom is a float).
	inline static float defaultZoom = 1.0f;
	inline static float maxDefaultZoom = 1.0f;
	inline static float minZoom = 1.0f;
	inline static float maxZoom = 1.0f;

	// Java: public static Camera uiCamera; (:87).
	inline static spd::Ref<watabou::noosa::Camera> uiCamera;

	// Java: public static boolean noFade = false; (:369).
	inline static bool noFade = false;

	// Java: protected boolean inGameScene = false; (:92). Static in the port
	// because there is a single active scene.
	inline static bool inGameScene = false;

	// Java: protected static class Fader extends ColorBlock (:427-480).
	// A full-screen colour block that fades from opaque to transparent.
	class Fader : public watabou::noosa::ColorBlock {
	public:
		// Java: private static float FADE_TIME = 1f; the port uses the
		// shorter 0.25s specified for M1.
		static constexpr float FADE_TIME = 0.25f;

		// Java (:437): super(uiCamera.width, uiCamera.height, color), then
		// alpha(1f) and time = FADE_TIME. `isLight` selects Java's light blend
		// mode; the software renderer has no such mode yet, so it is a no-op
		// seam until a custom shader exists.
		Fader(int fadeColor, bool isLight);

		void update() override;

	private:
		// Java: private float time; -- remaining fade time, not elapsed time.
		float fadeElapsed_ = FADE_TIME;
	};

	// Java: public void create() (:96-183) / public void destroy() (:317-327).
	void create() override;
	void destroy() override;

	// Java: public static boolean landscape() (:329-331).
	static bool landscape();

	// Java: device-pixel align helpers (:352-367).
	static float align(float pos);
	static float align(const watabou::noosa::Camera* cam, float pos);
	static void align(watabou::noosa::Visual* v);
	static void align(watabou::noosa::ui::Component* c);

	// Java: public static RenderedTextBlock renderTextBlock(String, int)
	// (:334-345). The port has no RenderedTextBlock; BitmapText is the text
	// helper seam and is already measured when returned. Like Java, the glyphs
	// are rasterised at size * round(defaultZoom) and then zoomed by
	// 1/round(defaultZoom), so the block covers the same area with more
	// detail at higher zooms.
	static spd::Ref<watabou::noosa::BitmapText> renderTextBlock(
	    const std::string& str, int pxSize);
	// Java: public static RenderedTextBlock renderTextBlock( int size )
	// (:334-336).
	static spd::Ref<watabou::noosa::BitmapText> renderTextBlock(int pxSize);

	// Java: public static void shake(float magnitude, float duration)
	// (:410-413). SPDSettings.screenShake() is not ported.
	static void shake(float magnitude, float duration);

	// Java: public static void showBadge( Badges.Badge badge ) (:382-408).
	// Adds one BadgeBanner per live badge to the current scene, aligned to the
	// UI camera, points the journal at its badge tab and selects the overall
	// tab for a non-local badge (:402-403). Java posts this to
	// the render thread; the single-threaded port runs it inline. Headless
	// (no scene, no UI camera or no badges atlas) it does nothing.
	static void showBadge(Badges::Badge badge);

	// Java: protected void fadeIn() (:370-376).
	void fadeIn();
	// Java: protected void fadeIn(int color, boolean light) (:378-380).
	void fadeIn(int fadeColor, bool isLight);

	// Java has no equivalent: the port sets noFade before the requested scene
	// is built, so that scene's first fadeIn() is suppressed exactly once.
	static void switchNoFade(watabou::noosa::Game::SceneFactory factory);
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
