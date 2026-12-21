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
//   * The hidden keybind buttons are ported: the quickslot selector, the rest
//     button, the wait/pickup button, the inventory selector and the five bag
//     buttons drive the same flows as Java through GameScene's now-ported
//     cancel()/toggleInvPane()/selectItem()/handleCell() and the Toolbar's
//     static informer (which calls GameScene::examineCell()).
//   * scenes.CellSelector is installed by the search button through
//     GameScene::selectCell(informer).
//   * InventoryPane is driven through GameScene::toggleInvPane() and the
//     selector handoff in GameScene::selectItem().
//   * Assets.Interfaces.TOOLBAR resolves through UiAtlas (Texture::get with a
//     retry); without the HAL asset loader a cached 256x32 placeholder Texture
//     stands in (the same policy as Icons).
//   * KeyBindings::getKeyName is ported for the HAL action codes (see
//     KeyBindings.h); controller bindings have no names because no controller
//     input is ported.
//   * Game.reportException has no counterpart, but
//     ShatteredPixelDungeon::reportException(message) is the port's
//     diagnostic sink: layout() reports an invalid toolbar-mode string there
//     before falling back to the Java catch default.
//   * Button's hoverText()/secondaryTooltipAction() are virtual now and the
//     Tool overrides are wired (Tooltip shows on hover; the key-name suffix
//     uses KeyBindings::getKeyName).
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

		// Port-only test view of the animation state (Java keeps the fields
		// private): the computed start/end anchors, the remaining time and the
		// initial scale.
		struct AnimState {
			float startX;
			float startY;
			float endX;
			float endY;
			float left;
			float startScale;
		};
		AnimState animState() const;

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

	// Port-only test accessor for the flying-item pickup animation (Java
	// keeps the field private).
	PickedUpItem* pickedUpItem() const;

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
	// The anonymous Button subclasses for the hidden keybind buttons:
	// quickslot selector (:107-196), rest (:232-247), wait/pickup (:250-285),
	// inventory selector (:394-482) and the five bag buttons (:485-519).
	class QuickSlotSelectorButton;
	class RestButton;
	class WaitOrPickupButton;
	class InventorySelectorButton;
	class BagButton;
	// Java: private static CellSelector.Listener informer (:725-737).
	class Informer;
	static spd::Ref<Informer> informer();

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
