// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndTitledMessage.
// See WndTitledMessage.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"

#include <cmath>

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// BitmapText wraps in unscaled font pixels; convert a screen-pixel width.
int wrapWidth(const watabou::noosa::BitmapText& text, int screenWidth) {
	const float sx = text.scale.x > 0.0f ? text.scale.x : 1.0f;
	return static_cast<int>(
	    std::lround(static_cast<float>(screenWidth) / sx));
}

}  // namespace

TextTitleBar::TextTitleBar(const std::string& title) {
	label_ = scenes::PixelScene::renderTextBlock(title, 9);
	label_->hardlight(ui::Window::TITLE_COLOR);
	add(label_);
}

void TextTitleBar::layout() {
	if (!label_) return;

	label_->maxWidth(wrapWidth(*label_, static_cast<int>(width_)));
	label_->x = x_;
	label_->y = y_;
	scenes::PixelScene::align(label_.get());

	// IconTitle's height is max(icon height, label height); there is no icon.
	height_ = label_->heightScaled();
}

WndTitledMessage::WndTitledMessage(
    spd::Ref<watabou::noosa::ui::Component> titlebar,
    const std::string& message)
    : Window() {
	int widthPx = WIDTH_MIN;

	titlebar->setRect(0.0f, 0.0f, static_cast<float>(widthPx), 0.0f);
	add(titlebar);

	spd::Ref<watabou::noosa::BitmapText> textBlock =
	    scenes::PixelScene::renderTextBlock(std::string(), 6);
	// SEAM: Java calls text.setHightlighting(false) when this is false.
	// BitmapText has no highlighting markup mode yet, so there is nothing to
	// turn off -- the branch is kept so subclasses keep the Java contract.
	if (!useHighlighting()) {
		// no-op until the markup renderer exists
	}
	textBlock->text(message);
	textBlock->maxWidth(wrapWidth(*textBlock, widthPx));
	textBlock->x = titlebar->left();
	textBlock->y = titlebar->bottom() + 2.0f * static_cast<float>(GAP);
	add(textBlock);

	while (scenes::PixelScene::landscape() &&
	       textBlock->y + textBlock->heightScaled() > targetHeight() &&
	       widthPx < WIDTH_MAX) {
		widthPx += 20;
		titlebar->setRect(0.0f, 0.0f, static_cast<float>(widthPx), 0.0f);
		textBlock->x = titlebar->left();
		textBlock->y = titlebar->bottom() + 2.0f * static_cast<float>(GAP);
		textBlock->maxWidth(wrapWidth(*textBlock, widthPx));
	}

	// Java calls bringToFront(titlebar) so the title draws over the message.
	// Here they never overlap (the message starts below the title bar), and
	// reordering would move the title bar after the message block, so the
	// add() order is kept.

	resize(widthPx,
	       static_cast<int>(textBlock->y + textBlock->heightScaled()) + 2);
}

WndTitledMessage::WndTitledMessage(const std::string& title,
                                   const std::string& message)
    : WndTitledMessage(spd::makeRef<TextTitleBar>(title), message) {}

WndTitledMessage::WndTitledMessage(spd::Ref<watabou::noosa::Image> icon,
                                   const std::string& title,
                                   const std::string& message)
    : WndTitledMessage(spd::makeRef<TextTitleBar>(title), message) {
	// SEAM: Java wraps the icon in IconTitle(icon, title). IconTitle is not
	// ported, so the title is rendered as text and the icon is dropped.
	(void)icon;
}

bool WndTitledMessage::useHighlighting() {
	return true;
}

float WndTitledMessage::targetHeight() {
	return scenes::PixelScene::MIN_HEIGHT_L - 10.0f;
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
