// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.windows.WndList.
// See WndList.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndList.h"

#include <cmath>

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/BitmapText.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Java: private static final int WIDTH = 120, MARGIN = 4, GAP = 4.
constexpr int WIDTH = 120;
constexpr int MARGIN = 4;
constexpr int GAP = 4;

int wrapWidth(const watabou::noosa::BitmapText& text, int screenWidth) {
	const float sx = text.scale.x > 0.0f ? text.scale.x : 1.0f;
	return static_cast<int>(
	    std::lround(static_cast<float>(screenWidth) / sx));
}

}  // namespace

WndList::WndList(const std::vector<std::string>& items) : Window() {
	float pos = static_cast<float>(MARGIN);
	// Java keeps dotWidth at 0; it is a leftover from the pre-4.0.3 list and is
	// still added to the final width, so the port keeps it too.
	float dotWidth = 0.0f;
	float maxWidth = 0.0f;

	for (size_t i = 0; i < items.size(); ++i) {
		if (i > 0) {
			pos += static_cast<float>(GAP);
		}

		spd::Ref<watabou::noosa::BitmapText> item =
		    scenes::PixelScene::renderTextBlock("-" + items[i], 6);
		item->x = static_cast<float>(MARGIN);
		item->y = pos;
		item->maxWidth(wrapWidth(*item, WIDTH - MARGIN * 2));
		add(item);

		pos += item->heightScaled();
		const float w = item->widthScaled();
		if (w > maxWidth) {
			maxWidth = w;
		}
	}

	resize(static_cast<int>(maxWidth + dotWidth + MARGIN * 2),
	       static_cast<int>(pos + MARGIN));
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
