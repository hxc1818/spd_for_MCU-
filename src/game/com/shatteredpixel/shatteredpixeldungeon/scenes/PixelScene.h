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
#include <utility>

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

namespace ui {
class Window;
}  // namespace ui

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
	// Java: public static final float MIN_WIDTH_FULL = 360;
	// MIN_HEIGHT_FULL = 200; (:79-80), the "full" interface-size minimums.
	static constexpr float MIN_WIDTH_FULL = 360.0f;
	static constexpr float MIN_HEIGHT_FULL = 200.0f;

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

	// Java: private static ArrayList<Class<?extends Window>> savedWindows
	// (:289) and private static Class<?extends PixelScene> savedClass (:290).
	// Java: public synchronized void saveWindows() (:292-302) /
	//       public synchronized void restoreWindows() (:304-315).
	//
	// PORT DESIGN (no RTTI): C++ cannot re-instantiate a window from its
	// Class. A window class instead registers a zero-arg factory under its
	// Java binary name (SPD_REGISTER_WINDOW), and windows are created through
	// makeRestorableWindow() so saveWindows() can identify them without RTTI.
	// The saved bundle is the list of factory entries; restoreWindows() calls
	// them to build FRESH windows (reused instances would have lost their
	// PointerArea listeners and window cameras to the scene teardown) when the
	// scene kind matches. Java's `getClass().equals(savedClass)` check becomes
	// the inGameScene scene-kind flag, the port's documented stand-in for
	// `instanceof PixelScene` (ShatteredPixelDungeon.h). Call restoreWindows()
	// after the new scene's create(), like Java's
	// ShatteredPixelDungeon.switchScene() override.
	// A factory may return null when the window's static restore state is
	// gone (WndEnchantSelect/WndGlyphSelect after their selection was
	// cleared): Java's no-arg constructor threw an NPE there and
	// restoreWindows() caught and ate it, adding nothing. C++ has no
	// exceptions, so the null return is the port's form of that catch and the
	// bundle is still consumed exactly like Java.
	//
	// ARGUMENT-TAKING WINDOWS (Java's `new WndX(args...)` creation sites):
	// the zero-arg factory can only run once the arguments are known, so the
	// argument-taking makeRestorableWindow<T>(args...) overload below builds
	// the window first and then records it under T's factory entry. Restore
	// still runs T's no-arg constructor, which rebuilds from static saved
	// state exactly like Java's nested window classes read their static
	// fields (ScrollOfEnchantment.WndEnchantSelect.wep/enchantments, ...).
	// Because the port tears the original window down with its scene before
	// restoreWindows() runs, a window whose restore state lives only in a
	// static pointer to the original instance must snapshot that state in its
	// argument constructor (WndMetamorphReplace).
	void saveWindows();
	void restoreWindows();

	// Java has no equivalent: Game::resetScene() (the resize() and
	// seamlessResetScene() paths) carries no SceneChangeCallback slot, so a
	// restore requested before that switch is consumed by the first update()
	// of the scene that replaces `origin`, instead of switchScene()'s
	// afterCreate (ShatteredPixelDungeon.cpp). Port-only.
	static void requestWindowRestore(PixelScene* origin);

	// Consumes a pending requestWindowRestore(); otherwise the plain
	// Scene::update(). Java has no update() override here.
	void update() override;

	// The zero-arg factory a window class registers (Java's public zero-arg
	// constructor, reached through Reflection.newInstanceUnhandled).
	using WindowFactory = spd::Ref<ui::Window> (*)();

	// Java: Reflection.newInstanceUnhandled(w) -- the registered factory.
	// Returns false when the name is already registered (first wins).
	static bool registerWindowFactory(const char* javaName,
	                                  WindowFactory factory);

	// Creates a window through its registered factory and records it for
	// saveWindows(); null when the name is not registered.
	static spd::Ref<ui::Window> makeRestorableWindow(const char* javaName);

	// Registration helper for SPD_REGISTER_WINDOW.
	template <class T>
	static bool registerWindowType(const char* javaName) {
		return registerWindowFactory(
		    javaName, []() -> spd::Ref<ui::Window> { return spd::makeRef<T>(); });
	}

	// The typed makeRestorableWindow(): registers T if its own translation unit
	// has not (first wins), then builds through the factory. Referring to T's
	// constructor keeps T's translation unit - and so its SPD_REGISTER_WINDOW
	// static initialiser - in the static-archive link when this call site is
	// the only user of the class.
	template <class T>
	static spd::Ref<ui::Window> makeRestorableWindow() {
		registerWindowType<T>(T::JAVA_NAME);
		return makeRestorableWindow(T::JAVA_NAME);
	}

	// The argument-taking creation form (Java's `new T(args...)` at a site
	// that must stay restorable): builds T with the arguments and records it
	// under T's registered factory entry, so saveWindows() saves the class and
	// restoreWindows() later rebuilds it through the zero-arg factory. T's
	// argument constructor must leave everything its no-arg constructor reads
	// in static saved state (Java's static fields). The mandatory first
	// argument keeps this overload unambiguous against the zero-arg one.
	template <class T, class Arg0, class... Args>
	static spd::Ref<T> makeRestorableWindow(Arg0&& arg0, Args&&... args) {
		registerWindowType<T>(T::JAVA_NAME);
		spd::Ref<T> window = spd::makeRef<T>(
		    std::forward<Arg0>(arg0), std::forward<Args>(args)...);
		recordRestorableWindow(T::JAVA_NAME, window);
		return window;
	}

	// Port-only probes for tests (Java keeps the fields private).
	static int savedWindowCount();
	static void clearWindowFactoriesForTest();

private:
	// Records an already-built window under its registered factory entry for
	// saveWindows() (the argument-taking makeRestorableWindow calls it).
	static void recordRestorableWindow(const char* javaName,
	                                   const spd::Ref<ui::Window>& window);

public:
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

	// Converts a screen-pixel wrap limit into unscaled BitmapText pixels for
	// BitmapText::maxWidth() (returns screenWidth when scale.x <= 0).
	static int wrapWidth(const watabou::noosa::BitmapText& text,
	                     int screenWidth);

	// Java: public static void shake(float magnitude, float duration)
	// (:410-413). The magnitude is scaled by SPDSettings.screenShake().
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

// Registers a window class for PixelScene::saveWindows()/restoreWindows():
// Java's `savedWindows.add((Class<? extends Window>) g.getClass())` plus the
// public zero-arg constructor Reflection.newInstanceUnhandled calls. Put it in
// the window's .cpp, next to that constructor.
#define SPD_REGISTER_WINDOW(javaName, T)                                       \
	((void)::spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::    \
	     PixelScene::registerWindowType<T>(javaName),                           \
	 0)
