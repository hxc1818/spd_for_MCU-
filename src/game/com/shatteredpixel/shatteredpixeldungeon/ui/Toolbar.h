// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Toolbar
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/Toolbar.java
//   (915 Java lines, including the nested Tool, QuickslotTool, SlotSwapTool
//   and PickedUpItem classes and the static informer CellSelector.Listener).
//
// WHAT THIS IS: the bottom HUD bar -- wait, search, inventory and six
// quickslot buttons, plus the quickslot swapper and the "item picked up"
// animation. layout() picks between the three bar modes (SPLIT, GROUP,
// CENTER), sizes the visible quickslot count from the UI camera width, and
// honours the toolbar-flip setting.
//
// CONSTRUCTOR / CHILD SPLIT
//   Java's constructor runs Component's createChildren(). C++ cannot dispatch
//   to a virtual from a constructor, so Toolbar's constructor is trivial:
//   create() calls init(), and createChildren() builds every child and then
//   performs the Java constructor tail (instance = this;
//   height = btnInventory.height()). The nested Tool classes follow exactly
//   the same pattern (their frame arguments are stored and applied once
//   createChildren() runs).
//
// SEAMS / TODOs (each names the missing Java class)
//   * QuickSlotButton is wired (QuickslotTool creates, adds and forwards
//     setRect/slotMargins/alpha/enable, and layout sets lastVisible). The
//     hidden quickslot-selector button still needs WndBag/RadialMenu.
//   * RadialMenu is ported but the quickslot / container / item radial menu
//     flows are TODO because WndBag, WndUseItem and WndMessage are not.
//   * WndBag, WndKeyBindings, WndMessage, WndQuickBag and WndUseItem are not
//     ported: the hidden selector buttons and the inventory click paths are
//     TODO.
//   * CellSelector is not ported: the static informer listener and the
//     search/examine flow (GameScene.selectCell/examineCell) are TODO.
//   * InventoryPane exists but GameScene.toggleInvPane and
//     InventoryPane.clearTargetingSlot are not wired from Toolbar yet.
//   * GameScene.cancel() is not in the port: the Java guard is omitted and
//     marked with a TODO at the call sites.
//   * Assets.Interfaces.TOOLBAR is only a path constant, so the toolbar atlas
//     is a cached 256x32 placeholder Texture (the same approach Icons uses).
//   * KeyBindings.getKeyName is not ported (only the SPDAction bridge is).
//   * Game.reportException is not ported: an invalid toolbar-mode string
//     falls back to the Java catch default instead.
//   * Button's hoverText()/secondaryTooltipAction() are not virtual in the
//     C++ Button, so the Tool overrides stay TODO comments.
//
// OTHER DEVIATIONS
//   * Java has both a Tool field `icon` and a method `icon(...)`; the field is
//     `icon_` here while the method keeps Java's name.
//   * SlotSwapTool.SWAP_INSTANCE is a raw pointer: in Java it is a
//     non-owning reference too (the Toolbar owns the button).
//   * Toolbar.update() iterates members and filters `instanceof Tool`. The
//     RP2350 build disables RTTI, so the port enables its typed Tool refs
//     directly; the set of objects is identical.
//   * update() also guards a null Dungeon.hero, where Java would throw; the
//     game only builds a Toolbar in-game, so the guard is unobservable.
#pragma once

#include <array>
#include <cstdint>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
}  // namespace items

namespace ui {

// Written concurrently by another worker; only forward-declared here (see the
// header note above).
class QuickSlotButton;

class Toolbar : public watabou::noosa::ui::Component {
public:
	// Java: public enum Mode { SPLIT, GROUP, CENTER }
	enum class Mode { SPLIT, GROUP, CENTER };

	Toolbar() = default;
	~Toolbar() override;

	// makeRef + init(). Java's constructor is public; like every Component in
	// this port, the children only exist after init().
	static spd::Ref<Toolbar> create();

	void destroy() override;
	void update() override;

	// Java: public static void updateLayout()
	static void updateLayout();

	void alpha(float value);
	void pickup(items::Item* item, int cell);

	// Java: public boolean examining = false;
	bool examining = false;

	// Java: public static boolean swappedQuickslots = false;
	inline static bool swappedQuickslots = false;

	// Java: public static class SlotSwapTool extends Tool
	class SlotSwapTool;
	// Java: public static SlotSwapTool SWAP_INSTANCE;
	inline static SlotSwapTool* SWAP_INSTANCE = nullptr;

	// Java: public static class PickedUpItem extends ItemSprite
	class PickedUpItem;

protected:
	void createChildren() override;
	void layout() override;

private:
	// Java: private static class Tool extends Button
	class Tool;
	// Java: private static class QuickslotTool extends Tool
	class QuickslotTool;
	// The anonymous Tool subclasses of createChildren(), named so C++ can
	// override their hooks.
	class WaitTool;
	class SearchTool;
	class InventoryTool;
	// The anonymous Button subclass for the rest keybind.
	class RestButton;

	// Java: private Tool btnWait, btnSearch, btnInventory;
	spd::Ref<Tool> btnWait;
	spd::Ref<Tool> btnSearch;
	spd::Ref<Tool> btnInventory;
	// Java: private QuickslotTool[] btnQuick;
	std::array<spd::Ref<QuickslotTool>, QuickSlot::SIZE> btnQuick;
	// Java: private SlotSwapTool btnSwap;
	spd::Ref<SlotSwapTool> btnSwap;
	// Java: private PickedUpItem pickedUp;
	spd::Ref<PickedUpItem> pickedUp;

	// Java: private boolean lastEnabled = true;
	bool lastEnabled = true;

	// Java: private static Toolbar instance;
	inline static Toolbar* instance = nullptr;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
