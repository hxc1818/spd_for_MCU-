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
// PORT NOTE / SEAM: Java extends windows.WndTabbed, which is NOT ported in
// this tree (this wave may not add it). This class therefore keeps the window
// contract -- blocker, title, all message bodies -- on top of
// WndTitledMessage, joining the pages with a blank line instead of tabs. When
// WndTabbed lands, replace the body with the tab layout and select(0); the
// public constructor does not change. numToNumeral() is already ported below
// so the tab labels can be reused verbatim.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {
namespace changelist {

class WndChangesTabbed : public windows::WndTitledMessage {
public:
	// Java: public WndChangesTabbed( Image icon, String title,
	//                               String... messages )
	WndChangesTabbed(spd::Ref<watabou::noosa::Image> icon,
	                 const std::string& title,
	                 const std::vector<std::string>& messages);

	// Java: private String numToNumeral( int num ) -- ported even though the
	// tab bar itself is deferred (see the header note).
	static std::string numToNumeral(int num);
};

}  // namespace changelist
}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
