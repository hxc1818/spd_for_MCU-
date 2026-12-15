// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndOptions.
// See WndOptions.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"

#include <cmath>

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/watabou/noosa/BitmapText.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

int wrapWidth(const watabou::noosa::BitmapText& text, int screenWidth) {
	const float sx = text.scale.x > 0.0f ? text.scale.x : 1.0f;
	return static_cast<int>(
	    std::lround(static_cast<float>(screenWidth) / sx));
}

}  // namespace

WndOptions::WndOptions(const std::string& title, const std::string& message,
                       const std::vector<std::string>& options)
    : Window() {
	const int widthPx =
	    scenes::PixelScene::landscape() ? WIDTH_L : WIDTH_P;

	float pos = static_cast<float>(MARGIN);
	// Java: if (title != null) -- the port treats an empty title as absent.
	if (!title.empty()) {
		spd::Ref<watabou::noosa::BitmapText> tfTitle =
		    scenes::PixelScene::renderTextBlock(title, 9);
		tfTitle->hardlight(TITLE_COLOR);
		tfTitle->x = static_cast<float>(MARGIN);
		tfTitle->y = pos;
		tfTitle->maxWidth(wrapWidth(*tfTitle, widthPx - MARGIN * 2));
		add(tfTitle);

		pos = tfTitle->y + tfTitle->heightScaled() +
		      2.0f * static_cast<float>(MARGIN);
	}

	bodyPos_ = pos;
	bodyStart_ = length;
	layoutBody(pos, message, options);
}

WndOptions::WndOptions(spd::Ref<watabou::noosa::Image> icon,
                       const std::string& title,
                       const std::string& message,
                       const std::vector<std::string>& options)
    : WndOptions(title, message, options) {
	// SEAM: Java builds an IconTitle(icon, title) here. IconTitle is not
	// ported, so the icon is dropped; the title text is laid out by the
	// delegating constructor (which keeps the MARGIN top offset instead of
	// IconTitle's 0).
	(void)icon;
}

void WndOptions::layoutBody(float pos, const std::string& message,
                            const std::vector<std::string>& options) {
	const int widthPx =
	    scenes::PixelScene::landscape() ? WIDTH_L : WIDTH_P;

	spd::Ref<watabou::noosa::BitmapText> tfMessage =
	    scenes::PixelScene::renderTextBlock(std::string(), 6);
	tfMessage->text(message);
	tfMessage->maxWidth(wrapWidth(*tfMessage, widthPx));
	tfMessage->x = 0.0f;
	tfMessage->y = pos;
	add(tfMessage);

	pos = tfMessage->y + tfMessage->heightScaled() +
	      2.0f * static_cast<float>(MARGIN);

	for (size_t i = 0; i < options.size(); ++i) {
		const int index = static_cast<int>(i);
		spd::Ref<ui::RedButton> btn = ui::RedButton::create(options[i]);
		btn->setOnClick([this, index]() {
			// Java: hide(); onSelect(index). The port calls onSelect()
			// first: hide() destroys this window (and this button) at once,
			// and Java's GC is what keeps the receiver alive there.
			onSelect(index);
			hide();
		});
		if (hasIcon(index)) btn->icon(getIcon(index));
		btn->multiline = true;
		add(btn);

		btn->setRect(0.0f, pos, static_cast<float>(widthPx),
		             static_cast<float>(BUTTON_HEIGHT));

		if (hasInfo(index)) {
			// SEAM: Java shrinks this button by BUTTON_HEIGHT and adds an
			// IconButton(Icons.INFO). Neither IconButton nor Icons is
			// ported, so the button keeps the full width and onInfo() has
			// no trigger yet.
		}

		btn->enable(enabled(index));

		pos += static_cast<float>(BUTTON_HEIGHT + MARGIN);
	}

	resize(widthPx, static_cast<int>(pos - static_cast<float>(MARGIN)));
}

bool WndOptions::enabled(int index) {
	(void)index;
	return true;
}

void WndOptions::onSelect(int index) {
	(void)index;
}

bool WndOptions::hasInfo(int index) {
	(void)index;
	return false;
}

void WndOptions::onInfo(int index) {
	(void)index;
}

bool WndOptions::hasIcon(int index) {
	(void)index;
	return false;
}

spd::Ref<watabou::noosa::Image> WndOptions::getIcon(int index) {
	(void)index;
	return nullptr;
}

void WndOptions::clearBody() {
	while (length > bodyStart_) {
		remove(get(length - 1));
	}
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
