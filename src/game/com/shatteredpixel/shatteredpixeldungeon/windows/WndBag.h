// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndBag (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndBag.java
//
// WHAT THIS IS: the inventory window. It is a WndTabbed whose content is a
// grid of InventorySlots (equipped gear first, then the bag's items, then free
// space), with a title row showing gold/energy and one icon tab per bag. It
// also defines ItemSelector, the callback interface other windows use to pick
// an item from the inventory.
//
// PORT NOTES / SEAMS
//   * Belongings::getBags() is not ported, so WndBag walks the belongings
//     iterator itself (backpack first, then every nested Bag) to create the
//     bag tabs, exactly like Java's getBags() loop.
//   * The slot click branches are wired to the real windows: WndUseItem for
//     left click, RightClickMenu for right click, QuickSlotButton::set() and
//     WndInfoItem for long click.
//   * BagSlot/BagTab are nested classes defined in the .cpp so they can reach
//     WndBag's private state (Java's inner classes do this implicitly).
//   * WndBag::INSTANCE is a raw Window* (Java keeps a plain reference). It is
//     cleared by hide() and by the destructor, so a window destroyed without
//     hide() cannot leave it dangling.
//   * Window has no virtual onSignal in the C++ port (it owns a private key
//     listener), so Java's INVENTORY-key shortcut is a separate key listener,
//     the same pattern as WndTabbed's tab listener.
//   * PixelScene::renderTextBlock returns BitmapText (the embedded bitmap font
//     replaces PixelScene.pixelFont); ui::RenderedTextBlock is available where
//     token/highlighting layout is needed.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTabbed.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndBag : public WndTabbed {
public:
	// Java: public abstract static class ItemSelector
	class ItemSelector {
	public:
		virtual ~ItemSelector() = default;

		virtual std::string textPrompt() = 0;
		// Java: public Class<? extends Bag> preferredBag() -- registry entry
		// stands in for the Class object (-fno-rtti).
		virtual const spd::Class* preferredBag() { return nullptr; }
		virtual bool hideAfterSelecting() { return true; }
		virtual bool itemSelectable(spd::Ref<items::Item> item) = 0;
		virtual void onSelect(spd::Ref<items::Item> item) = 0;
	};

	// Java: public static Window INSTANCE; -- a raw borrow in the port.
	static ui::Window* INSTANCE;

	explicit WndBag(items::bags::Bag* bag);
	WndBag(items::bags::Bag* bag,
	       spd::Ref<ItemSelector> selector);
	~WndBag() override;

	void destroy() override;

	spd::Ref<ItemSelector> getSelector();

	static spd::Ref<WndBag> lastBag(spd::Ref<ItemSelector> selector);
	static spd::Ref<WndBag> getBag(spd::Ref<ItemSelector> selector);

	// Java: public static class Placeholder extends Item
	class Placeholder : public items::Item {
	public:
		explicit Placeholder(int image);

		spd::String name() override;
		bool isIdentified() override;
		bool isEquipped(actors::hero::Hero* hero) override;
		// Port-only: answers the JVM name below for `instanceof` checks
		// (the class is a permanent registry exclusion, see the header note).
		bool isInstanceOf(const char* javaClassName) const override;
	};

	void hide() override;

	// Java: @Override public void onBackPressed() -- tells the selector that
	// nothing was picked, then hides.
	void onBackPressed() override;

protected:
	static constexpr int COLS_P = 5;
	static constexpr int COLS_L = 5;
	static constexpr int SLOT_MARGIN = 1;
	static constexpr int TITLE_HEIGHT = 14;

	static int SLOT_WIDTH_P;
	static int SLOT_WIDTH_L;
	static int SLOT_HEIGHT_P;
	static int SLOT_HEIGHT_L;

	int count = 0;
	int col = 0;
	int row = 0;

	void placeTitle(items::bags::Bag* bag, int width);
	void placeItems(items::bags::Bag* container);
	void placeItem(spd::Ref<items::Item> item);

	void onClick(Tab* tab) override;
	int tabHeight() override;

private:
	class BagSlot;
	class BagTab;
	class InventoryKeyListener;

	spd::Ref<ItemSelector> selector_;
	spd::Ref<watabou::input::KeyEvent::Listener> inventoryListener_;
	int nCols = 0;
	int nRows = 0;
	int slotWidth = 0;
	int slotHeight = 0;

	static items::bags::Bag* lastBag_;

	spd::Ref<watabou::noosa::Image> icon(
	    items::bags::Bag* bag);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
