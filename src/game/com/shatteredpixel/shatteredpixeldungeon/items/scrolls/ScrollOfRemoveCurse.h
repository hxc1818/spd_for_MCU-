// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfRemoveCurse (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   ScrollOfRemoveCurse.java (164 lines)
// for the headless item core:
//
//   * the instance initializer (:47-50): icon is an unported asset id;
//     preferredBag = Belongings.Backpack.class (the registry entry);
//   * doRead() (:52-78): the adjacent TormentedSpirit check is real, and so is
//     its branch (identify, READ sample, readAnimation, Degrade detach,
//     backpack detach, spirit GLog and spirit.cleanse()). The normal branch is
//     Java's InventoryScroll.doRead(): identify on first use, detach, and the
//     real WndBag selector;
//   * usableOnItem() (:80-83) and uncursable() (:85-97);
//   * onItemSelected() (:99-115): the item is uncursed, an attached Degrade
//     buff is detached (procced = true), and the cleansed/not_cleansed GLog
//     lines are printed. The Flare VFX is skipped;
//   * uncurse() (:117-158): the whole item loop, including Wand.updateLevel()
//     and the Weapon/Armor enchantment/glyph removal; the hero block calls
//     updateHT(false), skips the ShadowParticle emitter (sprite layer), and
//     Badges.validateClericUnlock() is unported;
//   * value() (:160-163).
//
// INVENTORYSCROLL: Java's direct superclass is InventoryScroll, the abstract
// base carrying the WndBag item selector, the WndOptions cancellation and the
// identify-by-use detach. It is real in this tree, so this class derives from
// it and uses the selector path exactly like Java: doRead() calls
// InventoryScroll::doRead(), whose selectItem() opens WndBag (or the inventory
// pane) and whose onSelect() dispatches to onItemSelected(). No port-only
// substitute remains.
//
// WHAT IS A LOUD STUB / NOT PORTED:
//   * the Flare VFX in doRead() and onItemSelected(), and ShadowParticle.UP in
//     uncurse() -- they need curUser.sprite (null headless) and are rendering
//     only; skipped, never faked.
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

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/InventoryScroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

class ScrollOfRemoveCurse : public InventoryScroll {
public:
	const char* javaClassName() const override;

	// Java (:47-50).
	ScrollOfRemoveCurse();
	~ScrollOfRemoveCurse() override = default;

	// Java (:80-83). protected in Java; public here so callers and tests can
	// reach it (the same rule ScrollOfIdentify follows).
	bool usableOnItem(Item& item) override;

	// Java (:85-97).
	static bool uncursable(Item& item);

	// Java (:99-115). protected in Java; public here.
	void onItemSelected(Item& item) override;

	// Java (:117-158). Java's `Item... items` is the initializer-list
	// overload; the single-item overload is the one-element spelling.
	static bool uncurse(actors::hero::Hero* hero, Item& item);
	static bool uncurse(actors::hero::Hero* hero,
	                    std::initializer_list<Item*> items);

	// Java InventoryScroll.doRead() (:38-50) + ScrollOfRemoveCurse.doRead()
	// (:52-78).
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
