// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.QuickSlotButton (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   QuickSlotButton.java
//
// WHAT THIS IS: one of the six quickslot buttons. Each wraps an ItemSlot plus a
// targeting cross, forwards key bindings to the matching SPDAction, selects the
// slotted item, and provides the static quickslot bookkeeping (set/refresh/
// target/cancel/autoAim) used by the toolbar.
//
// PORT NOTES / SEAMS
//   * Java's constructor runs createChildren() through Component; the port
//     calls init() from the constructor body, then runs Java's constructor tail
//     in order: item(select(slotNum)) and instance[slotNum] = this.
//   * `instance` is Java's QuickSlotButton[]: a fixed std::array of raw
//     pointers. Java's array pins its buttons; here the toolbar/scene owns
//     them and the array borrows (reset() just clears it, like Java replacing
//     the array).
//   * Button has no secondaryTooltipAction()/hoverText() in the port, so
//     QuickSlotButton declares them itself (Java overrides Button's). They are
//     documented, not `override`.
//   * GameScene.cancel()/selectItem()/handleCell()/centerNextWndOnInvPane()
//     and WndBag.ItemSelector are not ported; every call site is a TODO naming
//     it. GameScene.selectItem is why the itemSelector field is omitted.
//     refresh() reaches SWAP_INSTANCE.updateVisuals() through
//     Toolbar::updateSwapVisuals() (SlotSwapTool is incomplete in the header).
//   * ItemSlot keeps `item`/`sprite` protected (Java had them public), so the
//     nested Slot exposes them to this class.
//   * Actor.chars().contains(lastTarget) is an iteration here: the Java set
//     holds Char objects, the port set holds Refs and lastTarget is a borrow.
#pragma once

#include <array>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/watabou/input/GameAction.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
class Char;
}  // namespace actors
namespace items {
class Item;
}  // namespace items

namespace ui {

class ItemSlot;

class QuickSlotButton : public Button {
public:
	// Java: public QuickSlotButton( int slotNum )
	explicit QuickSlotButton(int slotNumArg);

	// Java: @Override public void destroy()
	void destroy() override;

	// Java: public static void reset()
	static void reset();

	// Java: public static int targetingSlot = -1;
	inline static int targetingSlot = -1;
	// Java: public static Char lastTarget = null;
	inline static actors::Char* lastTarget = nullptr;
	// Java: public static int lastVisible = instance.length;
	inline static int lastVisible = QuickSlot::SIZE;

	// Java: @Override public void update()
	void update() override;

	// Java: public static void set( Item item ) / set( int slotNum, Item item )
	static void set(spd::Ref<items::Item> item);
	static void set(int slotNumArg, spd::Ref<items::Item> item);

	// Java: public void item( Item item )
	void item(spd::Ref<items::Item> itemArg);

	// Java: public void enable( boolean value )
	void enable(bool value);

	// Java: public void alpha( float value )
	void alpha(float value);

	// Java: public void slotMargins( int left, int top, int right, int bottom )
	void slotMargins(int left, int top, int right, int bottom);

	// Java: public static void useTargeting( int idx )
	static void useTargeting(int idx);

	// Java: public static int autoAim( Char target ) /
	// autoAim( Char target, Item item )
	static int autoAim(actors::Char* target);
	static int autoAim(actors::Char* target, spd::Ref<items::Item> item);

	// Java: public static void refresh()
	static void refresh();

	// Java: public static void target( Char target )
	static void target(actors::Char* target);

	// Java: public static void cancel()
	static void cancel();

protected:
	// Java: @Override protected void createChildren()
	void createChildren() override;
	// Java: @Override protected void layout()
	void layout() override;

	// Java: @Override public GameAction keyAction()
	watabou::input::GameAction keyAction() override;
	// Java: @Override public GameAction secondaryTooltipAction(). Button has
	// no such method in the port (see the header note).
	virtual watabou::input::GameAction secondaryTooltipAction();

	// Java: @Override protected String hoverText(). Same note as above.
	virtual std::string hoverText();

	// Java: @Override protected void onClick()/onRightClick()/onMiddleClick()/
	// onLongClick()
	void onClick() override;
	void onRightClick() override;
	void onMiddleClick() override;
	bool onLongClick() override;

private:
	// Java's anonymous ItemSlot in createChildren().
	class Slot;

	// Java: private static Item select( int slotNum )
	static spd::Ref<items::Item> select(int slotNumArg);

	// Java: private void useTargeting()
	void useTargeting();

	// Java: private void enableSlot()
	void enableSlot();

	// Java: private static QuickSlotButton[] instance =
	//             new QuickSlotButton[QuickSlot.SIZE];
	static std::array<QuickSlotButton*, QuickSlot::SIZE> instance;

	// Java: private int slotNum;
	int slotNum = 0;
	// Java: private ItemSlot slot;
	spd::Ref<ItemSlot> slot;
	// Java: private Image crossB; private Image crossM;
	spd::Ref<watabou::noosa::Image> crossB;
	spd::Ref<watabou::noosa::Image> crossM;

	// Port-only: createChildren() guard.
	bool quickSlotInitialized_ = false;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
