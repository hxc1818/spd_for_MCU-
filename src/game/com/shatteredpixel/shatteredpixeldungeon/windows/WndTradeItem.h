// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndTradeItem (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndTradeItem.java
//
// WHAT THIS IS: the shop window. It extends WndInfoItem with
//   * the SELLING layout: one "sell" button (single item) or "sell one"/"sell
//     all" buttons (a stack), plus the thrown-weapon warning;
//   * the BUYING layout: a "buy" button enabled when the hero can afford the
//     price, and (Java) a "steal" button for the Master Thieves' Armband;
//   * the static sell()/sellOne() helpers that move an item out of the hero's
//     belongings and hand out gold (and the shopkeeper's buyback list).
//
// PORT NOTES / SEAMS
//   * WndBag is owned by the other windows batch and is only forward-declared:
//     hide()'s owner_->hide() is a TODO.
//   * SEAM: MasterThievesArmband::Thievery is declared in its header but
//     defined in MasterThievesArmband.cpp, so it is incomplete here and the
//     steal button block is a TODO.
//   * SEAM: MissileWeapon::UpgradedSetTracker is not ported; the
//     Buff.affect(...) tail of sell() is a TODO.
//   * Shopkeeper detection uses exact class names (no RTTI), the Mob family
//     convention: Shopkeeper and ImpShopkeeper.
//   * Java hides the window before buy(); the port buys first and hides last
//     so the window (and its buttons) are not destroyed mid-callback.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace mobs {
namespace npcs {
class Shopkeeper;
}  // namespace npcs
}  // namespace mobs
}  // namespace actors

namespace windows {

class WndBag;

class WndTradeItem : public WndInfoItem {
public:
	// Java: private static final float GAP = 2; BTN_HEIGHT = 18;
	static constexpr float GAP = 2.0f;
	static constexpr int BTN_HEIGHT = 18;

	// Java: public WndTradeItem( final Item item, WndBag owner ) -- selling.
	WndTradeItem(spd::Ref<items::Item> item, WndBag* owner);
	// Java: public WndTradeItem( final Heap heap ) -- buying.
	explicit WndTradeItem(items::Heap& heap);

	// Java: @Override public void hide()
	void hide() override;

	// Java: public static void sell( Item item ) / sell( Item, Shopkeeper )
	static void sell(items::Item& item);
	static void sell(items::Item& item,
	                 actors::mobs::npcs::Shopkeeper* shop);
	// Java: public static void sellOne( Item item ) / sellOne( Item, Shopkeeper )
	static void sellOne(items::Item& item);
	static void sellOne(items::Item& item,
	                    actors::mobs::npcs::Shopkeeper* shop);

	// Port-only accessor (Java's field is private and has no getter).
	bool isSelling() const { return selling_; }

private:
	// Java: private void buy( Heap heap )
	void buy(items::Heap& heap);

	// Java: private WndBag owner;
	WndBag* owner_ = nullptr;
	// Java: private boolean selling = false;
	bool selling_ = false;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
