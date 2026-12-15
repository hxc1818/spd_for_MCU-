// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// InventoryStone (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/stones/
//   InventoryStone.java (124 lines)
// for the headless item core:
//
//   * the instance initializer (:39-41): defaultAction = AC_USE (Runestone's
//     own initializer runs first, so stackable stays true);
//   * AC_USE (:43) and actions() (:45-50);
//   * execute()'s structure (:52-58): the MagicImmune gate around activate();
//   * activate()/directActivate() (:60-67) -- both open the unported item
//     selector (loud stubs, see below);
//   * useAnimation()'s hero bookkeeping (:69-76);
//   * preferredBag (:82), usableOnItem() (:84-86), the abstract
//     onItemSelected() (:88) and the anonymous selector's logic (:90-122).
//
// THE SELECTOR: Java's `WndBag.ItemSelector itemSelector` (:90-122) is an
// anonymous inner class of a UI type that is not ported (WndBag belongs to the
// window layer, like BrokenSeal's armorSelector). Its non-UI methods are kept
// as plain methods here:
//   textPrompt()      -> inventoryTitle()
//   itemSelectable(i) -> usableOnItem(i)
//   onSelect(i)       -> the curItem instanceof InventoryStone guard plus
//                        onItemSelected() dispatch
// The interface's preferredBag() is NOT reintroduced as a method because the
// class already has the field of that name (C++ cannot have both spellings);
// the field is what a future selector reads.
//
// WHAT IS A LOUD STUB:
//   * activate()/directActivate() -- GameScene.selectItem and WndBag are UI.
//     execute(AC_USE) reaches activate(), so it aborts there too.
//   * useAnimation() -- curUser.spend/busy are real, then
//     curUser.sprite.operate() (HeroSprite) and Sample.INSTANCE.play(READ)
//     are unported; Invisibility.dispel() follows them in Java.
//
// BUNDLE: InventoryStone adds no save keys (Item's format is the whole item).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/Runestone.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

// Java: public abstract class InventoryStone extends Runestone
// (InventoryStone.java:37). Abstract in Java and here: onItemSelected() is
// pure virtual. No concrete subclass exists in this batch, so nothing of this
// class is registered.
class InventoryStone : public Runestone {
public:
	// Java (:43): public static final String AC_USE = "USE";
	static constexpr const char* AC_USE = "USE";

	// Java (:39-41).
	InventoryStone();
	~InventoryStone() override = default;

	// Java (:45-50).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:52-58). LOUD STUB when AC_USE is reached: activate() aborts.
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;
	// C++ hides Item's one-argument execute() of the same name; Java keeps
	// both overloads.
	using Item::execute;

	// Java (:65-67). Public in Java.
	void directActivate();

	// Java (:92-95): the selector's textPrompt().
	spd::String textPrompt();

	// Java (:102-105): the selector's itemSelectable(Item).
	bool itemSelectable(Item& item);

	// Java (:107-121): the selector's onSelect(Item). `item` may be null
	// (WndBag passes null when the window is cancelled), like Java.
	void onSelect(Item* item);

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:60-63). Protected like Runestone::activate.
	void activate(int32_t cell) override;

	// Java (:88): protected abstract void onItemSelected(Item item).
	virtual void onItemSelected(Item& item) = 0;

	// Java (:84-86). Protected like Java; itemSelectable() and subclasses
	// call it.
	virtual bool usableOnItem(Item& item) const;

	// Java (:69-76). LOUD STUB after the hero bookkeeping.
	void useAnimation();

	// Java (:82): protected Class<? extends Bag> preferredBag = null;
	// The registry entry is the port's Class (compat/Bundle.h).
	const spd::Class* preferredBag = nullptr;

private:
	// Java (:78-80): private String inventoryTitle().
	spd::String inventoryTitle();
};

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
