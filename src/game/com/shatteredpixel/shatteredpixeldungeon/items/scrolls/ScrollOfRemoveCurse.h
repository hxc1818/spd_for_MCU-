// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfRemoveCurse (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   ScrollOfRemoveCurse.java (164 lines)
// for the headless item core:
//
//   * the instance initializer (:47-50): icon is an unported asset id;
//     preferredBag belongs to InventoryScroll, which this class does not
//     derive from yet, so only the inherited fields survive (none here --
//     bones stays Java's default false, unlike ScrollOfIdentify);
//   * doRead() (:52-78): the adjacent TormentedSpirit check is real, and so is
//     its branch now that the mob is ported (identify, readAnimation, Degrade
//     detach, backpack detach, spirit.cleanse()). The normal branch is Java's
//     InventoryScroll.doRead() head (identify when unknown), then the headless
//     substitute for the WndBag selector -- see below;
//   * usableOnItem() (:80-83) and uncursable() (:85-97);
//   * onItemSelected() (:99-115) minus the Flare VFX and GLog: the item is
//     uncursed and an attached Degrade buff is detached (procced = true);
//   * uncurse() (:117-158): the whole item loop, including Wand.updateLevel()
//     and the Weapon/Armor enchantment/glyph removal; the hero block calls
//     updateHT(false), skips the ShadowParticle emitter (sprite layer), and
//     Badges.validateClericUnlock() is unported;
//   * value() (:160-163).
//
// INVENTORYSCROLL: Java's direct superclass is InventoryScroll, an abstract UI
// base (WndBag item selector, WndOptions cancellation, Sample) that the item
// converter skips as an abstract base class. Exactly like ScrollOfIdentify,
// this port derives straight from Scroll and carries only the members
// ScrollOfRemoveCurse uses. messageClass()/isInstanceOf() still model the REAL
// Java chain, including InventoryScroll, because Messages resolution and
// class identity are defined by it.
//
// THE SELECTOR (doRead's normal branch): the real WndBag flow lives on
// InventoryScroll, but this class still derives from Scroll, so the headless
// substitute is cleanseBelongings(): every item the Java selector would offer
// (usableOnItem()) in Belongings' exact iteration order (equipped slots, then
// the backpack) is passed through onItemSelected()'s real effect. Java applies
// the scroll to the ONE item the user picks and then consumes it; this port
// cannot model the pick or the detach (Bag), so it applies the effect to all
// of them and never detaches -- documented, not silently different.
//
// WHAT IS A LOUD STUB / NOT PORTED:
//   * Flare, ShadowParticle, Sample and GLog -- UI/VFX/message hooks; skipped,
//     never faked.
//   * preferredBag (Belongings.Backpack.class) -- this class still derives from
//     Scroll rather than InventoryScroll.
//   * Badges.validateClericUnlock() -- unported achievement hook.
//
// UNPORTED-BUFF ORDERING: Java evaluates item.isEquipped(Dungeon.hero) first
// and Dungeon.hero.buff(Degrade.class) second. isEquipped() is a loud stub for
// a non-null hero on Weapon/Armor in this port, so uncursable() evaluates the
// Degrade check first. The boolean result is identical (both operands are
// pure) and the common no-Degrade case stays usable.
//
// BUNDLE: ScrollOfRemoveCurse adds no save keys (Item's format is the whole
// item).
#pragma once

#include <initializer_list>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

class ScrollOfRemoveCurse : public Scroll {
public:
	const char* javaClassName() const override;

	// Java (:47-50).
	ScrollOfRemoveCurse();
	~ScrollOfRemoveCurse() override = default;

	// Java (:80-83). protected in Java; public here so callers and tests can
	// reach it (the same rule ScrollOfIdentify follows).
	virtual bool usableOnItem(Item& item) const;

	// Java (:85-97).
	static bool uncursable(Item& item);

	// Java (:99-115). protected in Java; public here.
	virtual void onItemSelected(Item& item);

	// Java (:117-158). Java's `Item... items` is the initializer-list
	// overload; the single-item overload is the one-element spelling.
	static bool uncurse(actors::hero::Hero* hero, Item& item);
	static bool uncurse(actors::hero::Hero* hero,
	                    std::initializer_list<Item*> items);

	// Port-only seam for the unported WndBag selector (see the header note):
	// applies onItemSelected() to every selectable item in the hero's
	// belongings, in Belongings::ItemIterator order. Returns true when at
	// least one item was selectable (not whether a curse was removed).
	bool cleanseBelongings(actors::hero::Hero& hero);

	// Java InventoryScroll (:38-50) + doRead() (:52-78).
	void doRead() override;

	// Java (:160-163).
	int value() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
