// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Window.
// See Window.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "hal/hal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/UiAtlas.h"
#include "game/com/watabou/input/GameAction.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

// isWindow() cannot use RTTI, so every live Window registers its address.
// Function-local static: no static-initialisation-order dependency.
std::vector<const Window*>& windowRegistry() {
	static std::vector<const Window*> windows;
	return windows;
}

void registerWindow(const Window* window) {
	windowRegistry().push_back(window);
}

void unregisterWindow(const Window* window) {
	std::vector<const Window*>& windows = windowRegistry();
	const auto it = std::find(windows.begin(), windows.end(), window);
	if (it != windows.end()) {
		windows.erase(it);
	}
}

}  // namespace

// Java's anonymous PointerArea in the Window constructor: a full-screen
// blocker that closes the window when the click is outside the chrome.
class Window::WindowBlocker : public watabou::noosa::PointerArea {
public:
	WindowBlocker(Window* owner, float px, float py, float pw, float ph)
	    : PointerArea(px, py, pw, ph), owner_(owner) {}

	void invalidate() { owner_ = nullptr; }

protected:
	void onClick(const spd::Ref<watabou::input::PointerEvent>& event) override {
		if (owner_ == nullptr || !event || !owner_->chrome) return;

		if (!owner_->chrome->overlapsScreenPoint(
		        static_cast<int>(event->current.x),
		        static_cast<int>(event->current.y))) {
			owner_->onBackPressed();
		}
	}

private:
	Window* owner_;
};

// Java's Window.onSignal(KeyEvent): the back or wait action closes the window,
// and the event is consumed either way (a window is modal). The port also
// accepts the raw HAL back action so a rebound key cannot leave the window
// stuck open.
class Window::WindowKeyListener : public watabou::input::KeyEvent::Listener {
public:
	explicit WindowKeyListener(Window* owner) : owner_(owner) {}

	void invalidate() { owner_ = nullptr; }

	bool onSignal(const spd::Ref<watabou::input::KeyEvent>& event) override {
		if (owner_ == nullptr || !event) return true;
		if (!event->pressed) return true;

		const watabou::input::GameAction action =
		    watabou::input::KeyBindings::getActionForKey(*event);
		if (action == watabou::input::GameAction::back() ||
		    action == SPDAction::WAIT() || event->code == HAL_ACT_BACK) {
			owner_->onBackPressed();
		}
		return true;
	}

private:
	Window* owner_;
};

Window::Window() : Window(0, 0, Chrome::get(Chrome::Type::WINDOW)) {}

Window::Window(int w, int h)
    : Window(w, h, Chrome::get(Chrome::Type::WINDOW)) {}

Window::Window(int w, int h, spd::Ref<watabou::noosa::NinePatch> customChrome)
    : chrome(std::move(customChrome)) {
	registerWindow(this);

	if (!chrome) {
		chrome = Chrome::get(Chrome::Type::WINDOW);
	}

	const int screenW = scenes::PixelScene::uiCamera
	                        ? scenes::PixelScene::uiCamera->width
	                        : watabou::noosa::Game::width;
	const int screenH = scenes::PixelScene::uiCamera
	                        ? scenes::PixelScene::uiCamera->height
	                        : watabou::noosa::Game::height;

	blocker = spd::makeRef<WindowBlocker>(
	    this, 0.0f, 0.0f, static_cast<float>(screenW),
	    static_cast<float>(screenH));
	blocker->blockLevel = watabou::noosa::PointerArea::ALWAYS_BLOCK;
	blocker->camera_ = scenes::PixelScene::uiCamera
	                       ? scenes::PixelScene::uiCamera.get()
	                       : watabou::noosa::Camera::main.get();
	add(blocker);

	// Java: shadow = new ShadowBox(); shadow.am = 0.5f; ... add( shadow ).
	// UiAtlas resolves interfaces/shadow.png whenever it is available; its
	// neutral 4x4 fallback keeps the NinePatch geometry Java-exact headlessly.
	shadow = spd::makeRef<effects::ShadowBox>(
	    uiAtlas(Assets::Interfaces::SHADOW));
	shadow->am = 0.5f;
	shadow->camera_ =
	    (scenes::PixelScene::uiCamera && scenes::PixelScene::uiCamera->visible)
	        ? scenes::PixelScene::uiCamera.get()
	        : watabou::noosa::Camera::main.get();
	add(shadow);

	chrome->x = -static_cast<float>(chrome->marginLeft());
	chrome->y = -static_cast<float>(chrome->marginTop());
	add(chrome);

	windowCamera_ = spd::makeRef<watabou::noosa::Camera>(
	    0, 0, static_cast<int>(chrome->width),
	    static_cast<int>(chrome->height), scenes::PixelScene::defaultZoom);
	windowCamera_->scroll.set(chrome->x, chrome->y);
	watabou::noosa::Camera::add(windowCamera_);
	camera_ = windowCamera_.get();

	keyListener_ = spd::makeRef<WindowKeyListener>(this);
	watabou::input::KeyEvent::addKeyListener(keyListener_);

	resize(w, h);
}

Window::~Window() {
	unregisterWindow(this);

	// destroy() normally did this already. Repeat defensively for windows
	// dropped without an explicit destroy(): the key listener holds a raw
	// Window pointer, so it must never outlive the window.
	if (blocker) {
		static_cast<WindowBlocker*>(blocker.get())->invalidate();
	}
	if (keyListener_) {
		static_cast<WindowKeyListener*>(keyListener_.get())->invalidate();
		watabou::input::KeyEvent::removeKeyListener(keyListener_);
		keyListener_ = nullptr;
	}
	if (windowCamera_) {
		watabou::noosa::Camera::remove(windowCamera_);
	}
	camera_ = nullptr;
}

void Window::resize(int w, int h) {
	width_ = w;
	height_ = h;

	chrome->size(static_cast<float>(w + chrome->marginHor()),
	             static_cast<float>(h + chrome->marginVer()));

	const float zoom = scenes::PixelScene::uiCamera
	                       ? scenes::PixelScene::uiCamera->zoom
	                       : scenes::PixelScene::defaultZoom;

	windowCamera_->zoom = zoom;
	windowCamera_->resize(static_cast<int>(chrome->width),
	                      static_cast<int>(chrome->height));
	windowCamera_->scroll.set(chrome->x, chrome->y);

	const int screenW = watabou::noosa::Game::width;
	const int screenH = watabou::noosa::Game::height;

	// Java: camera.x = (int)(screenW - camera.screenWidth()) / 2;
	//       camera.x += xOffset * camera.zoom;  (same for y)
	const int diffX = static_cast<int>(
	    static_cast<float>(screenW) - windowCamera_->screenWidthF());
	const int diffY = static_cast<int>(
	    static_cast<float>(screenH) - windowCamera_->screenHeightF());

	windowCamera_->x = static_cast<int>(
	    static_cast<float>(diffX / 2) +
	    static_cast<float>(xOffset_) * zoom);
	windowCamera_->y = static_cast<int>(
	    static_cast<float>(diffY / 2) +
	    static_cast<float>(yOffset_) * zoom);

	// Java: shadow.boxRect(camera.x / camera.zoom, ..., chrome.width(), ...).
	shadow->boxRect(static_cast<float>(windowCamera_->x) / zoom,
	                static_cast<float>(windowCamera_->y) / zoom,
	                chrome->width, chrome->height);

	const int blockerW = scenes::PixelScene::uiCamera
	                         ? scenes::PixelScene::uiCamera->width
	                         : screenW;
	const int blockerH = scenes::PixelScene::uiCamera
	                         ? scenes::PixelScene::uiCamera->height
	                         : screenH;

	blocker->x = 0.0f;
	blocker->y = 0.0f;
	blocker->width = static_cast<float>(blockerW);
	blocker->height = static_cast<float>(blockerH);
	blocker->camera_ = scenes::PixelScene::uiCamera
	                       ? scenes::PixelScene::uiCamera.get()
	                       : watabou::noosa::Camera::main.get();
}

int Window::width() const {
	return width_;
}

int Window::height() const {
	return height_;
}

watabou::utils::Point Window::getOffset() const {
	return watabou::utils::Point(xOffset_, yOffset_);
}

void Window::offset(const watabou::utils::Point& off) {
	offset(off.x, off.y);
}

void Window::offset(int dx, int dy) {
	const float zoom = windowCamera_->zoom;

	// Java's compound assignment narrows the whole float expression to int,
	// so the subtraction/addition is done in float and truncated once.
	windowCamera_->x = static_cast<int>(
	    static_cast<float>(windowCamera_->x) -
	    static_cast<float>(xOffset_) * zoom);
	xOffset_ = dx;
	windowCamera_->x = static_cast<int>(
	    static_cast<float>(windowCamera_->x) +
	    static_cast<float>(xOffset_) * zoom);

	windowCamera_->y = static_cast<int>(
	    static_cast<float>(windowCamera_->y) -
	    static_cast<float>(yOffset_) * zoom);
	yOffset_ = dy;
	windowCamera_->y = static_cast<int>(
	    static_cast<float>(windowCamera_->y) +
	    static_cast<float>(yOffset_) * zoom);

	shadow->boxRect(static_cast<float>(windowCamera_->x) / zoom,
	                static_cast<float>(windowCamera_->y) / zoom,
	                chrome->width, chrome->height);
}

void Window::boundOffsetWithMargin(int margin) {
	const float zoom = windowCamera_->zoom;
	const float x = static_cast<float>(windowCamera_->x) / zoom;
	const float y = static_cast<float>(windowCamera_->y) / zoom;

	const watabou::noosa::Camera* sceneCam =
	    (scenes::PixelScene::uiCamera && scenes::PixelScene::uiCamera->visible)
	        ? scenes::PixelScene::uiCamera.get()
	        : watabou::noosa::Camera::main.get();

	const int sceneW =
	    sceneCam ? sceneCam->width : watabou::noosa::Game::width;
	const int sceneH =
	    sceneCam ? sceneCam->height : watabou::noosa::Game::height;

	int newXOfs = xOffset_;
	if (newXOfs != 0) {
		if (x < static_cast<float>(margin)) {
			newXOfs = static_cast<int>(
			    static_cast<float>(newXOfs) +
			    (static_cast<float>(margin) - x));
		} else if (x + static_cast<float>(windowCamera_->width) >
		           static_cast<float>(sceneW - margin)) {
			newXOfs = static_cast<int>(
			    static_cast<float>(newXOfs) +
			    (static_cast<float>(sceneW - margin) -
			     (x + static_cast<float>(windowCamera_->width))));
		}
	}

	int newYOfs = yOffset_;
	if (newYOfs != 0) {
		if (y < static_cast<float>(margin)) {
			newYOfs = static_cast<int>(
			    static_cast<float>(newYOfs) +
			    (static_cast<float>(margin) - y));
		} else if (y + static_cast<float>(windowCamera_->height) >
		           static_cast<float>(sceneH - margin)) {
			newYOfs = static_cast<int>(
			    static_cast<float>(newYOfs) +
			    (static_cast<float>(sceneH - margin) -
			     (y + static_cast<float>(windowCamera_->height))));
		}
	}

	offset(newXOfs, newYOfs);
}

void Window::hide() {
	// Keep the window alive until this method finishes: removing it from the
	// parent may drop the last owning reference.
	spd::Ref<watabou::noosa::Gizmo> keepAlive;
	if (parent != nullptr) {
		keepAlive = parent->remove(this);
	}

	exists = false;
	destroy();
	(void)keepAlive;
}

void Window::onBackPressed() {
	hide();
}

void Window::destroy() {
	if (blocker) {
		static_cast<WindowBlocker*>(blocker.get())->invalidate();
	}
	if (keyListener_) {
		static_cast<WindowKeyListener*>(keyListener_.get())->invalidate();
		watabou::input::KeyEvent::removeKeyListener(keyListener_);
		keyListener_ = nullptr;
	}
	if (windowCamera_) {
		watabou::noosa::Camera::remove(windowCamera_);
	}
	camera_ = nullptr;

	watabou::noosa::Group::destroy();
}

watabou::noosa::Camera* Window::camera() {
	if (windowCamera_) {
		return windowCamera_.get();
	}
	return watabou::noosa::Group::camera();
}

bool Window::isWindow(const watabou::noosa::Gizmo* g) {
	const std::vector<const Window*>& windows = windowRegistry();
	for (const Window* window : windows) {
		if (static_cast<const watabou::noosa::Gizmo*>(window) == g) {
			return true;
		}
	}
	return false;
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
