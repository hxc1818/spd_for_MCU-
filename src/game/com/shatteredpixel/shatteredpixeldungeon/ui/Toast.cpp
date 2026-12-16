// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Toast.
// See Toast.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Toast.h"

#include <algorithm>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/watabou/input/GameAction.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java's anonymous IconButton: close the toast, and BACK on the keyboard.
class Toast::CloseButton : public IconButton {
public:
	CloseButton(Toast* toast, spd::Ref<watabou::noosa::Image> icon)
	    : IconButton(std::move(icon)), toast_(toast) {}

protected:
	// Java: protected void onClick() { onClose(); }
	void onClick() override {
		if (toast_ != nullptr) toast_->onClose();
	}

	// Java: @Override public GameAction keyAction() { return GameAction.BACK; }
	watabou::input::GameAction keyAction() override {
		return watabou::input::GameAction::back();
	}

private:
	Toast* toast_ = nullptr;
};

// Java: public Toast( String text ) -- the children and the size math run in
// createChildren() because C++ cannot call a virtual from a constructor.
Toast::Toast(const std::string& text) : initialText_(text) {}

spd::Ref<Toast> Toast::create(const std::string& text) {
	auto toast = spd::makeRef<Toast>(text);
	toast->init();
	return toast;
}

// Java: @Override protected void createChildren() (:48-69)
void Toast::createChildren() {
	watabou::noosa::ui::Component::createChildren();
	if (toastInitialized_) return;
	toastInitialized_ = true;

	bg = Chrome::get(Chrome::Type::TOAST_TR);
	add(bg);

	// `ui::` is needed because Toast inherits Group::get(int).
	auto button = spd::makeRef<CloseButton>(this, ui::get(Icons::CLOSE));
	button->init();
	close = button;
	close->setSize(close->icon()->width, close->icon()->height);
	add(close);

	text_ = spd::makeRef<RenderedTextBlock>(8);
	add(text_);

	// The tail of Java's constructor.
	text(initialText_);
	width_ = text_->width() + close->width() + bg->marginHor() + MARGIN_HOR * 3;
	height_ = std::max(text_->height(), close->height()) +
	          bg->marginVer() + MARGIN_VER * 2;
}

// Java: @Override protected void layout() (:71-86)
void Toast::layout() {
	watabou::noosa::ui::Component::layout();

	if (bg) {
		bg->x = x_;
		bg->y = y_;
		bg->size(width_, height_);
	}

	if (close && bg) {
		close->setPos(
		    bg->x + bg->width - bg->marginHor() / 2.0f - MARGIN_HOR -
		        close->width(),
		    y_ + (height_ - close->height()) / 2.0f);
		scenes::PixelScene::align(close.get());
	}

	if (text_ && close) {
		text_->setPos(close->left() - MARGIN_HOR - text_->width(),
		              y_ + (height_ - text_->height()) / 2.0f);
		scenes::PixelScene::align(text_.get());
	}
}

// Java: public void text( String txt ) (:88-90)
void Toast::text(const std::string& txt) {
	if (text_) text_->text(txt);
}

// Java: protected void onClose() {}
void Toast::onClose() {}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
