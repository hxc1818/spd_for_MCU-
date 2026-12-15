// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndOptionsCondensed.
// See WndOptionsCondensed.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptionsCondensed.h"

#include <cmath>
#include <vector>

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

WndOptionsCondensed::WndOptionsCondensed(
    const std::string& title, const std::string& message,
    const std::vector<std::string>& options)
    : WndOptions(title, message, options) {
	// Java's WndOptions constructor dispatches to this class's layoutBody().
	// C++ cannot dispatch to a subclass from a base constructor, so the base
	// laid the body out with WndOptions::layoutBody; rebuild it now that the
	// dynamic type is complete.
	clearBody();
	layoutBody(bodyPos_, message, options);
}

WndOptionsCondensed::WndOptionsCondensed(
    spd::Ref<watabou::noosa::Image> icon, const std::string& title,
    const std::string& message, const std::vector<std::string>& options)
    : WndOptions(icon, title, message, options) {
	clearBody();
	layoutBody(bodyPos_, message, options);
}

void WndOptionsCondensed::layoutBody(
    float pos, const std::string& message,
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

	std::vector<spd::Ref<ui::RedButton>> buttons;

	for (size_t i = 0; i < options.size(); ++i) {
		const int index = static_cast<int>(i);
		spd::Ref<ui::RedButton> btn = ui::RedButton::create(options[i]);
		btn->setOnClick([this, index]() {
			// Java: hide(); onSelect(index) -- see WndOptions.cpp for the
			// ordering note.
			onSelect(index);
			hide();
		});
		if (hasIcon(index)) btn->icon(getIcon(index));
		btn->enable(enabled(index));
		btn->setSize(btn->reqWidth(), static_cast<float>(BUTTON_HEIGHT));
		add(btn);
		buttons.push_back(btn);
	}

	std::vector<spd::Ref<ui::RedButton>> curRow;
	float widthLeftThisRow = static_cast<float>(widthPx);

	while (!buttons.empty()) {
		spd::Ref<ui::RedButton> btn = buttons.front();

		widthLeftThisRow -= btn->width();
		if (curRow.empty()) {
			curRow.push_back(btn);
			buttons.erase(buttons.begin());
		} else {
			widthLeftThisRow -= static_cast<float>(MARGIN);
			if (widthLeftThisRow >= 0.0f) {
				curRow.push_back(btn);
				buttons.erase(buttons.begin());
			}
		}

		// Layout the current row. Java caps it at 5 buttons but the code
		// works with more.
		if (buttons.empty() || widthLeftThisRow <= 0.0f ||
		    curRow.size() >= 5u) {
			// Re-use the variable for laying out the buttons.
			widthLeftThisRow =
			    static_cast<float>(widthPx) -
			    static_cast<float>(curRow.size() - 1);
			for (const spd::Ref<ui::RedButton>& b : curRow) {
				widthLeftThisRow -= b->width();
			}

			// While there is space, grow the shortest button(s).
			while (widthLeftThisRow > 0.0f) {
				std::vector<spd::Ref<ui::RedButton>> shortest;
				spd::Ref<ui::RedButton> secondShortest;

				for (const spd::Ref<ui::RedButton>& b : curRow) {
					if (shortest.empty()) {
						shortest.push_back(b);
					} else if (b->width() < shortest.front()->width()) {
						secondShortest = shortest.front();
						shortest.clear();
						shortest.push_back(b);
					} else if (b->width() == shortest.front()->width()) {
						shortest.push_back(b);
					} else if (!secondShortest ||
					           secondShortest->width() > b->width()) {
						secondShortest = b;
					}
				}

				float widthToGrow = 0.0f;
				if (!secondShortest) {
					widthToGrow = widthLeftThisRow /
					              static_cast<float>(shortest.size());
					widthLeftThisRow = 0.0f;
				} else {
					widthToGrow =
					    secondShortest->width() - shortest.front()->width();
					if ((widthToGrow *
					     static_cast<float>(shortest.size())) >=
					    widthLeftThisRow) {
						widthToGrow = widthLeftThisRow /
						              static_cast<float>(shortest.size());
						widthLeftThisRow = 0.0f;
					} else {
						widthLeftThisRow -=
						    widthToGrow *
						    static_cast<float>(shortest.size());
					}
				}

				for (const spd::Ref<ui::RedButton>& toGrow : shortest) {
					toGrow->setRect(0.0f, 0.0f,
					                toGrow->width() + widthToGrow,
					                toGrow->height());
				}
			}

			// Finally set positions.
			float x = 0.0f;
			for (const spd::Ref<ui::RedButton>& b : curRow) {
				b->setRect(x, pos, b->width(), b->height());
				x += b->width() + 1.0f;
			}

			// Move to the next line and reset.
			pos += static_cast<float>(BUTTON_HEIGHT + MARGIN);
			widthLeftThisRow = static_cast<float>(widthPx);
			curRow.clear();
		}
	}

	resize(widthPx, static_cast<int>(pos - static_cast<float>(MARGIN)));
}

bool WndOptionsCondensed::hasInfo(int index) {
	// Java: does nothing here, no room.
	(void)index;
	return false;
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
