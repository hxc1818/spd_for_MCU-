// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.CheckBox
// (SPN v4.0.3). See CheckBox.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CheckBox.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

// Java: Icons.get( checked ? Icons.CHECKED : Icons.UNCHECKED ). Both frames are
// 12x12 in the icons atlas. Image::copy carries the texture, so each state
// keeps its own Texture wrapper over that shared bitmap: the pixels are the
// real icon either way and the state stays observable on the Image.
//
// The wrapper is keyed by the underlying Bitmap, not cached forever: if the
// icons atlas was a headless fallback when first used, a later real atlas
// replaces it instead of leaving the checkbox pinned to the placeholder.
spd::Ref<watabou::noosa::Image> checkBoxIcon(bool isChecked) {
	static spd::Ref<watabou::noosa::Texture> uncheckedTexture;
	static spd::Ref<watabou::noosa::Texture> checkedTexture;
	static spd::Ref<watabou::noosa::Bitmap> uncheckedBitmap;
	static spd::Ref<watabou::noosa::Bitmap> checkedBitmap;

	spd::Ref<watabou::noosa::Image> icon =
	    ui::get(isChecked ? Icons::CHECKED : Icons::UNCHECKED);

	spd::Ref<watabou::noosa::Texture>& slot =
	    isChecked ? checkedTexture : uncheckedTexture;
	spd::Ref<watabou::noosa::Bitmap>& slotBitmap =
	    isChecked ? checkedBitmap : uncheckedBitmap;
	const spd::Ref<watabou::noosa::Bitmap> source =
	    icon->texture != nullptr ? icon->texture->bitmapRef() : nullptr;
	if (source != nullptr && (slot == nullptr || slotBitmap != source)) {
		slot = spd::makeRef<watabou::noosa::Texture>(source);
		slotBitmap = source;
	}
	if (slot != nullptr) icon->texture = slot;
	return icon;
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
