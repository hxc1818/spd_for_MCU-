// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.IconButton
// (SPN v4.0.3). See IconButton.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"

#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/Audio.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

IconButton::IconButton(spd::Ref<watabou::noosa::Image> img)
    : icon_(std::move(img)) {}

spd::Ref<IconButton> IconButton::create(spd::Ref<watabou::noosa::Image> img) {
	auto button = spd::makeRef<IconButton>(std::move(img));
	button->init();
	return button;
}

void IconButton::createChildren() {
	Button::createChildren();

	// Java adds the icon from icon() (or from the constructor that calls it)
	// after super() already added the hot area. Before init() there is no hot
	// area yet, so icon() defers the add to here and the order stays the same.
	if (icon_ && indexOf(icon_.get()) < 0) {
		add(icon_);
	}
}

void IconButton::layout() {
	Button::layout();

	if (icon_) {
		// Java uses icon.width()/height(), which are scaled by the Visual's
		// scale in Java just like widthScaled()/heightScaled() here.
		icon_->x = x_ + (width_ - icon_->widthScaled()) / 2.0f;
		icon_->y = y_ + (height_ - icon_->heightScaled()) / 2.0f;
		scenes::PixelScene::align(icon_.get());
	}
}

void IconButton::onPointerDown() {
	if (icon_) icon_->brightness(1.5f);
	// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK ).
	watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK);
}

void IconButton::onPointerUp() {
	if (icon_) icon_->resetColor();
}

void IconButton::enable(bool value) {
	active = value;
	if (icon_) icon_->alpha(value ? 1.0f : 0.3f);
}

void IconButton::icon(spd::Ref<watabou::noosa::Image> img) {
	if (icon_) {
		remove(icon_);
	}
	icon_ = std::move(img);
	if (icon_) {
		// Java adds the icon immediately. Before init() the hot area does not
		// exist yet, so the add is left to createChildren() to preserve Java's
		// child order (hot area first).
		if (hotArea) add(icon_);
		layout();
	}
}

spd::Ref<watabou::noosa::Image> IconButton::icon() const {
	return icon_;
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
