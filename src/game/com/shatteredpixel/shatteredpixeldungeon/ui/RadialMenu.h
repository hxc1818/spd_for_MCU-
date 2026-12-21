// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.RadialMenu
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   RadialMenu.java
//
// WHAT THIS IS: the radial option picker used with a controller or mouse. A
// blank, full-screen Window draws an inner/outer ring, the option icons, a
// selection arc, a title and a description; pointer/controller movement picks
// the closest slot. Left click confirms, long click/right click confirms with
// `alt`.
//
// PORT NOTES
//   * Assets.Interfaces.RADIAL_MENU resolves through UiAtlas (which is
//     Texture::get with a retry). getBGTexture() frames it with the exact Java
//     source rectangles; without the HAL asset loader a neutral grey fallback
//     of the real 512x256 atlas size keeps the same geometry.
//   * Java's String[]/Image[] become std::vector. Java would throw
//     ArrayIndexOutOfBounds on a short icon array; the port refuses loudly with
//     the same Java exception name.
//   * Java's anonymous Button becomes the nested SelectorButton; it can reach
//     the menu's private state because a C++ nested class is a member.
//   * Cursor.getCursorDelta() exists but currently returns (0,0) (the HAL has
//     no pointer delta), so mouse-driven selection only reacts to controller
//     input until a delta source lands -- see Cursor.h.
//   * `synchronized` is dropped: the port is single-threaded.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace effects {
class CircleArc;
}  // namespace effects

namespace ui {

class RenderedTextBlock;

class RadialMenu : public Window {
public:
	// Java: public RadialMenu( String title, String desc,
	//                          String[] optionTexts, Image[] optionIcons )
	RadialMenu(const std::string& title, const std::string& desc,
	           const std::vector<std::string>& optionTexts,
	           const std::vector<spd::Ref<watabou::noosa::Image>>& optionIcons);

	// Java: public void onSelect( int idx, boolean alt ) {}
	virtual void onSelect(int idx, bool alt);

	// Java: @Override public void destroy()
	void destroy() override;

	// Java: @Override public synchronized void update()
	void update() override;

private:
	// Java's anonymous Button in the constructor.
	class SelectorButton;

	// Java: private static Image getBGTexture( int size, boolean inner )
	static spd::Ref<watabou::noosa::Image> getBGTexture(int size, bool inner);

	// Java fields.
	int slots = 0;
	float targetAngle = 0.0f;
	watabou::utils::PointF center;
	spd::Ref<effects::CircleArc> selectionArc;
	spd::Ref<RenderedTextBlock> titleTxt;
	spd::Ref<RenderedTextBlock> descTxt;
	std::vector<std::string> texts;
	std::vector<spd::Ref<watabou::noosa::Image>> icons;
	int selectedIdx = -1;

	// Java: private PointF mousePos = new PointF();
	watabou::utils::PointF mousePos;
	// Java: private boolean first = true;
	bool first = true;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
