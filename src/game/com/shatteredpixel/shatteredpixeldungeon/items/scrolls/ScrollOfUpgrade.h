// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfUpgrade (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   ScrollOfUpgrade.java (173 lines).
//
//   * the instance initializer (:47-54): unique = true and talentFactor = 2f
//     (icon is an unported asset id; preferredBag is the backpack registry
//     entry when one exists);
//   * usableOnItem() (:56-59): only items the item itself calls upgradable;
//   * onItemSelected() (:61-66): the real WndUpgrade window;
//   * reShowSelector()/getSelector() (:68-78): the selector refresh the
//     WndUpgrade Cancel/Back path uses;
//   * upgradeItem() (:80-147): the real Weapon/Armor/Wand/Ring dispatch, the
//     Degrade detach, the curse-state branches and the ported Statistics
//     counter;
//   * upgrade()/weakenCurse()/removeCurse() (:149-162) as guarded VFX hooks;
//   * value()/energyVal() (:164-172): 50*quantity / 10*quantity once known,
//     the inherited Scroll price otherwise.
//
// INVENTORYSCROLL: the port now derives from the real InventoryScroll class
// (it is no longer a Java-only base), so doRead() is Java's inherited
// InventoryScroll.doRead() -- identify on first use, detach, then the WndBag
// item selector -- with no ScrollOfUpgrade override.
//
// NOT PORTED (skipped, never faked):
//   * the sprite emitter particles, GLog and Badges hooks in
//     upgrade()/weakenCurse()/removeCurse() -- a headless hero (null sprite) is
//     a no-op, a real sprite refuses loudly;
//   * Badges.validateItemLevelAquired()/validateMageUnlock()/validateClericUnlock()
//     and Catalog.countUse() -- unported achievement/journal hooks.
//     Statistics.upgradesUsed is real and is incremented.
//
// BUNDLE: ScrollOfUpgrade adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/InventoryScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

class ScrollOfUpgrade : public InventoryScroll {
public:
	const char* javaClassName() const override;

	// Java (:47-54).
	ScrollOfUpgrade();
	~ScrollOfUpgrade() override = default;

	// Java (:56-59). protected in Java; public here so callers and tests can
	// reach it (the same rule ScrollOfIdentify follows).
	bool usableOnItem(Item& item) override;

	// Java (:61-66). protected in Java; public here.
	void onItemSelected(Item& item) override;

	// Java (:68-72) / (:74-78): refresh the WndBag selector with the given
	// identifiedByUse value.
	void reShowSelector(bool force);
	spd::Ref<windows::WndBag::ItemSelector> getSelector(bool force);

	// Java (:80-147). Returns the upgraded item (Java reassigns `item`; every
	// ported upgrade() override returns *this, so the reference is unchanged).
	Item& upgradeItem(Item& item);

	// Java (:149-162). Guarded VFX hooks: the particle emitters are unported,
	// and a headless hero has no sprite.
	static void upgrade(actors::hero::Hero* hero);
	static void weakenCurse(actors::hero::Hero* hero);
	static void removeCurse(actors::hero::Hero* hero);

	// C++ hides the inherited Item::upgrade() overloads behind a same-named
	// static member; this keeps them visible, exactly like Java.
	using Item::upgrade;

	// Java (:164-167).
	int value() override;
	// Java (:169-172).
	int energyVal() override;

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
