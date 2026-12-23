// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndTradeItem.
// See WndTradeItem.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTradeItem.h"

#include <algorithm>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Shopkeeper.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/MasterThievesArmband.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CurrencyIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"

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

// Java: MasterThievesArmband.Thievery.class -- the buff looked up by class.
constexpr const char* kThieveryName =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
    "MasterThievesArmband$Thievery";

// Messages.get(mob, "thief") resolves on Shopkeeper in Java (both for
// Shopkeeper and ImpShopkeeper); see the call site.
const messages::MessageClass kShopkeeperMessageClass{
    "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Shopkeeper",
    nullptr};

bool isShopkeeper(const actors::Char& ch) {
	const char* name = ch.javaClassName();
	return std::strcmp(name, kShopkeeperName) == 0 ||
	       std::strcmp(name, kImpShopkeeperName) == 0;
}

// Java's anonymous WndOptions inside the steal button: option 0 runs the
// confirmed steal. C++ has no anonymous subclass, so the override forwards to
// a callback.
class StealWarnOptions : public WndOptions {
public:
	StealWarnOptions(spd::Ref<watabou::noosa::Image> icon,
	                 const std::string& title, const std::string& message,
	                 const std::vector<std::string>& options,
	                 std::function<void(int)> onSelect)
	    : WndOptions(std::move(icon), title, message, options),
	      onSelect_(std::move(onSelect)) {}

protected:
	void onSelect(int index) override {
		WndOptions::onSelect(index);
		if (onSelect_) onSelect_(index);
	}

private:
	std::function<void(int)> onSelect_;
};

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

	// Java: final MasterThievesArmband.Thievery thievery =
	//           Dungeon.hero.buff(MasterThievesArmband.Thievery.class);
	//       if (thievery != null && !thievery.isCursed()
	//           && thievery.chargesToUse(item) > 0) { ... }
	// Hero::buff(const char*) is the -fno-rtti class lookup; isCursed() is
	// ArtifactBuff's (reads the armband's cursed flag).
	const spd::Ref<items::artifacts::MasterThievesArmband::Thievery>
	    thievery = Dungeon::hero != nullptr
	                   ? std::static_pointer_cast<
	                         items::artifacts::MasterThievesArmband::Thievery>(
	                         Dungeon::hero->buff(kThieveryName))
	                   : nullptr;
	if (thievery != nullptr && !thievery->isCursed() &&
	    thievery->chargesToUse(*item) > 0) {
		const float chance = thievery->stealChance(*item);
		const int chargesToUse = thievery->chargesToUse(*item);

		// Java: RedButton btnSteal = new RedButton(Messages.get(this,
		//       "steal", Math.min(100, (int)(chance*100)), chargesToUse), 6) {
		//       onClick() { ... } };
		spd::Ref<ui::RedButton> btnSteal = ui::RedButton::create(
		    messages::Messages::get(
		        &kWndTradeItemClass, "steal",
		        std::min(100, static_cast<int>(chance * 100.0f)),
		        chargesToUse)
		        .str(),
		    6);
		btnSteal->setOnClick([this, thievery, chance, item, heapPtr]() {
			if (chance >= 1.0f) {
				// Java: thievery.steal(item);
				thievery->steal(*item);
				// Java: Hero hero = Dungeon.hero;
				//       Item item = heap.pickUp(); hide();
				actors::hero::Hero* hero = Dungeon::hero.get();
				if (hero == nullptr) {
					spd::throwJavaException(
					    "NullPointerException",
					    "WndTradeItem steal: Dungeon.hero is null");
				}
				spd::Ref<items::Item> picked = heapPtr->pickUp();
				if (picked == nullptr) {
					spd::throwJavaException(
					    "NullPointerException",
					    "WndTradeItem steal: heap.pickUp() is null (Java "
					    "NPE'd at item.doPickUp, WndTradeItem.java:174)");
				}
				// Java: if (!item.doPickUp(hero))
				//           Dungeon.level.drop(item, heap.pos).sprite.drop();
				if (!picked->doPickUp(hero)) {
					if (Dungeon::level != nullptr) {
						spd::Ref<items::Heap> dropped =
						    Dungeon::level->drop(picked, heapPtr->pos);
						if (dropped != nullptr &&
						    dropped->sprite != nullptr) {
							dropped->sprite->drop();
						}
					}
				}
				// See the header: hide last, so the window (and this
				// button's callback) is not destroyed mid-callback.
				hide();
			} else {
				// Java: GameScene.show(new WndOptions(new ItemSprite(
				//       ItemSpriteSheet.ARTIFACT_ARMBAND), ...
				//       Messages.get(WndTradeItem.class, "steal_warn") ...) {
				//       onSelect(index) { ... } });
				// The trade window is another window's owner in Java's inner
				// class; recover its Ref so the callback can still hide it.
				const spd::Ref<ui::Window> self = owningWindowRef();
				scenes::GameScene::show(spd::makeRef<StealWarnOptions>(
				    spd::makeRef<sprites::ItemSprite>(
				        sprites::ItemSpriteSheet::ARTIFACT_ARMBAND),
				    messages::Messages::titleCase(
				        messages::Messages::get(
				            items::artifacts::MasterThievesArmband::
				                staticMessageClass(),
				            "name"))
				        .str(),
				    messages::Messages::get(&kWndTradeItemClass,
				                            "steal_warn")
				        .str(),
				    std::vector<std::string>{
				        messages::Messages::get(&kWndTradeItemClass,
				                                "steal_warn_yes")
				            .str(),
				        messages::Messages::get(&kWndTradeItemClass,
				                                "steal_warn_no")
				            .str()},
				    [thievery, item, heapPtr, self](int index) {
					    if (index != 0) return;
					    // Java: if (thievery.steal(item)) { Hero hero = ...
					    //       Item item = heap.pickUp();
					    //       WndTradeItem.this.hide(); ... }
					    if (thievery->steal(*item)) {
						    actors::hero::Hero* hero = Dungeon::hero.get();
						    if (hero == nullptr) {
							    spd::throwJavaException(
							        "NullPointerException",
							        "WndTradeItem steal: Dungeon.hero "
							        "is null");
						    }
						    spd::Ref<items::Item> picked =
						        heapPtr->pickUp();
						    if (picked == nullptr) {
							    spd::throwJavaException(
							        "NullPointerException",
							        "WndTradeItem steal: heap.pickUp() "
							        "is null (Java NPE'd at "
							        "item.doPickUp, "
							        "WndTradeItem.java:192)");
						    }
						    if (self != nullptr) self->hide();
						    if (!picked->doPickUp(hero)) {
							    if (Dungeon::level != nullptr) {
								    spd::Ref<items::Heap> dropped =
								        Dungeon::level->drop(
								            picked, heapPtr->pos);
								    if (dropped != nullptr &&
								        dropped->sprite != nullptr) {
									    dropped->sprite->drop();
								    }
							    }
						    }
					    } else {
						    // Java: for (Mob mob : Dungeon.level.mobs)
						    //           if (mob instanceof Shopkeeper) {
						    //               mob.yell(Messages.get(mob, "thief"));
						    //               ((Shopkeeper) mob).flee(); break; }
						    //       WndTradeItem.this.hide();
						    if (Dungeon::level != nullptr) {
							    for (const spd::Ref<actors::mobs::Mob>&
							             mob : Dungeon::level->mobs) {
								    if (mob == nullptr ||
								        !isShopkeeper(*mob)) {
									    continue;
								    }
								    // Java: mob.yell(Messages.get(mob, "thief")).
								    // The key lives on Shopkeeper; the port's
								    // messageClass chain skips intermediate mob
								    // superclasses, so the exact class is used
								    // (same text for Shopkeeper and ImpShopkeeper).
								    mob->yell(messages::Messages::get(
								        &kShopkeeperMessageClass, "thief"));
								    static_cast<
								        actors::mobs::npcs::Shopkeeper*>(
								        mob.get())
								        ->flee();
								    break;
							    }
						    }
						    if (self != nullptr) self->hide();
					    }
				    }));
			}
		});
		// Java: btnSteal.setRect(0, pos + 1, width, BTN_HEIGHT);
		btnSteal->setRect(0.0f, pos + 1.0f, static_cast<float>(width()),
		                  static_cast<float>(BTN_HEIGHT));
		// Java: btnSteal.icon(new ItemSprite(ItemSpriteSheet.ARTIFACT_ARMBAND));
		btnSteal->icon(spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::ARTIFACT_ARMBAND));
		add(btnSteal);

		// Java: pos = btnSteal.bottom();
		pos = btnSteal->bottom();
	}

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

// Port-only: the owning reference of this window, recovered from the parent
// group by address (the HeroSprite::owningRef pattern). Java's anonymous
// inner classes keep the outer WndTradeItem alive; a C++ callback stored in
// another window (the steal warning) needs the shared owner explicitly.
spd::Ref<ui::Window> WndTradeItem::owningWindowRef() {
	if (parent == nullptr) return nullptr;
	const int index = parent->indexOf(this);
	if (index < 0) return nullptr;
	const spd::Ref<watabou::noosa::Gizmo> member = parent->get(index);
	if (member == nullptr || member.get() != this) return nullptr;
	return std::static_pointer_cast<ui::Window>(member);
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
