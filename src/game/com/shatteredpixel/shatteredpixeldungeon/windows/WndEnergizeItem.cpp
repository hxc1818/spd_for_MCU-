// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndEnergizeItem.
// See WndEnergizeItem.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndEnergizeItem.h"

#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EnergyCrystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/AlchemyScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Java class names for the two instanceof tests (no RTTI).
constexpr const char* kEquipableItemName =
    "com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
constexpr const char* kTrinketName =
    "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket";

// Messages.get(this, ...) chain: WndEnergizeItem -> WndInfoItem -> Window ->
// Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndInfoItemClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoItem",
    &kWindowClass};
const messages::MessageClass kWndEnergizeItemClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndEnergizeItem",
    &kWndInfoItemClass};

// Java: GameScene.show(w) when the current scene is a GameScene, else
// Game.scene().addToFront(w) (the WndBag/WndBlacksmith rule).
void showWindow(const spd::Ref<ui::Window>& w) {
	if (scenes::GameScene::scene != nullptr &&
	    watabou::noosa::Game::scene() ==
	        static_cast<watabou::noosa::Scene*>(scenes::GameScene::scene)) {
		scenes::GameScene::show(w);
	} else if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

// Java: WndEnergizeItem.selector -- the WndBag.ItemSelector that lists every
// item with energy value and re-opens the energize window for the chosen one.
class EnergizeSelector : public WndBag::ItemSelector {
public:
	std::string textPrompt() override {
		return messages::Messages::get(&kWndEnergizeItemClass, "prompt").str();
	}

	// Java: item.energyVal() > 0 (WndBag only offers non-null items).
	bool itemSelectable(spd::Ref<items::Item> item) override {
		return item->energyVal() > 0;
	}

	// Java: onSelect(Item item) { if (item != null) {
	//   WndBag parentWnd = openItemSelector();
	//   GameScene.show(new WndEnergizeItem(item, parentWnd)); } }
	void onSelect(spd::Ref<items::Item> item) override {
		if (item == nullptr) {
			return;
		}
		WndBag* parentWnd = WndEnergizeItem::openItemSelector();
		showWindow(spd::makeRef<WndEnergizeItem>(item, parentWnd));
	}
};

spd::Ref<WndBag::ItemSelector> energizeSelector() {
	static spd::Ref<WndBag::ItemSelector> selector =
	    spd::makeRef<EnergizeSelector>();
	return selector;
}

// Java's anonymous WndOptions in the Trinket branch. Kept as a named local
// class because C++ has no anonymous subclasses.
class TrinketWarn : public WndOptions {
public:
	TrinketWarn(WndEnergizeItem* parent, spd::Ref<items::Item> item)
	    : WndOptions(
	          spd::makeRef<sprites::ItemSprite>(item.get()),
	          messages::Messages::titleCase(item->name()).str(),
	          messages::Messages::get(&kWndEnergizeItemClass, "trinket_warn")
	              .str(),
	          std::vector<std::string>{
	              messages::Messages::get(&kWndEnergizeItemClass, "trinket_yes")
	                  .str(),
	              messages::Messages::get(&kWndEnergizeItemClass, "trinket_no")
	                  .str()}),
	      parent_(parent), item_(std::move(item)) {}

protected:
	void onSelect(int index) override {
		if (index == 0) {
			WndEnergizeItem::energizeAll(item_);
		}
		// Java calls openItemSelector() unconditionally after the choice.
		WndEnergizeItem::openItemSelector();
	}

	void hide() override {
		WndOptions::hide();
		if (parent_ != nullptr) {
			parent_->hide();
		}
	}

private:
	WndEnergizeItem* parent_;
	spd::Ref<items::Item> item_;
};

}  // namespace

// Java: public WndEnergizeItem(Item item, WndBag owner)
WndEnergizeItem::WndEnergizeItem(spd::Ref<items::Item> item, WndBag* owner)
    : WndInfoItem(item), owner_(owner) {
	// Java: float pos = height;
	float pos = static_cast<float>(height());

	if (item->quantity() == 1) {
		// Java: RedButton btnEnergize =
		//           new RedButton( Messages.get(this, "energize",
		//                                        item.energyVal()) ) {...};
		spd::Ref<ui::RedButton> btnEnergize = ui::RedButton::create(
		    messages::Messages::get(&kWndEnergizeItemClass, "energize",
		                            item->energyVal())
		        .str());
		btnEnergize->setOnClick([this, item]() {
			if (item->isInstanceOf(kTrinketName)) {
				// Java shows a warning WndOptions; see TrinketWarn.
				spd::Ref<WndOptions> warn =
				    spd::makeRef<TrinketWarn>(this, item);
				if (scenes::GameScene::scene != nullptr) {
					scenes::GameScene::show(warn);
				}
			} else {
				energizeAll(item);
				hide();
			}
		});
		// Java: btnEnergize.setRect( 0, pos + GAP, width, BTN_HEIGHT );
		btnEnergize->setRect(0.0f, pos + GAP, static_cast<float>(width()),
		                     static_cast<float>(BTN_HEIGHT));
		// Java: btnEnergize.icon(new ItemSprite(ItemSpriteSheet.ENERGY));
		btnEnergize->icon(
		    spd::makeRef<sprites::ItemSprite>(sprites::ItemSpriteSheet::ENERGY));
		add(btnEnergize);

		// Java: pos = btnEnergize.bottom();
		pos = btnEnergize->bottom();
	} else {
		const int energyAll = item->energyVal();

		// Java: RedButton btnEnergize1 =
		//           new RedButton( Messages.get(this, "energize_1",
		//                             energyAll / item.quantity()) ) {...};
		spd::Ref<ui::RedButton> btnEnergize1 = ui::RedButton::create(
		    messages::Messages::get(&kWndEnergizeItemClass, "energize_1",
		                            energyAll / item->quantity())
		        .str());
		btnEnergize1->setOnClick([this, item]() {
			energizeOne(item);
			hide();
		});
		btnEnergize1->setRect(0.0f, pos + GAP, static_cast<float>(width()),
		                      static_cast<float>(BTN_HEIGHT));
		btnEnergize1->icon(spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::ENERGY));
		add(btnEnergize1);

		// Java: RedButton btnEnergizeAll =
		//           new RedButton( Messages.get(this, "energize_all",
		//                                        energyAll) ) {...};
		spd::Ref<ui::RedButton> btnEnergizeAll = ui::RedButton::create(
		    messages::Messages::get(&kWndEnergizeItemClass, "energize_all",
		                            energyAll)
		        .str());
		btnEnergizeAll->setOnClick([this, item]() {
			energizeAll(item);
			hide();
		});
		// Java: btnEnergizeAll.setRect( 0, btnEnergize1.bottom() + 1,
		//                               width, BTN_HEIGHT );
		btnEnergizeAll->setRect(0.0f, btnEnergize1->bottom() + 1.0f,
		                        static_cast<float>(width()),
		                        static_cast<float>(BTN_HEIGHT));
		btnEnergizeAll->icon(spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::ENERGY));
		add(btnEnergizeAll);

		// Java: pos = btnEnergizeAll.bottom();
		pos = btnEnergizeAll->bottom();
	}

	// Java: resize( width, (int)pos );
	resize(width(), static_cast<int>(pos));
}

// Java: @Override public void hide()
void WndEnergizeItem::hide() {
	WndInfoItem::hide();

	if (owner_ != nullptr) {
		owner_->hide();
		openItemSelector();
	}
}

// Java: public static void energizeAll(Item item)
void WndEnergizeItem::energizeAll(const spd::Ref<items::Item>& item) {
	actors::hero::Hero* hero = Dungeon::hero.get();
	if (hero == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "WndEnergizeItem::energizeAll: Dungeon.hero is null");
	}

	// Java: if (item.isEquipped( Dungeon.hero )
	//           && !((EquipableItem)item).doUnequip( Dungeon.hero, false ))
	//           return;
	if (item->isEquipped(hero)) {
		if (!item->isInstanceOf(kEquipableItemName)) {
			// Java's cast would throw ClassCastException.
			spd::throwJavaException(
			    "ClassCastException",
			    "WndEnergizeItem::energizeAll: equipped item is not an "
			    "EquipableItem");
		}
		if (!static_cast<items::EquipableItem&>(*item).doUnequip(hero,
		                                                         false)) {
			return;
		}
	}
	// Java: energize( item.detachAll( Dungeon.hero.belongings.backpack ) ).
	// The detached Ref is kept alive for the call (Java's argument did).
	const spd::Ref<items::Item> detached =
	    item->detachAll(&hero->belongings.backpack);
	if (detached != nullptr) {
		energize(detached);
	}
}

// Java: public static void energizeOne( Item item )
void WndEnergizeItem::energizeOne(const spd::Ref<items::Item>& item) {
	if (item->quantity() <= 1) {
		energizeAll(item);
	} else {
		actors::hero::Hero* hero = Dungeon::hero.get();
		if (hero == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "WndEnergizeItem::energizeOne: Dungeon.hero is null");
		}
		// Java: energize(item.detach( Dungeon.hero.belongings.backpack ));
		// Keep the detached Ref alive for the call (Java's argument did).
		spd::Ref<items::Item> detached =
		    item->detach(&hero->belongings.backpack);
		if (detached != nullptr) {
			energize(detached);
		}
	}
}

// Java: private static void energize(Item item)
void WndEnergizeItem::energize(const spd::Ref<items::Item>& item) {
	actors::hero::Hero* hero = Dungeon::hero.get();

	// Java: if (ShatteredPixelDungeon.scene() instanceof AlchemyScene) --
	// expressed as the active-instance identity (no RTTI).
	if (scenes::AlchemyScene::instance != nullptr &&
	    watabou::noosa::Game::scene() ==
	        static_cast<watabou::noosa::Scene*>(
	            scenes::AlchemyScene::instance)) {
		Dungeon::energy += item->energyVal();
		scenes::AlchemyScene::instance->createEnergy();
		if (!item->isIdentified()) {
			scenes::AlchemyScene::instance->showIdentify(item);
		}
		return;
	}

	// Java's else branch dereferences the hero.
	if (hero == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "WndEnergizeItem::energize: Dungeon.hero is null");
	}

	// Java: hero.spend(-hero.cooldown());
	hero->spend(-hero->cooldown());
	// Java: new EnergyCrystal(item.energyVal()).doPickUp(hero);
	spd::Ref<items::EnergyCrystal> crystal =
	    spd::makeRef<items::EnergyCrystal>(item->energyVal());
	// EnergyCrystal declares only the two-argument override, which hides
	// Item's one-argument final helper in C++ (Java keeps both). Call the
	// base helper explicitly, exactly like Java's doPickUp(hero) body:
	// doPickUp(hero, hero.pos).
	crystal->items::Item::doPickUp(hero);
	// Java: item.identify();
	item->identify();
	// Java: GLog.h("You energized: " + item.name());
	utils::GLog::h(spd::String("You energized: ") + item->name());
}

// Java: public static WndBag openItemSelector()
//   if (scene() instanceof GameScene) return GameScene.selectItem(selector);
//   else { WndBag window = WndBag.getBag(selector); scene().addToFront(window);
//          return window; }
WndBag* WndEnergizeItem::openItemSelector() {
	const spd::Ref<WndBag::ItemSelector> selector = energizeSelector();
	if (scenes::GameScene::scene != nullptr &&
	    watabou::noosa::Game::scene() ==
	        static_cast<watabou::noosa::Scene*>(scenes::GameScene::scene)) {
		const spd::Ref<WndBag> window =
		    scenes::GameScene::selectItem(selector);
		return window.get();
	}
	if (watabou::noosa::Game::scene() == nullptr) {
		// Java would NPE there.
		return nullptr;
	}
	const spd::Ref<WndBag> window = WndBag::getBag(selector);
	watabou::noosa::Game::scene()->addToFront(window);
	return window.get();
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
