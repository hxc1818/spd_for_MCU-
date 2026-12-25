// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.ScrollPane.
// See ScrollPane.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollPane.h"

#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

bool ScrollPane::KeyListener::onSignal(
    const spd::Ref<watabou::input::KeyEvent>& keyEvent) {
	if (pane_ == nullptr || !keyEvent) return false;

	// Java: GameAction action = KeyBindings.getActionForKey( keyEvent );
	const watabou::input::GameAction action =
	    watabou::input::KeyBindings::getActionForKey(*keyEvent);
	if (action == SPDAction::ZOOM_IN()) {
		if (keyEvent->pressed) {
			pane_->keyScroll += 1;
		} else {
			pane_->keyScroll -= 1;
		}
		pane_->keyScroll =
		    watabou::utils::GameMath::gate(-1.0f, pane_->keyScroll, 1.0f);
		return true;
	} else if (action == SPDAction::ZOOM_OUT()) {
		if (keyEvent->pressed) {
			pane_->keyScroll -= 1;
		} else {
			pane_->keyScroll += 1;
		}
		pane_->keyScroll =
		    watabou::utils::GameMath::gate(-1.0f, pane_->keyScroll, 1.0f);
		return true;
	}
	return false;
}

ScrollPane::ScrollPane(spd::Ref<watabou::noosa::ui::Component> content)
    : content_(std::move(content)) {
	addToBack(content_);

	// Create controller and thumb in the base constructor (matching Java's
	// super() -> createChildren()) so PointerController registers before any
	// subclass constructor adds child buttons to content_.
	controller = spd::makeRef<PointerController>(this);
	add(controller);

	thumb = spd::makeRef<watabou::noosa::ColorBlock>(1, 1, THUMB_COLOR);
	thumb->am = THUMB_ALPHA;
	add(thumb);

	// Java: width = content.width(); height = content.height();
	// Direct field writes there too, so no layout() runs here.
	width_ = content_->width();
	height_ = content_->height();

	// Java: content.camera = new Camera( 0, 0, 1, 1, PixelScene.defaultZoom );
	//         Camera.add( content.camera );
	contentCamera_ = spd::makeRef<watabou::noosa::Camera>(
	    0, 0, 1, 1, scenes::PixelScene::defaultZoom);
	watabou::noosa::Camera::add(contentCamera_);
	content_->camera_ = contentCamera_.get();

	// Java: KeyEvent.addKeyListener( keyListener = new Signal.Listener<KeyEvent>(){...} );
	keyListener = spd::makeRef<KeyListener>(this);
	watabou::input::KeyEvent::addKeyListener(keyListener);
}

ScrollPane::~ScrollPane() {
	// destroy() normally did this already. Repeated defensively for panes
	// dropped without an explicit destroy(): the key listener holds a raw
	// ScrollPane pointer, so it must never outlive the pane (Window does the
	// same).
	if (keyListener) {
		static_cast<KeyListener*>(keyListener.get())->invalidate();
		watabou::input::KeyEvent::removeKeyListener(keyListener);
		keyListener = nullptr;
	}
	if (contentCamera_) {
		watabou::noosa::Camera::remove(contentCamera_);
		if (content_) content_->camera_ = nullptr;
		contentCamera_ = nullptr;
	}
}

void ScrollPane::destroy() {
	watabou::noosa::ui::Component::destroy();
	// Java: Camera.remove( content.camera );
	watabou::noosa::Camera::remove(contentCamera_);
	// Java: KeyEvent.removeKeyListener( keyListener );
	if (keyListener) {
		static_cast<KeyListener*>(keyListener.get())->invalidate();
		watabou::input::KeyEvent::removeKeyListener(keyListener);
		keyListener = nullptr;
	}
}

void ScrollPane::update() {
	watabou::noosa::ui::Component::update();
	if (keyScroll != 0) {
		scrollTo(content_->camera_->scroll.x,
		         content_->camera_->scroll.y +
		             (keyScroll * 150 * watabou::noosa::Game::elapsed));
	}
}

void ScrollPane::scrollTo(float x, float y) {
	watabou::noosa::Camera* c = content_->camera_;
	c->scroll.set(x, y);
	if (c->scroll.x + width_ > content_->width()) {
		c->scroll.x = content_->width() - width_;
	}
	if (c->scroll.x < 0) {
		c->scroll.x = 0;
	}
	if (c->scroll.y + height_ > content_->height()) {
		c->scroll.y = content_->height() - height_;
	}
	if (c->scroll.y < 0) {
		c->scroll.y = 0;
	}
	thumb->y = y_ + height_ * c->scroll.y / content_->height();
}

spd::Ref<watabou::noosa::ui::Component> ScrollPane::content() {
	return content_;
}

void ScrollPane::onClick(float, float) {}

void ScrollPane::createChildren() {
	if (!controller) {
		controller = spd::makeRef<PointerController>(this);
		add(controller);
	}

	if (!thumb) {
		thumb = spd::makeRef<watabou::noosa::ColorBlock>(1, 1, THUMB_COLOR);
		thumb->am = THUMB_ALPHA;
		add(thumb);
	}
}

void ScrollPane::layout() {
	content_->setPos(0, 0);
	controller->x = x_;
	controller->y = y_;
	controller->width = width_;
	controller->height = height_;

	watabou::noosa::Camera* cam = camera();
	if (cam == nullptr) {
		// Java dereferences camera() here, so a pane laid out before being
		// added to a scene NPEs. Mirror the exception explicitly instead of
		// dereferencing null.
		spd::throwJavaException("NullPointerException",
		                        "ScrollPane::layout: the pane has no camera");
	}
	const watabou::utils::Point p = cam->cameraToScreen(x_, y_);
	watabou::noosa::Camera* cs = content_->camera_;
	cs->x = p.x;
	cs->y = p.y;
	cs->resize(static_cast<int>(width_), static_cast<int>(height_));

	thumb->visible = height_ < content_->height();
	if (thumb->visible) {
		thumb->scale.set(2.0f, height_ * height_ / content_->height());
		// Java ColorBlock.width() returns scale.x; the C++ ColorBlock does
		// not override widthScaled(), so read the scale directly.
		thumb->x = right() - thumb->scale.x;
		thumb->y = y_ + height_ * content_->camera_->scroll.y / content_->height();
	}
}

ScrollPane::PointerController::PointerController(ScrollPane* pane)
    : watabou::noosa::ScrollArea(0, 0, 0, 0),
      pane_(pane),
      dragThreshold(scenes::PixelScene::defaultZoom * 8) {}

void ScrollPane::PointerController::onScroll(
    const spd::Ref<watabou::input::ScrollEvent>& event) {
	watabou::utils::PointF newPt(lastPos);
	newPt.y -= event->amount * pane_->content_->camera_->zoom * 10;
	scroll(newPt);
	dragging = false;
}

void ScrollPane::PointerController::onPointerUp(
    const spd::Ref<watabou::input::PointerEvent>& event) {
	if (event == curEvent && dragging) {
		dragging = false;
		pane_->thumb->am = ScrollPane::THUMB_ALPHA;
		curEvent = nullptr;  // cancel here so onClick is skipped
	}
}

void ScrollPane::PointerController::onClick(
    const spd::Ref<watabou::input::PointerEvent>& event) {
	const watabou::utils::PointF p = pane_->content_->camera_->screenToCamera(
	    static_cast<int>(event->current.x),
	    static_cast<int>(event->current.y));
	pane_->onClick(p.x, p.y);
}

void ScrollPane::PointerController::onDrag(
    const spd::Ref<watabou::input::PointerEvent>& event) {
	if (dragging) {
		scroll(event->current);
	} else if (watabou::utils::PointF::distance(event->current, event->start) >
	           dragThreshold) {
		dragging = true;
		lastPos.set(event->current);
		pane_->thumb->am = 1;
	}
}

void ScrollPane::PointerController::scroll(
    const watabou::utils::PointF& current) {
	watabou::noosa::Camera* c = pane_->content_->camera_;

	c->shift(watabou::utils::PointF::diff(lastPos, current).invScale(c->zoom));
	if (c->scroll.x + width > pane_->content_->width()) {
		c->scroll.x = pane_->content_->width() - width;
	}
	if (c->scroll.x < 0) {
		c->scroll.x = 0;
	}
	if (c->scroll.y + height > pane_->content_->height()) {
		c->scroll.y = pane_->content_->height() - height;
	}
	if (c->scroll.y < 0) {
		c->scroll.y = 0;
	}

	pane_->thumb->y = y + height * c->scroll.y / pane_->content_->height();

	lastPos.set(current);
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
