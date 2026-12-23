// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.changelist.WndChangesTabbed
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/
//   WndChangesTabbed.java
//
// WHAT THIS IS: the multi-message changelist window: one numbered tab (I, II,
// III, ...) per message, plus the same full-screen close-on-click blocker as
// WndChanges.
//
// PORT NOTES:
//   * Java extends windows.WndTabbed; so does this, with the blocker, IconTitle,
//     one RenderedTextBlock per message and a LabeledTab whose select() also
//     toggles its text (a file-local subclass replaces Java's anonymous one).
//   * The message text is a ui::RenderedTextBlock (Java's type) rather than the
//     PixelScene BitmapText seam: maxWidth/height are exactly the Java API.
//   * numToNumeral() is private in Java and public here because the tests pin
//     the tab labels.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTabbed.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {
namespace changelist {

class WndChangesTabbed : public windows::WndTabbed {
public:
	// Java: public WndChangesTabbed( Image icon, String title,
	//                               String... messages )
	WndChangesTabbed(spd::Ref<watabou::noosa::Image> icon,
	                 const std::string& title,
	                 const std::vector<std::string>& messages);

	// Java: private String numToNumeral( int num ) -- the tab labels.
	static std::string numToNumeral(int num);

	// Java: protected static final int WIDTH_MIN = 120; WIDTH_MAX = 220;
	// GAP = 2; kept protected like Java.
protected:
	static constexpr int WIDTH_MIN = 120;
	static constexpr int WIDTH_MAX = 220;
	static constexpr int GAP = 2;

private:
	// Java: private ArrayList<RenderedTextBlock> texts = new ArrayList<>();
	std::vector<spd::Ref<ui::RenderedTextBlock>> texts;
};

}  // namespace changelist
}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
