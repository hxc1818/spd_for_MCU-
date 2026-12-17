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
// SEAMS / TODOs
//   * QuickSlotButton is wired (QuickslotTool creates, adds and forwards
//     setRect/slotMargins/alpha/enable, and layout sets lastVisible).
//   * windows.WndBag, WndQuickBag, WndUseItem, WndMessage and WndKeyBindings
//     are ported now, but the hidden selector buttons (quickslot selector,
//     wait/pickup, inventory selector and the five bag buttons) also need
//     GameScene.toggleInvPane()/cancel()/selectCell()/examineCell() and the
//     anonymous ItemSelector classes, which the GameScene port does not
//     expose: those buttons stay TODO.
//   * scenes.CellSelector is ported, but GameScene has no selectCell()/
//     examineCell() entry point to install it, so the static informer
//     listener and the search/examine flow stay TODO.
//   * InventoryPane exists (with clearTargetingSlot()); the GameScene side
//     (toggleInvPane(), the targeting-slot clear) is not ported, so Toolbar
//     cannot drive it yet.
//   * GameScene.cancel() is not in the port: the Java guard is omitted and
//     marked with a TODO at the call sites.
//   * Assets.Interfaces.TOOLBAR resolves through Texture::get; without the
//     HAL asset loader a cached 256x32 placeholder Texture stands in (the
//     same policy as Icons).
//   * KeyBindings.getKeyName is not ported: KeyBindings.h exposes the binding
//     maps and getFirstKeyForAction; WndKeyBindings computes its own key name.
//   * Game.reportException has no counterpart, but
//     ShatteredPixelDungeon::reportException(message) is the port's
//     diagnostic sink: layout() reports an invalid toolbar-mode string there
//     before falling back to the Java catch default.
//   * Button's hoverText()/secondaryTooltipAction() are virtual now and the
//     Tool overrides are wired (Tooltip shows on hover; the key-name suffix is
//     still a TODO because KeyBindings.getKeyName is not ported).
//   * Toolbar.PickedUpItem is defined in this header (Java declares it public
//     static) because MenuPane::pickup() constructs it; its methods stay in
//     the .cpp.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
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

	// Port-only: QuickSlotButton::refresh() calls
	// SWAP_INSTANCE.updateVisuals() when non-null, but SlotSwapTool is only
	// forward-declared here (its definition lives in Toolbar.cpp).
	static void updateSwapVisuals();

	// Java: public static class PickedUpItem extends ItemSprite (:970-1030).
	// MenuPane::pickup() constructs this, so the class is complete here; the
	// method bodies stay in Toolbar.cpp.
	class PickedUpItem : public sprites::ItemSprite {
	public:
		PickedUpItem();

		void reset(items::Item* item, int cell, float endX, float endY);

		void update() override;

	private:
		// Java: private static final float DURATION = 0.5f;
		static constexpr float DURATION = 0.5f;

		// Java: private float startScale; private float startX, startY;
		//        private float endX, endY; private float left;
		float startScale = 0.0f;
		float startX = 0.0f;
		float startY = 0.0f;
		float endX = 0.0f;
		float endY = 0.0f;
		float left = 0.0f;
	};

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
