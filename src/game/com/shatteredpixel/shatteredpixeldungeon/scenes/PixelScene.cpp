// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.scenes.PixelScene
// (SPN v4.0.3), implementation. PixelScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BadgeBanner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournal.h"
#include "game/com/watabou/input/PointerEvent.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

// The zero-arg factories behind Java's `Reflection.newInstanceUnhandled(w)`.
struct WindowRestoreEntry {
	std::string name;
	PixelScene::WindowFactory factory;
};

std::vector<WindowRestoreEntry>& windowRestoreRegistry() {
	static std::vector<WindowRestoreEntry> registry;
	return registry;
}

// The windows created through a factory, keyed by address. The weak Ref makes
// a recycled address safe: a stale entry never matches a new window.
struct FactoryCreatedWindow {
	std::weak_ptr<ui::Window> window;
	std::size_t entry = 0;
};

std::map<const ui::Window*, FactoryCreatedWindow>& factoryCreatedWindows() {
	static std::map<const ui::Window*, FactoryCreatedWindow> created;
	return created;
}

// Java: private static ArrayList<Class<?extends Window>> savedWindows (:289).
// The port stores the registry entry of each saved window class.
std::vector<std::size_t>& savedWindows() {
	static std::vector<std::size_t> entries;
	return entries;
}

// Java: private static Class<?extends PixelScene> savedClass (:290) -- null
// until the first saveWindows().
bool& savedSceneValid() {
	static bool valid = false;
	return valid;
}

// No RTTI: the scene-kind flag stands in for getClass() (the
// ShatteredPixelDungeon.h convention for `instanceof PixelScene`).
bool& savedInGameScene() {
	static bool inGame = false;
	return inGame;
}

// The scene a requestWindowRestore() call came from: the restore runs in the
// scene that replaces it (Game::resetScene has no callback slot).
PixelScene*& pendingWindowRestore() {
	static PixelScene* origin = nullptr;
	return origin;
}

// The registry index of a registered Java name, or npos.
std::size_t windowEntryIndex(const char* javaName) {
	if (javaName == nullptr) {
		return static_cast<std::size_t>(-1);
	}
	const std::vector<WindowRestoreEntry>& registry = windowRestoreRegistry();
	for (std::size_t i = 0; i < registry.size(); ++i) {
		if (registry[i].name == javaName) {
			return i;
		}
	}
	return static_cast<std::size_t>(-1);
}

}  // namespace

bool PixelScene::registerWindowFactory(const char* javaName,
                                       WindowFactory factory) {
	if (javaName == nullptr || factory == nullptr) {
		return false;
	}
	if (windowEntryIndex(javaName) != static_cast<std::size_t>(-1)) {
		return false;
	}
	windowRestoreRegistry().push_back(WindowRestoreEntry{javaName, factory});
	return true;
}

spd::Ref<ui::Window> PixelScene::makeRestorableWindow(const char* javaName) {
	const std::size_t entry = windowEntryIndex(javaName);
	if (entry == static_cast<std::size_t>(-1)) {
		return nullptr;
	}
	WindowFactory factory = windowRestoreRegistry()[entry].factory;
	if (factory == nullptr) {
		return nullptr;
	}
	spd::Ref<ui::Window> window = factory();
	if (window != nullptr) {
		factoryCreatedWindows()[window.get()] =
		    FactoryCreatedWindow{window, entry};
	}
	return window;
}

// Port-only; see PixelScene.h. The argument-taking creation form builds the
// window itself (the factory has no way to receive the arguments) and records
// it here so saveWindows() treats it exactly like a factory-made one.
void PixelScene::recordRestorableWindow(const char* javaName,
                                        const spd::Ref<ui::Window>& window) {
	const std::size_t entry = windowEntryIndex(javaName);
	if (entry == static_cast<std::size_t>(-1) || window == nullptr) {
		return;
	}
	factoryCreatedWindows()[window.get()] = FactoryCreatedWindow{window, entry};
}

void PixelScene::clearWindowFactoriesForTest() {
	windowRestoreRegistry().clear();
	factoryCreatedWindows().clear();
	savedWindows().clear();
	savedSceneValid() = false;
	pendingWindowRestore() = nullptr;
}

// Java has no equivalent; see PixelScene.h.
void PixelScene::requestWindowRestore(PixelScene* origin) {
	pendingWindowRestore() = origin;
}

// Java has no update() override: the deferred restore above is port-only.
void PixelScene::update() {
	watabou::noosa::Scene::update();
	PixelScene*& origin = pendingWindowRestore();
	if (origin == nullptr) {
		return;
	}
	if (origin == this) {
		// The requested switch never happened (no scene factory): drop the
		// request instead of restoring into the scene that asked for it.
		origin = nullptr;
		return;
	}
	origin = nullptr;
	restoreWindows();
}

// Java (:97-183). Only the parts that do not depend on SPDSettings, platform
// insets, the texture cache or the pixel font are ported.
void PixelScene::create() {
	watabou::noosa::Scene::create();

	float minW;
	float minH;
	if (landscape()) {
		minW = MIN_WIDTH_L;
		minH = MIN_HEIGHT_L;
	} else {
		minW = MIN_WIDTH_P;
		minH = MIN_HEIGHT_P;
	}

	const float gameW = static_cast<float>(watabou::noosa::Game::width);
	const float gameH = static_cast<float>(watabou::noosa::Game::height);

	// Java (:133-146): the largest integer zoom that still fits the minimum
	// virtual display, then defaultZoom = that, minZoom = 1, maxZoom = 2x.
	maxDefaultZoom =
	    std::max(1.0f, std::floor(std::min(gameW / minW, gameH / minH)));
	defaultZoom = maxDefaultZoom;

	minZoom = 1.0f;
	maxZoom = defaultZoom * 2.0f;

	// Java (:148-152): reset the main camera and add a second UI camera that
	// ignores the world scroll.
	watabou::noosa::Camera::reset(
	    watabou::noosa::Camera::createFullscreen(defaultZoom));

	uiCamera = watabou::noosa::Camera::createFullscreen(defaultZoom);
	watabou::noosa::Camera::add(uiCamera);
}

// Java: public synchronized void saveWindows() (:292-302).
void PixelScene::saveWindows() {
	// Java: if (members == null) return; -- members_ always exists in the port.
	savedWindows().clear();
	savedSceneValid() = true;
	savedInGameScene() = inGameScene;

	// Java iterates members.toArray(new Gizmo[0]) and records g.getClass() for
	// every Window. Without RTTI the class is known only for windows created
	// through a registered factory (see the header note).
	std::map<const ui::Window*, FactoryCreatedWindow>& created =
	    factoryCreatedWindows();
	for (int i = 0; i < length; ++i) {
		const spd::Ref<watabou::noosa::Gizmo> member = get(i);
		if (member == nullptr || !ui::Window::isWindow(member.get())) {
			continue;
		}
		const auto it = created.find(static_cast<ui::Window*>(member.get()));
		if (it == created.end()) {
			continue;
		}
		const spd::Ref<ui::Window> tracked = it->second.window.lock();
		if (tracked == nullptr || tracked.get() != member.get()) {
			// A recycled address: the tracked window is gone.
			created.erase(it);
			continue;
		}
		savedWindows().push_back(it->second.entry);
	}
}

// Java: public synchronized void restoreWindows() (:304-315).
void PixelScene::restoreWindows() {
	// Java: if (getClass().equals(savedClass)) { for each saved class,
	// add(Reflection.newInstanceUnhandled(w)); } savedWindows.clear();
	if (savedSceneValid() && savedInGameScene() == inGameScene) {
		const std::vector<std::size_t> entries = savedWindows();
		for (const std::size_t entry : entries) {
			// Java eats any exception from the no-arg constructor: an
			// unregistered or failing factory just restores nothing.
			const spd::Ref<ui::Window> window = makeRestorableWindow(
			    entry < windowRestoreRegistry().size()
			        ? windowRestoreRegistry()[entry].name.c_str()
			        : nullptr);
			if (window != nullptr) {
				add(window);
			}
		}
	}
	savedWindows().clear();
	savedSceneValid() = false;
}

int PixelScene::savedWindowCount() {
	return static_cast<int>(savedWindows().size());
}

// Java (:318-327).
void PixelScene::destroy() {
	watabou::noosa::Scene::destroy();
	// Java: PointerEvent.clearListeners();
	watabou::input::PointerEvent::clearListeners();
	// Java also removes the desktop fullscreen key listener and destroys the
	// cursor; the port has no fullscreen listener (the HAL owns the window)
	// and no cursor object.
	uiCamera = nullptr;
}

// Java (:329-331): interfaceSize() > 0 forces the landscape/large UI.
// SPDSettings::interfaceSize() is ported without Java's "not enough space for
// the full UI" clamp (SPDSettings.h documents that omission), so the clamp is
// applied here from the same values Java uses: PixelScene.MIN_*_FULL and
// Game.density. A window too small for the full UI behaves as size 0.
bool PixelScene::landscape() {
	int size = SPDSettings::interfaceSize();
	if (size > 0) {
		const float wMin = static_cast<float>(watabou::noosa::Game::width) /
		                   MIN_WIDTH_FULL;
		const float hMin = static_cast<float>(watabou::noosa::Game::height) /
		                   MIN_HEIGHT_FULL;
		if (std::min(wMin, hMin) < 2 * watabou::noosa::Game::density) {
			size = 0;
		}
	}
	return size > 0 ||
	       watabou::noosa::Game::width > watabou::noosa::Game::height;
}

// Java (:352-354).
float PixelScene::align(float pos) {
	return std::round(pos * defaultZoom) / defaultZoom;
}

// Java (:356-358). A null camera falls back to defaultZoom so callers that
// have not been attached to a camera yet still get a stable alignment.
float PixelScene::align(const watabou::noosa::Camera* cam, float pos) {
	const float zoom = cam ? cam->zoom : defaultZoom;
	return std::round(pos * zoom) / zoom;
}

// Java (:360-363).
void PixelScene::align(watabou::noosa::Visual* v) {
	if (v) {
		watabou::noosa::Camera* cam = v->camera();
		v->x = align(cam, v->x);
		v->y = align(cam, v->y);
	}
}

// Java (:365-367).
void PixelScene::align(watabou::noosa::ui::Component* c) {
	if (c) {
		watabou::noosa::Camera* cam = c->camera();
		c->setPos(align(cam, c->left()), align(cam, c->top()));
	}
}

// Java: public static RenderedTextBlock renderTextBlock( int size ) (:334-336)
spd::Ref<watabou::noosa::BitmapText> PixelScene::renderTextBlock(int pxSize) {
	return renderTextBlock(std::string(), pxSize);
}

// Java (:338-345). RenderedTextBlock does not exist in the port; BitmapText is
// the deterministic equivalent. DeviceCompat.getRealPixelScaleX() is 1 here
// (the HAL has no logical-pixel scaling), so the scale is round(defaultZoom).
spd::Ref<watabou::noosa::BitmapText> PixelScene::renderTextBlock(
    const std::string& str, int pxSize) {
	auto text = spd::makeRef<watabou::noosa::BitmapText>(str);
	text->setHighlighting(true);
	const int zoom = std::max(1, static_cast<int>(std::lround(defaultZoom)));
	text->setPixelSize(pxSize * zoom);
	// Java: result.zoom( 1/(float)Math.round(defaultZoom*scale) ).
	text->scale.set(text->scale.x / static_cast<float>(zoom),
	                text->scale.y / static_cast<float>(zoom));
	text->measure();
	return text;
}

int PixelScene::wrapWidth(const watabou::noosa::BitmapText& text,
                          int screenWidth) {
	if (screenWidth <= 0) return 0;
	const float sx = text.scale.x > 0.0f ? text.scale.x : 1.0f;
	return std::max(
	    1, static_cast<int>(std::lround(static_cast<float>(screenWidth) / sx)));
}

// Java (:410-413): magnitude *= SPDSettings.screenShake().
void PixelScene::shake(float magnitude, float duration) {
	magnitude *= static_cast<float>(SPDSettings::screenShake());
	if (watabou::noosa::Camera::main) {
		watabou::noosa::Camera::main->shake(magnitude, duration);
	}
}

// Java (:370-376).
void PixelScene::fadeIn() {
	fadeIn(static_cast<int>(0xFF000000u), false);
}

// Java (:378-380).
void PixelScene::fadeIn(int fadeColor, bool isLight) {
	if (noFade) {
		noFade = false;
		return;
	}

	auto fader = spd::makeRef<Fader>(fadeColor, isLight);
	fader->camera_ = uiCamera.get();
	add(fader);
}

// Java has no equivalent; see PixelScene.h.
void PixelScene::switchNoFade(watabou::noosa::Game::SceneFactory factory) {
	noFade = true;
	watabou::noosa::Game::switchScene(factory);
}

// Java (:382-408). Java wraps the body in Game.runOnRenderThread(); the port is
// single-threaded with no GL thread, so the callback body runs inline.
void PixelScene::showBadge(Badges::Badge badge) {
	watabou::noosa::Scene* const scene = watabou::noosa::Game::scene();
	if (scene == nullptr || uiCamera == nullptr) {
		// Java's `if (s != null)`; the UI camera guard is the port's headless
		// safety (Java always has one once a PixelScene exists).
		return;
	}

	// Headless guard: BadgeBanner slices the badges atlas; with no asset
	// loader (tests) and no injected sheet there is no texture to draw. Java
	// always has one. image() is the public probe of that same sheet.
	if (effects::BadgeBanner::image(Badges::badgeImage(badge))->texture ==
	    nullptr) {
		return;
	}

	spd::Ref<effects::BadgeBanner> banner =
	    effects::BadgeBanner::show(Badges::badgeImage(badge));
	scene->add(banner);

	const float offset = watabou::noosa::Camera::main
	                         ? watabou::noosa::Camera::main->centerOffset.y
	                         : 0.0f;

	int left = uiCamera->width / 2 - effects::BadgeBanner::SIZE / 2;
	left -= static_cast<int>(
	    effects::BadgeBanner::SIZE * effects::BadgeBanner::DEFAULT_SCALE *
	    static_cast<float>(effects::BadgeBanner::showing.size() - 1) / 2.0f);
	for (std::size_t i = 0; i < effects::BadgeBanner::showing.size(); i++) {
		effects::BadgeBanner* const b = effects::BadgeBanner::showing[i];
		b->camera_ = uiCamera.get();
		b->x = align(b->camera(), static_cast<float>(left));
		b->y = align(uiCamera.get(),
		             static_cast<float>(uiCamera->height - b->height) / 2.0f -
		                 b->height / 2.0f - 16.0f - offset);
		left += static_cast<int>(effects::BadgeBanner::SIZE *
		                         effects::BadgeBanner::DEFAULT_SCALE);
	}

	windows::WndJournal::last_index = 4;
	windows::WndJournal::badgesTabGlobal(
	    Badges::badgeType(badge) != Badges::BadgeType::LOCAL);
}

// Java (:437-468).
PixelScene::Fader::Fader(int fadeColor, bool isLight)
    : watabou::noosa::ColorBlock(
          PixelScene::uiCamera
              ? static_cast<float>(PixelScene::uiCamera->width)
              : 0.0f,
          PixelScene::uiCamera
              ? static_cast<float>(PixelScene::uiCamera->height)
              : 0.0f,
          fadeColor) {
	// Java: this.light = light. The software renderer has no light blend mode,
	// so the flag is accepted for API parity and ignored for now.
	(void)isLight;

	camera_ = PixelScene::uiCamera.get();
	alpha(1.0f);
	fadeElapsed_ = FADE_TIME;
}

// Java (:453-468): super.update(), then tick the remaining time down by
// Game.elapsed, fade out proportionally and remove the block when it is done.
void PixelScene::Fader::update() {
	watabou::noosa::Visual::update();

	fadeElapsed_ -= watabou::noosa::Game::elapsed;
	if (fadeElapsed_ <= 0.0f) {
		alpha(0.0f);
		killAndErase();
	} else {
		alpha(fadeElapsed_ / FADE_TIME);
	}
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
