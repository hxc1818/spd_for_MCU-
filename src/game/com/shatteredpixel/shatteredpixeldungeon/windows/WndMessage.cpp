// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndMessage.
// See WndMessage.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMessage.h"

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

// Java: private static final int WIDTH_MIN = 120, WIDTH_MAX = 220, MARGIN = 4.
constexpr int WIDTH_MIN = 120;
constexpr int WIDTH_MAX = 220;
constexpr int MARGIN = 4;

// BitmapText wraps in unscaled font pixels; the window layout is in screen
// pixels, so convert with the text's own scale (same conversion as
// StyledButton::layout).
int wrapWidth(const watabou::noosa::BitmapText& text, int screenWidth) {
	const float sx = text.scale.x > 0.0f ? text.scale.x : 1.0f;
	return static_cast<int>(
	    std::lround(static_cast<float>(screenWidth) / sx));
}

}  // namespace

WndMessage::WndMessage(const std::string& text) : Window() {
	int widthPx = WIDTH_MIN;

	spd::Ref<watabou::noosa::BitmapText> info =
	    scenes::PixelScene::renderTextBlock(text, 6);
	info->maxWidth(wrapWidth(*info, widthPx - MARGIN * 2));
	info->x = static_cast<float>(MARGIN);
	info->y = static_cast<float>(MARGIN);
	add(info);

	// Java: while (PixelScene.landscape() && info.height() > 120
	//             && width < WIDTH_MAX) { width += 20; info.maxWidth(...); }
	while (scenes::PixelScene::landscape() && info->heightScaled() > 120.0f &&
	       widthPx < WIDTH_MAX) {
		widthPx += 20;
		info->maxWidth(wrapWidth(*info, widthPx - MARGIN * 2));
	}

	resize(static_cast<int>(info->widthScaled()) + MARGIN * 2,
	       static_cast<int>(info->heightScaled()) + MARGIN * 2);
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
