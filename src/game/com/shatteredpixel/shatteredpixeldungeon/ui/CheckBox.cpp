// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.CheckBox
// (SPN v4.0.3). See CheckBox.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CheckBox.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

// Icons is not ported: 12x12 placeholder art (the real Icons.UNCHECKED /
// CHECKED frames are 12x12). The outline is shared; the checked variant adds
// a check mark. Textures are cached per state like Texture::solid.
spd::Ref<watabou::noosa::Texture> checkBoxTexture(bool isChecked) {
	static spd::Ref<watabou::noosa::Texture> uncheckedTexture;
	static spd::Ref<watabou::noosa::Texture> checkedTexture;

	spd::Ref<watabou::noosa::Texture>& slot =
	    isChecked ? checkedTexture : uncheckedTexture;
	if (slot != nullptr) {
		return slot;
	}

	constexpr int kSize = 12;
	constexpr uint32_t kInk = 0xFFFFFFFFu;
	auto bitmap = spd::makeRef<watabou::noosa::Bitmap>(kSize, kSize, 0u);
	bitmap->fillRect(0, 0, kSize, 1, kInk);
	bitmap->fillRect(0, kSize - 1, kSize, 1, kInk);
	bitmap->fillRect(0, 0, 1, kSize, kInk);
	bitmap->fillRect(kSize - 1, 0, 1, kSize, kInk);

	if (isChecked) {
		bitmap->fillRect(2, 6, 3, 2, kInk);
		bitmap->fillRect(4, 8, 3, 2, kInk);
		bitmap->fillRect(6, 5, 2, 2, kInk);
		bitmap->fillRect(7, 3, 2, 2, kInk);
		bitmap->fillRect(8, 2, 2, 2, kInk);
	}

	slot = spd::makeRef<watabou::noosa::Texture>(bitmap);
	return slot;
}

spd::Ref<watabou::noosa::Image> checkBoxIcon(bool isChecked) {
	return spd::makeRef<watabou::noosa::Image>(checkBoxTexture(isChecked));
}

}  // namespace

CheckBox::CheckBox(const std::string& label, int size)
    : RedButton(label, size) {}

spd::Ref<CheckBox> CheckBox::create(const std::string& label, int size) {
	auto checkBox = spd::makeRef<CheckBox>(label, size);
	checkBox->init();
	return checkBox;
}

bool CheckBox::checked() const {
	return checked_;
}

void CheckBox::checked(bool value) {
	if (checked_ != value) {
		checked_ = value;
		if (icon_) {
			// Java: icon.copy( Icons.get( checked ? CHECKED : UNCHECKED ) );
			icon_->copy(*checkBoxIcon(checked_));
		}
	}
}

void CheckBox::createChildren() {
	RedButton::createChildren();
	if (checkBoxInitialized_) {
		return;
	}
	checkBoxInitialized_ = true;

	icon(checkBoxIcon(checked_));
}

void CheckBox::layout() {
	RedButton::layout();

	if (text_ == nullptr || icon_ == nullptr) {
		return;
	}

	float margin = (height_ - text_->heightScaled()) / 2.0f;
	text_->x = x_ + margin;
	text_->y = y_ + margin;
	scenes::PixelScene::align(text_.get());

	margin = (height_ - icon_->height) / 2.0f;
	icon_->x = x_ + width_ - margin - icon_->width;
	icon_->y = y_ + margin;
	scenes::PixelScene::align(icon_.get());

	int size = 9;
	while (width_ > 0.0f &&
	       text_->x + text_->widthScaled() > icon_->x) {
		--size;
		// Port guard: renderTextBlock clamps at pixel size 1, so without
		// this the Java loop could never terminate for a tiny button.
		if (size <= 0) {
			break;
		}
		remove(text_);
		text_ = scenes::PixelScene::renderTextBlock(text_->text(), size);
		margin = (height_ - text_->heightScaled()) / 2.0f;
		text_->x = x_ + margin;
		text_->y = y_ + margin;
		scenes::PixelScene::align(text_.get());
		add(text_);
	}
}

void CheckBox::onClick() {
	RedButton::onClick();
	checked(!checked_);
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
