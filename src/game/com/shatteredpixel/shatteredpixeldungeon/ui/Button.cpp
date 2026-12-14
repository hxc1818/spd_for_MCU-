// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Button. See
// Button.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"

#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java's anonymous PointerArea inside createChildren(). It forwards to the
// owning Button and keeps the press timer for long clicks.
class Button::HotArea : public watabou::noosa::PointerArea {
public:
	HotArea(Button* owner, float px, float py, float w, float h)
	    : PointerArea(px, py, w, h), owner_(owner) {}

protected:
	void onPointerDown(const spd::Ref<watabou::input::PointerEvent>&) override {
		if (owner_ == nullptr) return;
		owner_->pressed_ = true;
		owner_->pressTime_ = 0.0f;
		owner_->onPointerDown();
	}

	void onPointerUp(const spd::Ref<watabou::input::PointerEvent>&) override {
		if (owner_ == nullptr) return;
		owner_->pressed_ = false;
		owner_->onPointerUp();
	}

	void onClick(const spd::Ref<watabou::input::PointerEvent>& event) override {
		if (owner_ == nullptr || !event) return;
		// Java's switch has `case LEFT: default:` first, so an unset button
		// (NONE) behaves like a left click.
		switch (event->button) {
		case watabou::input::PointerEvent::RIGHT:
			owner_->onRightClick();
			break;
		case watabou::input::PointerEvent::MIDDLE:
			owner_->onMiddleClick();
			break;
		case watabou::input::PointerEvent::LEFT:
		case watabou::input::PointerEvent::NONE:
		default:
			owner_->onClick();
			break;
		}
	}

private:
	Button* owner_;
};

// Java's anonymous Signal.Listener<KeyEvent> inside createChildren().
class Button::ButtonKeyListener : public watabou::input::KeyEvent::Listener {
public:
	explicit ButtonKeyListener(Button* owner) : owner_(owner) {}

	bool onSignal(const spd::Ref<watabou::input::KeyEvent>& event) override {
		if (owner_ == nullptr || !event) return false;
		if (!owner_->isActive() || !owner_->isVisible()) return false;

		const watabou::input::GameAction action =
		    watabou::input::KeyBindings::getActionForKey(*event);
		if (action == watabou::input::GameAction::none() ||
		    action != owner_->keyAction()) {
			return false;
		}

		if (event->pressed) {
			owner_->pressed_ = true;
			owner_->pressTime_ = 0.0f;
			owner_->onPointerDown();
		} else if (owner_->pressed_) {
			// A long click already cleared pressed_ and ran onPointerUp();
			// keeping onClick() out of that path is what suppresses it.
			owner_->pressed_ = false;
			owner_->onPointerUp();
			owner_->onClick();
		}
		return true;
	}

private:
	Button* owner_;
};

Button::~Button() {
	if (keyListener_) {
		watabou::input::KeyEvent::removeKeyListener(keyListener_);
		keyListener_ = nullptr;
	}
}

void Button::createChildren() {
	if (initialized_) return;
	initialized_ = true;

	hotArea = spd::makeRef<HotArea>(this, 0.0f, 0.0f, 0.0f, 0.0f);
	add(hotArea);

	keyListener_ = spd::makeRef<ButtonKeyListener>(this);
	watabou::input::KeyEvent::addKeyListener(keyListener_);
}

void Button::layout() {
	if (hotArea) {
		hotArea->x = x_;
		hotArea->y = y_;
		hotArea->width = width_;
		hotArea->height = height_;
	}
}

void Button::update() {
	Component::update();

	if (pressed_) {
		pressTime_ += watabou::noosa::Game::elapsed;
		if (pressTime_ >= longClick) {
			pressed_ = false;
			if (onLongClick()) {
				// Drop the active pointer event so its UP cannot also fire a
				// regular click, exactly like the Java reset() path.
				if (hotArea) hotArea->reset();
				onPointerUp();

				// M1 seam: Java vibrates here when SPDSettings.vibration()
				// is on. SPDSettings is not ported yet.
			}
		}
	}
}

void Button::destroy() {
	if (keyListener_) {
		watabou::input::KeyEvent::removeKeyListener(keyListener_);
		keyListener_ = nullptr;
	}
	pressed_ = false;
	Component::destroy();
}

void Button::givePointerPriority() {
	if (hotArea) hotArea->givePointerPriority();
}

bool Button::isPressed() const {
	return pressed_;
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
