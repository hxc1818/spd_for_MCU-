// SPD-MCU -- port of the nested window
// com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic
// .ScrollOfMetamorphosis$WndMetamorphChoose (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfMetamorphosis.java (:107-172).
//
// WHAT THIS IS: the talent picker a Scroll of Metamorphosis opens. It shows an
// IconTitle for the scroll, the "choose a talent" description and a
// TalentsPane in METAMORPH_CHOOSE mode over the hero's class talents (with the
// hero's already-metamorphosed replacements applied). On BACK it asks for
// confirmation while the scroll was identified by use.
//
// PORT NOTES / SEAMS
//   * Java nests this window inside ScrollOfMetamorphosis; the port keeps it
//     as a windows/ class (the Wave 58 lane B brief). ITEM's protected static
//     curItem is read through ScrollOfMetamorphosis::currentItem().
//   * INSTANCE is a raw borrow (Java's static field is a plain reference); it
//     is cleared by hide() and the destructor so it can never dangle.
//   * Java's offset() override re-lays out the pane. Window::offset is not
//     virtual in the port, so the override is only reachable through the
//     concrete type (kept for faithfulness, documented seam).
//   * Clicking a talent button still runs TalentButton::onClick, whose
//     METAMORPH_CHOOSE/METAMORPH_REPLACE branches are TODOs (TalentButton.* is
//     outside this lane's files); WndMetamorphReplace itself is ported.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentsPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

// Java: public static class WndMetamorphChoose extends Window (:107).
class WndMetamorphChoose : public ui::Window {
public:
	// Java binary name (SPD_REGISTER_WINDOW / makeRestorableWindow key). The
	// class is nested in ScrollOfMetamorphosis in Java.
	static constexpr const char* JAVA_NAME =
	    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	    "ScrollOfMetamorphosis$WndMetamorphChoose";

	WndMetamorphChoose();
	~WndMetamorphChoose() override;

	// Java: public static WndMetamorphChoose INSTANCE; (:109)
	static WndMetamorphChoose* INSTANCE;

	// Java (:151-155). Port note: INSTANCE is cleared before the base hide()
	// because hiding may destroy this window.
	void hide() override;

	// Java (:157-165).
	void onBackPressed() override;

	// Java (:167-171). Non-virtual in the port's Window (see the header note).
	void offset(int dx, int dy);

private:
	// Java: TalentsPane pane; (:111)
	spd::Ref<ui::TalentsPane> pane;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
