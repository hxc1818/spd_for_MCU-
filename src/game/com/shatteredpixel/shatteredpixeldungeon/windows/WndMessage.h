// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndMessage (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndMessage.java
//
// WHAT THIS IS: the smallest SPD dialog -- a plain text message in a window
// chrome. The text wraps to a narrow column, and in landscape the column grows
// in 20 px steps while the block is taller than 120 px.
//
// PORT NOTES
//   * RenderedTextBlock is replaced by BitmapText (PixelScene::renderTextBlock),
//     the port's text helper. Its wrap width is expressed in unscaled font
//     pixels, so the Java screen-pixel widths are divided by the text scale.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndMessage : public ui::Window {
public:
	explicit WndMessage(const std::string& text);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
