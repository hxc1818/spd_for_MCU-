// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndTradeItem.
// See WndTradeItem.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTradeItem.h"

#include <cstring>
#include <limits>
#include <string>
#include <utility>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Shopkeeper.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CurrencyIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Exact class names for the no-RTTI `instanceof` checks (Mob family rule).
constexpr const char* kShopkeeperName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Shopkeeper";
constexpr const char* kImpShopkeeperName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.ImpShopkeeper";
constexpr const char* kMissileWeaponName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "MissileWeapon";
constexpr const char* kEquipableItemName =
    "com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
constexpr const char* kGoldName =
    "com.shatteredpixel.shatteredpixeldungeon.items.Gold";
constexpr const char* kUpgradedSetTrackerName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "MissileWeapon$UpgradedSetTracker";

// Messages.get(this, ...) chain: WndTradeItem -> WndInfoItem -> Window ->
// Object. The WndUpgrade key is looked up on that class directly.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndInfoItemClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoItem",
    &kWindowClass};
const messages::MessageClass kWndTradeItemClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndTradeItem",
    &kWndInfoItemClass};
const messages::MessageClass kWndUpgradeClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndUpgrade", nullptr};

bool isShopkeeper(const actors::Char& ch) {
	const char* name = ch.javaClassName();
	return std::strcmp(name, kShopkeeperName) == 0 ||
	       std::strcmp(name, kImpShopkeeperName) == 0;
}

}  // namespace

// Java: public WndTradeItem( final Item item, WndBag owner ) -- selling.
WndTradeItem::WndTradeItem(spd::Ref<items::Item> item, WndBag* owner)
    : WndInfoItem(item), owner_(owner) {
	selling_ = true;

	// Java: float pos = height;
	float pos = static_cast<float>(height());

	// Java: Shopkeeper shop = null;
	//       for (Char ch : Actor.chars())
	//           if (ch instanceof Shopkeeper) { shop = (Shopkeeper)ch; break; }
	actors::mobs::npcs::Shopkeeper* shop = nullptr;
	for (const spd::Ref<actors::Actor>& actor : actors::Actor::chars()) {
		actors::Char* ch = actor->asChar();
		if (ch == nullptr) continue;
		if (isShopkeeper(*ch)) {
			shop = static_cast<actors::mobs::npcs::Shopkeeper*>(ch);
			break;
		}
	}

	// Java: if (item.quantity() == 1
	//           || (item instanceof MissileWeapon && item.isUpgradable()))
	if (item->quantity() == 1 ||
	    (item->isInstanceOf(kMissileWeaponName) && item->isUpgradable())) {
		// Java: if (item instanceof MissileWeapon
		//           && ((MissileWeapon) item).extraThrownLeft) {
		//           RenderedTextBlock warn = ...
		//           warn.hardlight(CharSprite.WARNING);
		//           warn.maxWidth(this.width);
		//           warn.setPos(0, pos + GAP);
		//           add(warn); pos = warn.bottom();
		//       }
		if (item->isInstanceOf(kMissileWeaponName) &&
		    static_cast<items::weapon::missiles::MissileWeapon&>(*item)
		        .extraThrownLeft) {
			spd::Ref<ui::RenderedTextBlock> warn =
			    spd::makeRef<ui::RenderedTextBlock>(
			        messages::Messages::get(&kWndUpgradeClass,
			                                "thrown_dust")
			            .str(),
			        6);
			warn->hardlight(actors::sprites::CharSprite::WARNING);
			warn->maxWidth(width());
			warn->setPos(0.0f, pos + GAP);
			add(warn);
			pos = warn->bottom();
		}

		// Java: RedButton btnSell = new RedButton(
		//           Messages.get(this, "sell", item.value()) ) {
		//           onClick() { sell( item, finalShop ); hide(); } };
		spd::Ref<ui::RedButton> btnSell = ui::RedButton::create(
		    messages::Messages::get(&kWndTradeItemClass, "sell",
		                            item->value())
		        .str());
		btnSell->setOnClick([this, item, shop]() {
			sell(*item, shop);
			hide();
		});
		// Java: btnSell.setRect( 0, pos + GAP, width, BTN_HEIGHT );
		btnSell->setRect(0.0f, pos + GAP, static_cast<float>(width()),
		                 static_cast<float>(BTN_HEIGHT));
		// Java: btnSell.icon(new ItemSprite(ItemSpriteSheet.GOLD));
		btnSell->icon(spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::GOLD));
		add(btnSell);

		// Java: pos = btnSell.bottom();
		pos = btnSell->bottom();
	} else {
		const int priceAll = item->value();

		// Java: RedButton btnSell1 = new RedButton(
		//           Messages.get(this, "sell_1", priceAll/item.quantity()) );
		spd::Ref<ui::RedButton> btnSell1 = ui::RedButton::create(
		    messages::Messages::get(&kWndTradeItemClass, "sell_1",
		                            priceAll / item->quantity())
		        .str());
		btnSell1->setOnClick([this, item, shop]() {
			sellOne(*item, shop);
			hide();
		});
		// Java: btnSell1.setRect( 0, pos + GAP, width, BTN_HEIGHT );
		btnSell1->setRect(0.0f, pos + GAP, static_cast<float>(width()),
		                  static_cast<float>(BTN_HEIGHT));
		btnSell1->icon(spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::GOLD));
		add(btnSell1);

		// Java: RedButton btnSellAll = new RedButton(
		//           Messages.get(this, "sell_all", priceAll) );
		spd::Ref<ui::RedButton> btnSellAll = ui::RedButton::create(
		    messages::Messages::get(&kWndTradeItemClass, "sell_all",
		                            priceAll)
		        .str());
		btnSellAll->setOnClick([this, item, shop]() {
			sell(*item, shop);
			hide();
		});
		// Java: btnSellAll.setRect( 0, btnSell1.bottom() + 1, width,
		//                           BTN_HEIGHT );
		btnSellAll->setRect(0.0f, btnSell1->bottom() + 1.0f,
		                    static_cast<float>(width()),
		                    static_cast<float>(BTN_HEIGHT));
		btnSellAll->icon(spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::GOLD));
		add(btnSellAll);

		// Java: pos = btnSellAll.bottom();
		pos = btnSellAll->bottom();
	}

	// Java: resize( width, (int)pos );
	resize(width(), static_cast<int>(pos));
}

// Java: public WndTradeItem( final Heap heap ) -- buying.
WndTradeItem::WndTradeItem(items::Heap& heap) : WndInfoItem(heap) {
	selling_ = false;
	// Java: CurrencyIndicator.showGold = true;
	ui::CurrencyIndicator::showGold = true;

	// Java: Item item = heap.peek();
	spd::Ref<items::Item> item = heap.peek();
	if (item == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "WndTradeItem: heap.peek() is null");
	}

	// Java: float pos = height;
	float pos = static_cast<float>(height());

	// Java: final int price = Shopkeeper.sellPrice( item );
	const int price = actors::mobs::npcs::Shopkeeper::sellPrice(*item);

	// Java: RedButton btnBuy = new RedButton(
	//           Messages.get(this, "buy", price) ) {
	//           onClick() { hide(); buy( heap ); } };
	items::Heap* heapPtr = &heap;
	spd::Ref<ui::RedButton> btnBuy = ui::RedButton::create(
	    messages::Messages::get(&kWndTradeItemClass, "buy", price).str());
	btnBuy->setOnClick([this, heapPtr]() {
		// See the header: buy first, hide last (Java hides first).
		buy(*heapPtr);
		hide();
	});
	// Java: btnBuy.setRect( 0, pos + GAP, width, BTN_HEIGHT );
	btnBuy->setRect(0.0f, pos + GAP, static_cast<float>(width()),
	                static_cast<float>(BTN_HEIGHT));
	btnBuy->icon(
	    spd::makeRef<sprites::ItemSprite>(sprites::ItemSpriteSheet::GOLD));
	// Java: btnBuy.enable( price <= Dungeon.gold );
	btnBuy->enable(price <= Dungeon::gold);
	add(btnBuy);

	// Java: pos = btnBuy.bottom();
	pos = btnBuy->bottom();

	// TODO(MasterThievesArmband::Thievery): Java adds the steal button when
	// the hero carries the armband and the buff is not cursed. Thievery is
	// declared in MasterThievesArmband.h but defined in its .cpp, so it is
	// incomplete in this translation unit; the WndOptions steal warning is
	// unported with it.

	// Java: resize(width, (int) pos);
	resize(width(), static_cast<int>(pos));
}

// Java: @Override public void hide()
void WndTradeItem::hide() {
	WndInfoItem::hide();
	// Java: CurrencyIndicator.showGold = false;
	ui::CurrencyIndicator::showGold = false;

	if (owner_ != nullptr) {
		// Java (:226-228): the bag window that opened this one is hidden too.
		owner_->hide();
	}
	if (selling_) {
		// Java: if (selling) Shopkeeper.sell();
		actors::mobs::npcs::Shopkeeper::sell();
	}
}

// Java: public static void sell( Item item )
void WndTradeItem::sell(items::Item& item) {
	sell(item, nullptr);
}

// Java: public static void sell( Item item, Shopkeeper shop )
void WndTradeItem::sell(items::Item& item,
                       actors::mobs::npcs::Shopkeeper* shop) {
	// Java: Hero hero = Dungeon.hero;
	actors::hero::Hero* hero = Dungeon::hero.get();
	if (hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "WndTradeItem::sell: Dungeon.hero is null");
	}

	// Java: if (item.isEquipped( hero )
	//           && !((EquipableItem)item).doUnequip( hero, false )) return;
	if (item.isEquipped(hero)) {
		if (!item.isInstanceOf(kEquipableItemName)) {
			spd::throwJavaException(
			    "ClassCastException",
			    "WndTradeItem::sell: equipped item is not EquipableItem");
		}
		if (!static_cast<items::EquipableItem&>(item).doUnequip(hero,
		                                                       false)) {
			return;
		}
	}
	// Java: item.detachAll( hero.belongings.backpack );
	item.detachAll(&hero->belongings.backpack);

	// Java: if (item instanceof MissileWeapon && item.isUpgradable())
	//           Buff.affect(hero, UpgradedSetTracker.class)
	//               .levelThresholds.put(((MissileWeapon) item).setID,
	//                                    Integer.MAX_VALUE);
	if (item.isInstanceOf(kMissileWeaponName) && item.isUpgradable()) {
		actors::buffs::Buff::affect<
			items::weapon::missiles::MissileWeapon::UpgradedSetTracker>(
			Dungeon::hero, kUpgradedSetTrackerName)
			->levelThresholds.put(
				static_cast<items::weapon::missiles::MissileWeapon&>(item)
					.setID,
				std::numeric_limits<int32_t>::max());
	}

	// Java: hero.spend(-hero.cooldown());
	hero->spend(-hero->cooldown());

	// Java: new Gold( item.value() ).doPickUp( hero );
	spd::Ref<items::Gold> gold = spd::makeRef<items::Gold>(item.value());
	gold->items::Item::doPickUp(hero);

	if (shop != nullptr) {
		// Java: shop.buybackItems.add(item);
		// The Java list holds the item reference; the port's list is
		// Ref-owned, so recover the shared owner (Item derives
		// enable_shared_from_this; every item is Ref-owned, see Item.h).
		spd::Ref<items::Item> kept = item.shared_from_this();
		shop->buybackItems.add(kept);
		// Java: while (shop.buybackItems.size() > Shopkeeper.MAX_BUYBACK_HISTORY)
		//           shop.buybackItems.remove(0);
		while (shop->buybackItems.size() >
		       actors::mobs::npcs::Shopkeeper::MAX_BUYBACK_HISTORY) {
			shop->buybackItems.remove(0);
		}
	}
}

// Java: public static void sellOne( Item item )
void WndTradeItem::sellOne(items::Item& item) {
	sellOne(item, nullptr);
}

// Java: public static void sellOne( Item item, Shopkeeper shop )
void WndTradeItem::sellOne(items::Item& item,
                          actors::mobs::npcs::Shopkeeper* shop) {
	if (item.quantity() <= 1) {
		sell(item, shop);
	} else {
		actors::hero::Hero* hero = Dungeon::hero.get();
		if (hero == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "WndTradeItem::sellOne: Dungeon.hero is null");
		}

		// Java: item = item.detach( hero.belongings.backpack );
		spd::Ref<items::Item> detached =
		    item.detach(&hero->belongings.backpack);

		// Java: hero.spend(-hero.cooldown());
		hero->spend(-hero->cooldown());

		// Java: new Gold( item.value() ).doPickUp( hero );
		spd::Ref<items::Gold> gold =
		    spd::makeRef<items::Gold>(detached->value());
		gold->items::Item::doPickUp(hero);

		if (shop != nullptr) {
			shop->buybackItems.add(detached);
			while (shop->buybackItems.size() >
			       actors::mobs::npcs::Shopkeeper::MAX_BUYBACK_HISTORY) {
				shop->buybackItems.remove(0);
			}
		}
	}
}

// Java: private void buy( Heap heap )
void WndTradeItem::buy(items::Heap& heap) {
	// Java: Item item = heap.pickUp();
	spd::Ref<items::Item> item = heap.pickUp();
	// Java: if (item == null) return;
	if (item == nullptr) return;

	// Java: int price = Shopkeeper.sellPrice( item );
	const int price = actors::mobs::npcs::Shopkeeper::sellPrice(*item);
	// Java: Dungeon.gold -= price;
	Dungeon::gold -= price;
	// Java: Catalog.countUses(Gold.class, price);
	spd::Class* goldClass = spd::findClass(kGoldName);
	if (goldClass != nullptr) {
		journal::Catalog::countUses(goldClass, price);
	}

	actors::hero::Hero* hero = Dungeon::hero.get();
	if (hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "WndTradeItem::buy: Dungeon.hero is null");
	}

	// Java: if (!item.doPickUp( Dungeon.hero ))
	//           Dungeon.level.drop( item, heap.pos ).sprite.drop();
	if (!item->doPickUp(hero)) {
		if (Dungeon::level != nullptr) {
			spd::Ref<items::Heap> dropped =
			    Dungeon::level->drop(item, heap.pos);
			if (dropped != nullptr && dropped->sprite != nullptr) {
				dropped->sprite->drop();
			}
		}
	}
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
