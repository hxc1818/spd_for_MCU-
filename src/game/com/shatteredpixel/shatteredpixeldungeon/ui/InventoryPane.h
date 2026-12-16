// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.InventoryPane
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   InventoryPane.java
//
// WHAT THIS IS: the in-game inventory overlay. It draws the equipped item row,
// the gold/energy counters (or the selector prompt), the bag buttons and a
// 20-slot grid of the selected bag's contents, plus the targeting crosses used
// when an item is aimed at a character.
//
// PORT NOTES
//   * Two-phase construction (Component.h): Java's constructor path runs
//     createChildren(); here the constructor only registers the singleton and
//     create() does makeRef + init().
//   * Java's inner InventoryPaneSlot/BagButton become nested classes; the
//     enclosing class still needs their private state the way Java's outer
//     class does, which C++ grants via the exposed accessor spriteRef().
//   * `lastBag` is a Ref<Bag> (Java's strong static reference). The backpack is
//     reached through an aliasing Ref onto the hero-owned Belongings member.
//     `lastTarget`/`targetingSlot` stay raw borrows, like BuffIndicator's
//     heroInstance: Actor/Group ownership is elsewhere.
//
// SEAMS (each marked TODO in the .cpp, naming the missing Java class):
//   * ItemSelector stands in for windows.WndBag.ItemSelector (the interface
//     lives in WndBag.h now). The four members used by this file (textPrompt,
//     itemSelectable, onSelect, preferredBag) keep Java's names; unifying the
//     two interfaces is a follow-up because the port's textPrompt returns
//     spd::String while WndBag's returns std::string.
//   * Belongings::getBags() is not ported yet (actors/hero is another lane):
//     only the backpack is reachable, so the bag-button row shows just it.
//   * items.bags.VelvetPouch/ScrollHolder/MagicalHolster/PotionBandolier are
//     dispatched by JVM class name through Item::isInstanceOf; no headers are
//     needed and the icons stay correct once those classes exist.
//   * windows.WndBag.Placeholder is ported and used for empty equipped slots;
//     its isInstanceOf() answers the JVM nested-class name for the enable
//     check.
//   * QuickSlotButton, WndUseItem and WndInfoItem are ported and wired in the
//     click branches. QuickSlotButton::autoAim() is called, but
//     GameScene::handleCell() is not ported, so the aimed cell is dropped.
//   * GameScene::centerNextWndOnInvPane(), toggleInvPane(), cancel() and
//     handleCell() are not ported; the call sites are marked.
//   * The toolbar and GameScene's inventory toggle are unported, so no real
//     caller creates an InventoryPane yet.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {

struct Class;

namespace game {
namespace com {
namespace watabou {
namespace noosa {
class BitmapText;
class Image;
class NinePatch;
class PointerArea;
}  // namespace noosa
}  // namespace watabou

namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
class Char;
}  // namespace actors

namespace items {
class Item;
namespace bags {
class Bag;
}  // namespace bags
}  // namespace items

namespace ui {

class InventorySlot;
class RenderedTextBlock;

class InventoryPane : public watabou::noosa::ui::Component {
public:
	// Java: public static final int WIDTH = 187; (:83)
	static constexpr int WIDTH = 187;
	// Java: public static final int HEIGHT = 82; (:84)
	static constexpr int HEIGHT = 82;

	// SEAM: stands in for windows.WndBag.ItemSelector, which cannot be named
	// until WndBag is ported (see the header note).
	class ItemSelector {
	public:
		virtual ~ItemSelector() = default;

		// Java: String textPrompt();
		virtual spd::String textPrompt() = 0;
		// Java: boolean itemSelectable( Item item );
		virtual bool itemSelectable(spd::Ref<items::Item> item) = 0;
		// Java: void onSelect( Item item ); -- Java null is a null Ref.
		virtual void onSelect(spd::Ref<items::Item> item) = 0;
		// Java: Class<? extends Bag> preferredBag();
		virtual const spd::Class* preferredBag() { return nullptr; }
	};

	// Java: public static Bag lastBag; (:91) -- see the header note.
	inline static spd::Ref<items::bags::Bag> lastBag;
	// Java: public static Char lastTarget = null; (:100)
	inline static actors::Char* lastTarget = nullptr;

	InventoryPane();

	// makeRef + init().
	static spd::Ref<InventoryPane> create();

	~InventoryPane() override;

	// Java: @Override public synchronized void destroy() (:107-112)
	void destroy() override;
	// Java: @Override public synchronized void update() (:445-475)
	void update() override;

	// Java: public void alpha( float value ) (:261-279)
	void alpha(float value);

	// Java: public static void refresh() (:281-283)
	static void refresh();

	// Java: public void updateInventory() (:285-381)
	void updateInventory();

	// Java: public void setSelector(WndBag.ItemSelector selector) (:383-394)
	void setSelector(spd::Ref<ItemSelector> selector);
	// Java: public WndBag.ItemSelector getSelector() (:396-398)
	spd::Ref<ItemSelector> getSelector();
	// Java: public boolean isSelecting() (:400-402)
	bool isSelecting();

	// Java: public static void clearTargetingSlot() (:404-406)
	static void clearTargetingSlot();
	// Java: public static void useTargeting() (:408-435)
	static void useTargeting();
	// Java: public static void cancelTargeting() (:437-443)
	static void cancelTargeting();

protected:
	// Java: @Override protected void createChildren() (:114-204)
	void createChildren() override;
	// Java: @Override protected void layout() (:206-259)
	void layout() override;

private:
	// Java: private static final int SLOT_WIDTH = 17; SLOT_HEIGHT = 24;
	// (:86-87)
	static constexpr int SLOT_WIDTH = 17;
	static constexpr int SLOT_HEIGHT = 24;

	// Java: private Image bagIcon( Bag bag ) (:477-489)
	spd::Ref<watabou::noosa::Image> bagIcon(spd::Ref<items::bags::Bag> bag);

	// Java's inner classes (:491-712).
	class InventoryPaneSlot;
	class BagButton;
	// Java's anonymous PointerArea and Signal.Listener<KeyEvent>.
	class Blocker;
	class KeyBlocker;

	// Java: private static InventoryPane instance; (:70)
	static InventoryPane* instance;

	// Java: private NinePatch bg; (:63)
	spd::Ref<watabou::noosa::NinePatch> bg;

	// Java: private PointerArea blocker; (:66)
	spd::Ref<watabou::noosa::PointerArea> blocker;

	// Java: private Signal.Listener<KeyEvent> keyBlocker; (:68)
	spd::Ref<watabou::input::KeyEvent::Listener> keyBlocker;

	// Java: private ArrayList<InventorySlot> equipped; (:72)
	std::vector<spd::Ref<InventorySlot>> equipped;
	// Java: private ArrayList<InventorySlot> bagItems; (:73)
	std::vector<spd::Ref<InventorySlot>> bagItems;

	// Java: private Image gold; private BitmapText goldTxt;
	//         private Image energy; private BitmapText energyTxt;
	//         private RenderedTextBlock promptTxt; (:75-79)
	spd::Ref<watabou::noosa::Image> gold;
	spd::Ref<watabou::noosa::BitmapText> goldTxt;
	spd::Ref<watabou::noosa::Image> energy;
	spd::Ref<watabou::noosa::BitmapText> energyTxt;
	spd::Ref<RenderedTextBlock> promptTxt;

	// Java: private ArrayList<BagButton> bags; (:81)
	std::vector<spd::Ref<BagButton>> bags;

	// Java: private WndBag.ItemSelector selector; (:89)
	spd::Ref<ItemSelector> selector;

	// Java: private boolean lastEnabled = true; (:93)
	bool lastEnabled = true;

	// Java: private static Image crossB; crossM; (:95-96)
	static spd::Ref<watabou::noosa::Image> crossB;
	static spd::Ref<watabou::noosa::Image> crossM;

	// Java: private static boolean targeting = false; (:98)
	static bool targeting;
	// Java: private static InventorySlot targetingSlot = null; (:99)
	static InventorySlot* targetingSlot;

	// createChildren() guards against a second init() (Component.h).
	bool inventoryInitialized_ = false;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
