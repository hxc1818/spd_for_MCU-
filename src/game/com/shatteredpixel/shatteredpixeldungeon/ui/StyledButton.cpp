// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.StyledButton
// (SPN v4.0.3). See StyledButton.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"

#include <algorithm>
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

StyledButton::StyledButton(Chrome::Type type, const std::string& label,
                           int size)
    : chromeType_(type), initialLabel_(label), textSize_(size) {}

spd::Ref<StyledButton> StyledButton::create(Chrome::Type type,
                                           const std::string& label,
                                           int size) {
	auto button = spd::makeRef<StyledButton>(type, label, size);
	button->init();
	return button;
}

void StyledButton::createChildren() {
	Button::createChildren();
	if (styledInitialized_) return;
	styledInitialized_ = true;

	bg = Chrome::get(chromeType_);
	add(bg);

	text_ = scenes::PixelScene::renderTextBlock(initialLabel_, textSize_);
	add(text_);
}

void StyledButton::layout() {
	Button::layout();

	if (bg) {
		bg->x = x_;
		bg->y = y_;
		bg->size(width_, height_);
	}

	float componentWidth = 0.0f;

	if (icon_) componentWidth += icon_->widthScaled() + 2.0f;

	if (text_ && !text_->text().empty()) {
		if (multiline) {
			// BitmapText::maxWidth() is in unscaled font pixels, while the
			// component rectangle is in screen pixels, so convert by scale.x.
			const float margins =
			    bg ? static_cast<float>(bg->marginHor()) : 0.0f;
			const float available =
			    width_ - componentWidth - margins - 2.0f;
			const float sx = text_->scale.x > 0.0f ? text_->scale.x : 1.0f;
			text_->maxWidth(static_cast<int>(available / sx));
		}
		componentWidth += text_->widthScaled() + 2.0f;

		text_->x = x_ + (width_ + componentWidth) / 2.0f -
		           text_->widthScaled() - 1.0f;
		text_->y = y_ + (height_ - text_->heightScaled()) / 2.0f;
		scenes::PixelScene::align(text_.get());
	}

	if (icon_) {
		icon_->x = x_ + (width_ - componentWidth) / 2.0f + 1.0f;
		icon_->y = y_ + (height_ - icon_->heightScaled()) / 2.0f;
		scenes::PixelScene::align(icon_.get());
	}

	if (leftJustify) {
		const float leftInset =
		    (bg ? static_cast<float>(bg->marginLeft()) : 0.0f) + 1.0f;
		if (icon_) {
			icon_->x = x_ + leftInset;
			scenes::PixelScene::align(icon_.get());
			if (text_) {
				text_->x = icon_->x + icon_->widthScaled() + 1.0f;
				scenes::PixelScene::align(text_.get());
			}
		} else if (text_) {
			text_->x = x_ + leftInset;
			scenes::PixelScene::align(text_.get());
		}
	}
}

void StyledButton::onPointerDown() {
	if (bg) bg->brightness(1.2f);
	// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK ).
	watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK);
}

void StyledButton::onPointerUp() {
	if (bg) bg->resetColor();
}

void StyledButton::onClick() {
	if (clickCallback_) clickCallback_();
}

void StyledButton::setOnClick(std::function<void()> cb) {
	clickCallback_ = std::move(cb);
}

void StyledButton::enable(bool value) {
	active = value;
	alpha(value ? 1.0f : 0.3f);
}

void StyledButton::text(const std::string& value) {
	initialLabel_ = value;
	if (text_) text_->text(value);
	layout();
}

const std::string& StyledButton::text() const {
	if (text_) return text_->text();
	return initialLabel_;
}

void StyledButton::textColor(int value) {
	if (text_) text_->hardlight(value);
}

void StyledButton::icon(spd::Ref<watabou::noosa::Image> img) {
	if (icon_) remove(icon_);
	icon_ = std::move(img);
	if (icon_) {
		add(icon_);
		layout();
	}
}

spd::Ref<watabou::noosa::Image> StyledButton::icon() const {
	return icon_;
}

void StyledButton::alpha(float value) {
	if (icon_) icon_->alpha(value);
	if (bg) bg->alpha(value);
	if (text_) text_->alpha(value);
}

float StyledButton::alpha() const {
	if (icon_) return icon_->alpha();
	if (bg) return bg->alpha();
	if (text_) return text_->alpha();
	return 1.0f;
}

float StyledButton::reqWidth() const {
	float result = 0.0f;
	if (icon_) result += icon_->widthScaled() + 2.0f;
	if (text_ && !text_->text().empty()) {
		result += text_->widthScaled() + 2.0f;
	}
	return result;
}

float StyledButton::reqHeight() const {
	float result = 0.0f;
	if (icon_) result = std::max(icon_->heightScaled() + 4.0f, result);
	if (text_ && !text_->text().empty()) {
		result = std::max(text_->heightScaled() + 4.0f, result);
	}
	return result;
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
