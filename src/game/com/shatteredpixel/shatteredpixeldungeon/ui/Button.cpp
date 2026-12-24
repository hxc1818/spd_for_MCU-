// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Button. See
// Button.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Tooltip.h"
#include "game/com/watabou/input/ControllerHandler.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Camera.h"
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

	void invalidate() { owner_ = nullptr; }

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
		owner_->killTooltip();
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

	void onHoverStart(const spd::Ref<watabou::input::PointerEvent>&) override {
		if (owner_ == nullptr) return;
		std::string text = owner_->hoverText();
		if (text.empty()) return;

		int key = 0;
		if (owner_->keyAction() != watabou::input::GameAction::none()) {
			key = watabou::input::KeyBindings::getFirstKeyForAction(
			    owner_->keyAction(),
			    watabou::input::ControllerHandler::controllerActive);
		}
		if (key == 0 &&
		    owner_->secondaryTooltipAction() !=
		        watabou::input::GameAction::none()) {
			key = watabou::input::KeyBindings::getFirstKeyForAction(
			    owner_->secondaryTooltipAction(),
			    watabou::input::ControllerHandler::controllerActive);
		}
		if (key != 0) {
			// Java: text += " _(" + KeyBindings.getKeyName(key) + ")_";
			text += " _(" + watabou::input::KeyBindings::getKeyName(key) + ")_";
		}

		owner_->hoverTip = spd::makeRef<Tooltip>(owner_, text, 80);
		watabou::noosa::Group* root = owner_->parent;
		while (root != nullptr && root->parent != nullptr) {
			root = root->parent;
		}
		if (root != nullptr) root->addToFront(owner_->hoverTip);
		owner_->hoverTip->camera_ = owner_->camera();
		owner_->alignTooltip(owner_->hoverTip);
	}

	void onHoverEnd(const spd::Ref<watabou::input::PointerEvent>&) override {
		if (owner_ == nullptr) return;
		owner_->killTooltip();
	}

private:
	Button* owner_;
};

// Java's anonymous Signal.Listener<KeyEvent> inside createChildren().
class Button::ButtonKeyListener : public watabou::input::KeyEvent::Listener {
public:
	explicit ButtonKeyListener(Button* owner) : owner_(owner) {}

	void invalidate() { owner_ = nullptr; }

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
	if (hotArea) {
		static_cast<HotArea*>(hotArea.get())->invalidate();
	}
	if (keyListener_) {
		static_cast<ButtonKeyListener*>(keyListener_.get())->invalidate();
		watabou::input::KeyEvent::removeKeyListener(keyListener_);
		keyListener_ = nullptr;
	}
	killTooltip();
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

				// SEAM(platform): Java runs `if (SPDSettings.vibration())
				// Game.vibrate(50)`. Game::vibrate is not declared and
				// ShatteredPixelDungeon.platform has no instance in the port;
				// PlatformSupport::vibrate is the no-op HAL seam (there is no
				// vibration actuator). The setting itself is ported.
			}
		}
	}
}

void Button::destroy() {
	if (hotArea) {
		static_cast<HotArea*>(hotArea.get())->invalidate();
	}
	if (keyListener_) {
		static_cast<ButtonKeyListener*>(keyListener_.get())->invalidate();
		watabou::input::KeyEvent::removeKeyListener(keyListener_);
		keyListener_ = nullptr;
	}
	killTooltip();
	pressed_ = false;
	Component::destroy();
}

// Java: private void alignTooltip( Tooltip tip )
void Button::alignTooltip(const spd::Ref<Tooltip>& tip) {
	if (!tip) return;
	tip->setPos(x_, y_ - tip->height() - 1.0f);
	watabou::noosa::Camera* cam = camera();
	if (cam == nullptr) return;
	// Shift left if there's no room on the right.
	if (tip->right() > (cam->width + cam->scroll.x)) {
		tip->setPos(
		    tip->left() - (tip->right() - (cam->width + cam->scroll.x)),
		    tip->top());
	}
	// Move to the bottom if there's no room on top.
	if (tip->top() < 0.0f) {
		tip->setPos(tip->left(), bottom() + 1.0f);
	}
}

// Java: public void killTooltip()
void Button::killTooltip() {
	if (hoverTip) {
		hoverTip->killAndErase();
		hoverTip = nullptr;
	}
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
