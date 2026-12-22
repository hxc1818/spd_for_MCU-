// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.windows.WndStory.
// See WndStory.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndStory.h"

#include <cmath>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/PointerArea.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Java: private static final int WIDTH_P = 125, WIDTH_L = 180, MARGIN = 2.
constexpr int WIDTH_P = 125;
constexpr int WIDTH_L = 180;
constexpr int MARGIN = 2;

int wrapWidth(const watabou::noosa::BitmapText& text, int screenWidth) {
	const float sx = text.scale.x > 0.0f ? text.scale.x : 1.0f;
	return static_cast<int>(
	    std::lround(static_cast<float>(screenWidth) / sx));
}

// Java's anonymous PointerArea in the WndStory constructor: any click closes
// the window (subject to the delay guard in WndStory::onBackPressed).
class StoryBlocker : public watabou::noosa::PointerArea {
public:
	StoryBlocker(WndStory* owner, float px, float py, float pw, float ph)
	    : PointerArea(px, py, pw, ph), owner_(owner) {}

protected:
	void onClick(const spd::Ref<watabou::input::PointerEvent>& event) override {
		(void)event;
		if (owner_ != nullptr) owner_->onBackPressed();
	}

private:
	WndStory* owner_;
};

}  // namespace

WndStory::WndStory(const std::string& text)
    : WndStory(spd::Ref<watabou::noosa::Image>(), std::string(), text) {}

WndStory::WndStory(spd::Ref<watabou::noosa::Image> icon,
                   const std::string& title, const std::string& text)
    : Window(0, 0, Chrome::get(Chrome::Type::SCROLL)) {
	const int widthPx =
	    scenes::PixelScene::landscape() ? WIDTH_L - MARGIN * 2
	                                    : WIDTH_P - MARGIN * 2;

	float yPos = static_cast<float>(MARGIN);

	// Java (:74-82): an optional IconTitle(icon, title) with an inverted
	// label. The empty title is Java's null for this signature.
	if (icon != nullptr && !title.empty()) {
		ttl = spd::makeRef<IconTitle>(std::move(icon), title);
		ttl->setRect(static_cast<float>(MARGIN), yPos,
		             static_cast<float>(widthPx - 2 * MARGIN), 0);
		yPos = ttl->bottom() + static_cast<float>(MARGIN);
		add(ttl);
		ttl->invertLabel();
	}

	tf = scenes::PixelScene::renderTextBlock(text, 6);
	tf->maxWidth(wrapWidth(*tf, widthPx));
	tf->invert();
	tf->x = static_cast<float>(MARGIN);
	tf->y = yPos;
	add(tf);

	const int uiW = scenes::PixelScene::uiCamera
	                    ? scenes::PixelScene::uiCamera->width
	                    : watabou::noosa::Game::width;
	const int uiH = scenes::PixelScene::uiCamera
	                    ? scenes::PixelScene::uiCamera->height
	                    : watabou::noosa::Game::height;

	auto storyBlocker = spd::makeRef<StoryBlocker>(
	    this, 0.0f, 0.0f, static_cast<float>(uiW),
	    static_cast<float>(uiH));
	storyBlocker->camera_ = scenes::PixelScene::uiCamera
	                            ? scenes::PixelScene::uiCamera.get()
	                            : watabou::noosa::Camera::main.get();
	add(storyBlocker);

	resize(widthPx + 2 * MARGIN,
	       static_cast<int>(tf->y + tf->heightScaled() +
	                        static_cast<float>(MARGIN)));
}

WndStory* WndStory::setDelays(float appearDelay, float disappearDelay) {
	appearDelay_ = appearDelay;
	if (appearDelay_ > 0.0f) {
		shadow->visible = false;
		chrome->visible = false;
		tf->visible = false;
		if (ttl != nullptr) ttl->visible = false;
	}

	disappearDelay_ = disappearDelay;
	return this;
}

void WndStory::onBackPressed() {
	if (appearDelay_ <= 0.0f && disappearDelay_ <= 0.0f) {
		Window::onBackPressed();
	}
}

void WndStory::update() {
	Window::update();

	if (appearDelay_ > 0.0f) {
		appearDelay_ -= watabou::noosa::Game::elapsed;
		if (appearDelay_ <= 0.0f) {
			shadow->visible = true;
			chrome->visible = true;
			tf->visible = true;
			if (ttl != nullptr) ttl->visible = true;
		}
	} else if (disappearDelay_ > 0.0f) {
		disappearDelay_ -= watabou::noosa::Game::elapsed;
	}
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
