// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoCell (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndInfoCell.java
//
// WHAT THIS IS: the "examine a tile" window. cellImage() picks the tile image
// (custom tilemap first, then water/pit overrides, then the terrain sheet
// frame); cellName() prefers a custom tilemap's name; the constructor shows an
// IconTitle with both and the tile description plus every visible blob's
// tileDesc().
//
// PORT NOTES / SEAMS
//   * SEAM: Java builds the water image from Dungeon.level.waterTex() (a
//     Texture in Java). The C++ Level::waterTex() is a path string, not a
//     texture, so the water branch falls through to the terrain tile image.
//   * CustomTilemap image()/name()/desc() return nullptr for "no value",
//     which is Java's null.
//   * RenderedTextBlock is constructed directly (the port's text helper).
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndInfoCell : public ui::Window {
public:
	// Java: public static Image cellImage( int cell )
	static spd::Ref<watabou::noosa::Image> cellImage(int cell);
	// Java: public static String cellName( int cell )
	static std::string cellName(int cell);

	// Java: public WndInfoCell( int cell )
	explicit WndInfoCell(int cell);

private:
	// Java: private static final float GAP = 2; WIDTH = 120;
	static constexpr float GAP = 2.0f;
	static constexpr int WIDTH = 120;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
