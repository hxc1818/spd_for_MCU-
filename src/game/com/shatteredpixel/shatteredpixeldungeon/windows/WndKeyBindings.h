// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndKeyBindings
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndKeyBindings.java
//
// WHAT THIS IS: the key-binding editor -- a four-column header (action, key
// 1..3) over a scrollable list of BindingItems, the Default/Confirm/Cancel
// buttons, and the WndChangeBinding popup that captures the next key press for
// one of the three slots.
//
// PORT NOTES / SEAMS
//   * KeyBindings in this tree has getKeyName() and the keyboard map, but no
//     controller maps. A local keyName() wraps getKeyName() (HAL semantic
//     codes are the port's key codes).
//   * GameAction::allActions() is not exposed, so the action list is derived
//     from the default and current binding maps, unique-preserving order;
//     actions with no binding are moved to the end exactly as Java does.
//   * Controller bindings are not ported: ControllerHandler IS ported, but
//     hal.h produces no controller key events and KeyBindings keeps only the
//     keyboard map, so WndKeyBindings(true) shows the keyboard table.
//   * RenderedTextBlock is replaced by BitmapText, so setHightlighting(false)
//     and CENTER_ALIGN have no direct equivalent (positions are computed
//     instead).
//   * Java overrides Window.onSignal; the port's Window has a private key
//     listener, so WndChangeBinding installs its own KeyEvent listener.
//   * WndKeyBindings::offset SHADOWS the non-virtual Window::offset.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/input/GameAction.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndKeyBindings : public ui::Window {
public:
	explicit WndKeyBindings(bool controller);

	// Java: @Override public void offset( int xOffset, int yOffset ).
	void offset(int xOffset, int yOffset);

	void onBackPressed() override;

	// -fno-rtti message seam (the Item/Buff pattern): the class record for
	// Messages.get(WndKeyBindings.class, ...) used by Toolbar and the HUD tags.
	static const messages::MessageClass* staticMessageClass();

private:
	class BindingItem;
	class WndChangeBinding;

	static constexpr int WIDTH = 135;
	static constexpr int BTN_HEIGHT = 16;

	static constexpr int COL1_CENTER = WIDTH / 5;
	static constexpr int COL2_CENTER = 5 * WIDTH / 10;
	static constexpr int COL3_CENTER = 7 * WIDTH / 10;
	static constexpr int COL4_CENTER = 9 * WIDTH / 10;

	spd::Ref<watabou::noosa::ui::Component> bindingsList;
	std::vector<spd::Ref<BindingItem>> listItems;

	spd::LinkedHashMap<int, watabou::input::GameAction> changedBindings;

	static bool controller_;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
