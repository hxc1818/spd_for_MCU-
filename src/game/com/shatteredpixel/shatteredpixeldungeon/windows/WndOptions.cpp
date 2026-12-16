// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndOptions.
// See WndOptions.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"

#include <cmath>
#include <functional>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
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

// Java's anonymous IconButton(Icons.INFO) next to an option with info.
class OptionsInfoButton : public ui::IconButton {
public:
	explicit OptionsInfoButton(std::function<void()> onClick)
	    : IconButton(ui::get(ui::Icons::INFO)), onClick_(std::move(onClick)) {
		init();
	}

protected:
	void onClick() override {
		ui::IconButton::onClick();
		if (onClick_) onClick_();
	}

private:
	std::function<void()> onClick_;
};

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
    : Window() {
	// Java's icon constructor does not delegate: pos starts at 0 and the
	// title is an IconTitle (which reports its own height).
	const int widthPx =
	    scenes::PixelScene::landscape() ? WIDTH_L : WIDTH_P;

	float pos = 0.0f;
	if (!title.empty()) {
		spd::Ref<IconTitle> tfTitle =
		    spd::makeRef<IconTitle>(std::move(icon), title);
		tfTitle->setRect(0.0f, pos, static_cast<float>(widthPx), 0.0f);
		add(tfTitle);

		pos = tfTitle->bottom() + 2.0f * static_cast<float>(MARGIN);
	}

	bodyPos_ = pos;
	bodyStart_ = length;
	layoutBody(pos, message, options);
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

		if (!hasInfo(index)) {
			btn->setRect(0.0f, pos, static_cast<float>(widthPx),
			             static_cast<float>(BUTTON_HEIGHT));
		} else {
			// Java: btn.setRect(0, pos, width-BUTTON_HEIGHT,
			//                   BUTTON_HEIGHT); plus an
			//       IconButton(Icons.INFO) whose click runs onInfo(index).
			btn->setRect(0.0f, pos,
			             static_cast<float>(widthPx - BUTTON_HEIGHT),
			             static_cast<float>(BUTTON_HEIGHT));
			auto info = spd::makeRef<OptionsInfoButton>(
			    [this, index]() { onInfo(index); });
			info->setRect(static_cast<float>(widthPx - BUTTON_HEIGHT), pos,
			              static_cast<float>(BUTTON_HEIGHT),
			              static_cast<float>(BUTTON_HEIGHT));
			add(info);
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
