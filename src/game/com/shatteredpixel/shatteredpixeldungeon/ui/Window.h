// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Window
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/Window.java
//
// WHAT THIS IS
//   The modal container behind every SPD dialog: a full-screen input blocker,
//   a dark shadow, a chrome NinePatch and a private Camera that centres the
//   window on screen and can be shifted with offset().
//
// PORT NOTES
//   * Java's Window implements Signal.Listener<KeyEvent> itself. A C++ Signal
//     owns its listeners through spd::Ref, so WindowKeyListener is a small
//     proxy and keyListener_ keeps it alive until destroy().
//   * Gizmo already has `camera_` and `camera()`, so the window camera is the
//     member `windowCamera_`; camera() returns it while it exists.
//   * RTTI is disabled in the embedded build: isWindow() consults a registry
//     of live Window instances instead of dynamic_cast.
//   * The drop shadow is the real effects::ShadowBox (a NinePatch over
//     Assets.Interfaces.SHADOW): its SIZE is the patch margin, boxRect()
//     places it around the chrome in screen space, and it is drawn with the
//     ui/main camera exactly like Java. The texture resolves through
//     Texture::get; headless (no asset loader) the NinePatch has a null
//     texture and draws nothing, the same fallback the chrome uses.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/ShadowBox.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/PointerArea.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class Window : public watabou::noosa::Group {
public:
	// Java: public static final int WHITE, TITLE_COLOR, SHPX_COLOR;
	static constexpr int WHITE = 0xFFFFFF;
	static constexpr int TITLE_COLOR = 0xFFFF44;
	static constexpr int SHPX_COLOR = 0x33BB33;

	// No-RTTI replacement for Java's `instanceof Window`: true while `g` is a
	// live Window (or Window subclass) instance.
	static bool isWindow(const watabou::noosa::Gizmo* g);

	Window();
	Window(int w, int h);
	Window(int w, int h, spd::Ref<watabou::noosa::NinePatch> customChrome);
	~Window() override;

	void resize(int w, int h);

	int width() const;
	int height() const;

	watabou::utils::Point getOffset() const;
	void offset(const watabou::utils::Point& off);
	void offset(int dx, int dy);

	// Keeps the window, including its offset, inside the screen minus margin.
	void boundOffsetWithMargin(int margin);

	virtual void hide();
	virtual void onBackPressed();

	void destroy() override;
	watabou::noosa::Camera* camera() override;

protected:
	int width_ = 0;
	int height_ = 0;
	int xOffset_ = 0;
	int yOffset_ = 0;
	spd::Ref<watabou::noosa::PointerArea> blocker;
	spd::Ref<effects::ShadowBox> shadow;
	spd::Ref<watabou::noosa::NinePatch> chrome;
	spd::Ref<watabou::noosa::Camera> windowCamera_;

private:
	class WindowBlocker;
	class WindowKeyListener;

	spd::Ref<watabou::input::KeyEvent::Listener> keyListener_;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
