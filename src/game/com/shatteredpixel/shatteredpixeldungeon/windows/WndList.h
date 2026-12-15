// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndList (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndList.java
//
// WHAT THIS IS: a bulleted list window. Every item becomes a "-item" text
// block, stacked with a gap between entries; the window is as wide as the
// widest block.
//
// PORT NOTES
//   * Java's String[] is std::vector<std::string>.
//   * RenderedTextBlock is replaced by BitmapText; its wrap width is converted
//     from screen pixels to unscaled font pixels.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndList : public ui::Window {
public:
	explicit WndList(const std::vector<std::string>& items);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
