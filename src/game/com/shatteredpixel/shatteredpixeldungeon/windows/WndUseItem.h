// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndUseItem (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndUseItem.java
//
// WHAT THIS IS: the item-detail window extended with the item's action
// buttons. Buttons are packed into rows of at most three; leftover row width is
// distributed by repeatedly growing the shortest button(s). The window also
// reserves 16 px at the top-right for the item journal button.
//
// PORT NOTES / SEAMS
//   * layoutButtons() is private static in Java; it is public here so the
//     headless test can exercise the row-packing geometry (port-only
//     visibility).
//   * SEAM: InventoryPane and ItemJournalButton are not ported. The targeting
//     call and the journal button are TODOs; every other branch is real.
//   * Java hides the window first in the click handler. The port performs the
//     state changes first and hides last, because hide() destroys the window
//     and the button running the callback (the WndOptions.cpp rule).
#pragma once

#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndUseItem : public WndInfoItem {
public:
	// Java: private static final float BUTTON_HEIGHT = 16; GAP = 2;
	static constexpr float BUTTON_HEIGHT = 16.0f;
	static constexpr float BUTTON_GAP = 2.0f;

	// Java: public WndUseItem( final Window owner, final Item item )
	WndUseItem(ui::Window* ownerArg, spd::Ref<items::Item> itemArg);

	// Java: public Window owner; public Item item;
	// `owner` is a non-owning borrow (Java's reference; the scene owns it).
	ui::Window* owner = nullptr;
	spd::Ref<items::Item> item;

	// Java: private static float layoutButtons(ArrayList<RedButton> buttons,
	//                                          float width, float y)
	// Port-only visibility: called by tests.
	static float layoutButtons(std::vector<spd::Ref<ui::RedButton>>& buttons,
	                           float widthArg, float y);

protected:
	bool isUseItem() const override { return true; }

private:
	void addActionButton(const spd::String& action);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
