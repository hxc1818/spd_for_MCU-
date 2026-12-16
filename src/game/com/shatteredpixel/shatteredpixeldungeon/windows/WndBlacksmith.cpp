// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndBlacksmith.
// See WndBlacksmith.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBlacksmith.h"

#include <cstring>
#include <functional>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/BrokenSeal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfUpgrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Messages.get(this, ...) chains. WndReforge/WndSmith are Java nested
// classes, so their binary names use '$'.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndBlacksmithClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndBlacksmith",
    &kWindowClass};
const messages::MessageClass kWndReforgeClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndBlacksmith$WndReforge",
    &kWindowClass};
const messages::MessageClass kWndSmithClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndBlacksmith$WndSmith",
    &kWindowClass};
const messages::MessageClass kWndHardenSelectorClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndBlacksmith$"
    "HardenSelector",
    &kWndBlacksmithClass};
const messages::MessageClass kWndUpgradeSelectorClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndBlacksmith$"
    "UpgradeSelector",
    &kWndBlacksmithClass};
const messages::MessageClass kWndSadGhostClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndSadGhost",
    &kWindowClass};
const messages::MessageClass kCharClass{
    "com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kObjectClass};
const messages::MessageClass kHeroClass{
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero", &kCharClass};

// Belongings.Backpack's registry key (hand-registered in Belongings.cpp).
const char* const kBackpackClass =
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$Backpack";

// The missile-set tracker (registered in MissileWeapon.cpp).
const char* const kUpgradedSetTrackerName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "MissileWeapon$UpgradedSetTracker";

// Port-only helper replacing Java's anonymous WndOptions subclasses.
class LambdaOptions : public WndOptions {
public:
	LambdaOptions(spd::Ref<watabou::noosa::Image> icon,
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

// Char::name() exists but walks the base Object->Actor->Char chain (no RTTI),
// so it cannot resolve Blacksmith's name; the Messages class chain from the
// exact class name is the no-RTTI replacement (the Mob family convention).
std::string blacksmithName(actors::mobs::npcs::Blacksmith& troll) {
	messages::MessageClass blacksmithClass{troll.javaClassName(), nullptr};
	return messages::Messages::titleCase(
	           messages::Messages::get(&blacksmithClass, "name"))
	    .str();
}

// Java: GameScene.show(w) when the current scene is a GameScene, else
// Game.scene().addToFront(w) (the WndBag/WndHero rule; -fno-rtti compares the
// registered GameScene instance).
void showWindow(const spd::Ref<ui::Window>& w) {
	if (scenes::GameScene::scene != nullptr &&
	    watabou::noosa::Game::scene() ==
	        static_cast<watabou::noosa::Scene*>(scenes::GameScene::scene)) {
		scenes::GameScene::show(w);
	} else if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

// Java: GameScene.selectItem(selector). GameScene has no selectItem() in the
// port, so its WndBag fallback branch is inlined (the inventory-pane branch is
// not available).
void selectItem(const spd::Ref<WndBag::ItemSelector>& selector) {
	if (scenes::GameScene::scene != nullptr &&
	    watabou::noosa::Game::scene() ==
	        static_cast<watabou::noosa::Scene*>(scenes::GameScene::scene)) {
		scenes::GameScene::show(WndBag::getBag(selector));
	} else if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(WndBag::getBag(selector));
	}
}

// Java's anonymous ItemButton subclasses in WndReforge/WndSmith.
class LambdaItemButton : public ui::ItemButton {
public:
	explicit LambdaItemButton(std::function<void()> callback)
	    : callback_(std::move(callback)) {}

protected:
	void onClick() override {
		ui::ItemButton::onClick();
		if (callback_) callback_();
	}

private:
	std::function<void()> callback_;
};

// Java's WndReforge.itemSelector.
class ReforgeSelector : public WndBag::ItemSelector {
public:
	explicit ReforgeSelector(
	    std::function<void(spd::Ref<items::Item>)> onSelect)
	    : onSelect_(std::move(onSelect)) {}

	std::string textPrompt() override {
		return messages::Messages::get(&kWndReforgeClass, "prompt").str();
	}
	// Java: @Override public Class<? extends Bag> preferredBag() {
	//   return Belongings.Backpack.class; }
	const spd::Class* preferredBag() override {
		return spd::findClass(kBackpackClass);
	}
	bool itemSelectable(spd::Ref<items::Item> item) override {
		return item && item->isIdentified() && !item->cursed &&
		       item->isUpgradable();
	}
	void onSelect(spd::Ref<items::Item> item) override {
		if (onSelect_) onSelect_(item);
	}

private:
	std::function<void(spd::Ref<items::Item>)> onSelect_;
};

// Java's WndBlacksmith.HardenSelector.
class HardenSelector : public WndBag::ItemSelector {
public:
	explicit HardenSelector(WndBlacksmith* owner) : owner_(owner) {}

	std::string textPrompt() override {
		return messages::Messages::get(&kWndHardenSelectorClass, "prompt")
		    .str();
	}
	// Java: @Override public Class<? extends Bag> preferredBag() {
	//   return Belongings.Backpack.class; }
	const spd::Class* preferredBag() override {
		return spd::findClass(kBackpackClass);
	}
	bool itemSelectable(spd::Ref<items::Item> item) override {
		if (!item || !item->isUpgradable() || !item->isIdentified() ||
		    item->cursed) {
			return false;
		}
		if (item->isInstanceOf(
		        "com.shatteredpixel.shatteredpixeldungeon.items.weapon."
		        "Weapon")) {
			return !static_cast<items::weapon::Weapon*>(item.get())
			            ->enchantHardened;
		}
		if (item->isInstanceOf(
		        "com.shatteredpixel.shatteredpixeldungeon.items.armor."
		        "Armor")) {
			return !static_cast<items::armor::Armor*>(item.get())
			            ->glyphHardened;
		}
		return false;
	}
	void onSelect(spd::Ref<items::Item> item) override {
		if (!item) return;
		if (item->isInstanceOf(
		        "com.shatteredpixel.shatteredpixeldungeon.items.weapon."
		        "Weapon")) {
			static_cast<items::weapon::Weapon*>(item.get())
			    ->enchantHardened = true;
		} else if (item->isInstanceOf(
		               "com.shatteredpixel.shatteredpixeldungeon.items.armor."
		               "Armor")) {
			static_cast<items::armor::Armor*>(item.get())->glyphHardened =
			    true;
		}

		actors::mobs::npcs::Blacksmith::Quest::favor -=
		    500 + 1000 * actors::mobs::npcs::Blacksmith::Quest::hardens;
		++actors::mobs::npcs::Blacksmith::Quest::hardens;

		if (owner_ != nullptr) owner_->hide();

		// Java: Sample.INSTANCE.play(Assets.Sounds.EVOKE). No sample bank or
		// path->id mapping; placeholder id 0.
		watabou::noosa::Sample::instance().play(0);
		items::Item::evoke(Dungeon::hero.get());

		if (!actors::mobs::npcs::Blacksmith::Quest::rewardsAvailable()) {
			journal::Notes::remove(journal::Notes::Landmark::TROLL);
		}
	}

private:
	WndBlacksmith* owner_;
};

// Java's WndBlacksmith.UpgradeSelector.
class UpgradeSelector : public WndBag::ItemSelector {
public:
	explicit UpgradeSelector(WndBlacksmith* owner) : owner_(owner) {}

	std::string textPrompt() override {
		return messages::Messages::get(&kWndUpgradeSelectorClass, "prompt")
		    .str();
	}
	// Java: @Override public Class<? extends Bag> preferredBag() {
	//   return Belongings.Backpack.class; }
	const spd::Class* preferredBag() override {
		return spd::findClass(kBackpackClass);
	}
	bool itemSelectable(spd::Ref<items::Item> item) override {
		return item && item->isUpgradable() && item->isIdentified() &&
		       !item->cursed && item->level() < 2;
	}
	void onSelect(spd::Ref<items::Item> item) override {
		if (!item) return;
		item->upgrade();

		const int upgradeCost =
		    1000 + 1000 * actors::mobs::npcs::Blacksmith::Quest::upgrades;
		actors::mobs::npcs::Blacksmith::Quest::favor -= upgradeCost;
		++actors::mobs::npcs::Blacksmith::Quest::upgrades;

		if (owner_ != nullptr) owner_->hide();

		// Java: Sample.INSTANCE.play(Assets.Sounds.EVOKE). No sample bank or
		// path->id mapping; placeholder id 0.
		watabou::noosa::Sample::instance().play(0);
		actors::hero::Hero* hero = Dungeon::hero.get();
		if (hero != nullptr) {
			items::scrolls::ScrollOfUpgrade::upgrade(hero);
			items::Item::evoke(hero);
		}

		Badges::validateItemLevelAquired(*item);

		if (!actors::mobs::npcs::Blacksmith::Quest::rewardsAvailable()) {
			journal::Notes::remove(journal::Notes::Landmark::TROLL);
		}

		// Java: Catalog.countUse(item.getClass()). The port registry is keyed
		// by the item's Java class name.
		spd::Class* itemClass = spd::findClass(item->javaClassName());
		if (itemClass != nullptr) {
			journal::Catalog::countUse(itemClass);
		}
	}

private:
	WndBlacksmith* owner_;
};

// Java's WndSmith$WndSmith$RewardWindow (a WndInfoItem with confirm/cancel).
class SmithRewardWindow : public WndInfoItem {
public:
	SmithRewardWindow(actors::hero::Hero* hero, spd::Ref<items::Item> item,
	                  std::function<void()> onConfirmed)
	    : WndInfoItem(item),
	      hero_(hero),
	      item_(std::move(item)),
	      onConfirmed_(std::move(onConfirmed)) {
		spd::Ref<ui::RedButton> btnConfirm = ui::RedButton::create(
		    messages::Messages::get(&kWndSadGhostClass, "confirm").str());
		btnConfirm->setOnClick([this]() {
			// State first, hide last: hide() destroys this window.
			if (item_) {
				// Java: if (item instanceof Weapon && smithEnchant != null)
				//   ((Weapon)item).enchant(smithEnchant); else if (item
				//   instanceof Armor && smithGlyph != null)
				//   ((Armor)item).inscribe(smithGlyph);
				if (item_->isInstanceOf(
				        "com.shatteredpixel.shatteredpixeldungeon.items."
				        "weapon.Weapon") &&
				    actors::mobs::npcs::Blacksmith::Quest::smithEnchant) {
					static_cast<items::weapon::Weapon*>(item_.get())
					    ->enchant(
					        actors::mobs::npcs::Blacksmith::Quest::smithEnchant);
				} else if (item_->isInstanceOf(
				               "com.shatteredpixel.shatteredpixeldungeon."
				               "items.armor.Armor") &&
				           actors::mobs::npcs::Blacksmith::Quest::smithGlyph) {
					static_cast<items::armor::Armor*>(item_.get())
					    ->inscribe(
					        actors::mobs::npcs::Blacksmith::Quest::smithGlyph);
				}
				item_->identify(false);
				// Java: Sample.INSTANCE.play(Assets.Sounds.EVOKE). No sample
				// bank or path->id mapping; placeholder sample id 0.
				watabou::noosa::Sample::instance().play(0);
				if (hero_ != nullptr) items::Item::evoke(hero_);
				if (hero_ != nullptr && item_->doPickUp(hero_)) {
					utils::GLog::i(
					    messages::Messages::capitalize(
					        messages::Messages::get(&kHeroClass,
					                                "you_now_have",
					                                item_->name()))
					        .str());
				} else if (hero_ != nullptr && Dungeon::level != nullptr) {
					spd::Ref<items::Heap> dropped =
					    Dungeon::level->drop(item_, hero_->pos);
					if (dropped != nullptr && dropped->sprite != nullptr) {
						dropped->sprite->drop();
					}
				}
			}
			if (onConfirmed_) onConfirmed_();
			hide();
		});
		btnConfirm->setRect(0.0f, static_cast<float>(height()) + 2.0f,
		                    static_cast<float>(width()) / 2.0f - 1.0f, 16.0f);
		add(btnConfirm);

		spd::Ref<ui::RedButton> btnCancel = ui::RedButton::create(
		    messages::Messages::get(&kWndSadGhostClass, "cancel").str());
		btnCancel->setOnClick([this]() { hide(); });
		btnCancel->setRect(btnConfirm->right() + 2.0f, btnConfirm->top(),
		                   btnConfirm->width(), 16.0f);
		add(btnCancel);

		resize(width(), static_cast<int>(btnCancel->bottom()));
	}

private:
	actors::hero::Hero* hero_ = nullptr;
	spd::Ref<items::Item> item_;
	std::function<void()> onConfirmed_;
};

}  // namespace

// Java: public WndBlacksmith( Blacksmith troll, Hero hero )
WndBlacksmith::WndBlacksmith(actors::mobs::npcs::Blacksmith& troll,
                             actors::hero::Hero& hero)
    : Window() {
	// Java: int width = PixelScene.landscape() ? WIDTH_L : WIDTH_P;
	const int width =
	    scenes::PixelScene::landscape() ? WIDTH_L : WIDTH_P;

	actors::hero::Hero* heroPtr = &hero;
	actors::mobs::npcs::Blacksmith* trollPtr = &troll;

	// Java: IconTitle titlebar = new IconTitle();
	//       titlebar.icon( troll.sprite() );
	//       titlebar.label( Messages.titleCase( troll.name() ) );
	//       titlebar.setRect( 0, 0, width, 0 );
	//       add( titlebar );
	// TODO(Mob::sprite): CharSprite/BlacksmithSprite are ported, but
	// troll.sprite() is still a loud refusal (no sprite factory), and
	// IconTitle::icon takes an owning Ref<Image> while Char::sprite is a raw
	// pointer; the title keeps the text half.
	spd::Ref<IconTitle> titlebar = spd::makeRef<IconTitle>();
	titlebar->label(blacksmithName(*trollPtr));
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(width), 0.0f);
	add(titlebar);

	// Java: RenderedTextBlock message = PixelScene.renderTextBlock(
	//           Messages.get(this, "prompt", Blacksmith.Quest.favor), 6 );
	//       message.maxWidth( width );
	//       message.setPos(0, titlebar.bottom() + GAP);
	//       add( message );
	spd::Ref<ui::RenderedTextBlock> message =
	    spd::makeRef<ui::RenderedTextBlock>(
	        messages::Messages::get(&kWndBlacksmithClass, "prompt",
	                                actors::mobs::npcs::Blacksmith::Quest::favor)
	            .str(),
	        6);
	message->maxWidth(width);
	message->setPos(0.0f, titlebar->bottom() + static_cast<float>(GAP));
	add(message);

	// Java: ArrayList<RedButton> buttons = new ArrayList<>();
	std::vector<spd::Ref<ui::RedButton>> buttons;

	// ---------------------------------------------------------- pickaxe
	// Java: int pickaxeCost = Blacksmith.Quest.freePickaxe ? 0 : 250;
	const int pickaxeCost =
	    actors::mobs::npcs::Blacksmith::Quest::freePickaxe ? 0 : 250;
	// Java: RedButton pickaxe = new RedButton(
	//           Messages.get(this, "pickaxe", pickaxeCost), 6){...};
	spd::Ref<ui::RedButton> pickaxe = ui::RedButton::create(
	    messages::Messages::get(&kWndBlacksmithClass, "pickaxe", pickaxeCost)
	        .str(),
	    6);
	pickaxe->setOnClick([this, heroPtr, pickaxeCost, trollPtr]() {
		const std::string title = blacksmithName(*trollPtr);
		const std::string verify =
		    messages::Messages::get(&kWndBlacksmithClass, "pickaxe_verify")
		        .str() +
		    (pickaxeCost == 0
		         ? "\n\n" +
		               messages::Messages::get(&kWndBlacksmithClass,
		                                       "pickaxe_free")
		                   .str()
		         : std::string());
		showWindow(spd::makeRef<LambdaOptions>(
		    nullptr, title, verify,
		    std::vector<std::string>{
		        messages::Messages::get(&kWndBlacksmithClass, "pickaxe_yes")
		            .str(),
		        messages::Messages::get(&kWndBlacksmithClass, "pickaxe_no")
		            .str()},
		    [this, heroPtr, pickaxeCost](int index) {
			    if (index != 0) return;
			    spd::Ref<items::Item> questPickaxe =
			        actors::mobs::npcs::Blacksmith::Quest::pickaxe;
			    if (questPickaxe == nullptr) return;
			    if (questPickaxe->doPickUp(heroPtr)) {
				    utils::GLog::i(
				        messages::Messages::capitalize(
				            messages::Messages::get(
				                &kHeroClass, "you_now_have",
				                questPickaxe->name()))
				            .str());
			    } else if (Dungeon::level != nullptr) {
				    spd::Ref<items::Heap> dropped = Dungeon::level->drop(
				        questPickaxe, heroPtr->pos);
				    if (dropped != nullptr && dropped->sprite != nullptr) {
					    dropped->sprite->drop();
				    }
			    }
			    actors::mobs::npcs::Blacksmith::Quest::favor -= pickaxeCost;
			    actors::mobs::npcs::Blacksmith::Quest::pickaxe = nullptr;
			    hide();
			    if (!actors::mobs::npcs::Blacksmith::Quest::
			            rewardsAvailable()) {
				    journal::Notes::remove(journal::Notes::Landmark::TROLL);
			    }
		    }));
	});
	// Java: pickaxe.enable(Blacksmith.Quest.pickaxe != null
	//                       && Blacksmith.Quest.favor >= pickaxeCost);
	pickaxe->enable(actors::mobs::npcs::Blacksmith::Quest::pickaxe != nullptr &&
	                actors::mobs::npcs::Blacksmith::Quest::favor >= pickaxeCost);
	buttons.push_back(pickaxe);

	// --------------------------------------------------------- reforge
	// Java: int reforgecost = 500 + 1000*Blacksmith.Quest.reforges;
	const int reforgecost =
	    500 + 1000 * actors::mobs::npcs::Blacksmith::Quest::reforges;
	spd::Ref<ui::RedButton> reforge = ui::RedButton::create(
	    messages::Messages::get(&kWndBlacksmithClass, "reforge", reforgecost)
	        .str(),
	    6);
	reforge->setOnClick([this, trollPtr]() {
		showWindow(spd::makeRef<WndReforge>(*trollPtr, *this));
	});
	reforge->enable(
	    actors::mobs::npcs::Blacksmith::Quest::favor >= reforgecost);
	buttons.push_back(reforge);

	// ----------------------------------------------------------- harden
	// Java: int hardenCost = 500 + 1000*Blacksmith.Quest.hardens;
	const int hardenCost =
	    500 + 1000 * actors::mobs::npcs::Blacksmith::Quest::hardens;
	spd::Ref<ui::RedButton> harden = ui::RedButton::create(
	    messages::Messages::get(&kWndBlacksmithClass, "harden", hardenCost)
	        .str(),
	    6);
	harden->setOnClick([this]() {
		selectItem(spd::makeRef<HardenSelector>(this));
	});
	harden->enable(
	    actors::mobs::npcs::Blacksmith::Quest::favor >= hardenCost);
	buttons.push_back(harden);

	// ---------------------------------------------------------- upgrade
	// Java: int upgradeCost = 1000 + 1000*Blacksmith.Quest.upgrades;
	const int upgradeCost =
	    1000 + 1000 * actors::mobs::npcs::Blacksmith::Quest::upgrades;
	spd::Ref<ui::RedButton> upgrade = ui::RedButton::create(
	    messages::Messages::get(&kWndBlacksmithClass, "upgrade", upgradeCost)
	        .str(),
	    6);
	upgrade->setOnClick([this]() {
		selectItem(spd::makeRef<UpgradeSelector>(this));
	});
	upgrade->enable(
	    actors::mobs::npcs::Blacksmith::Quest::favor >= upgradeCost);
	buttons.push_back(upgrade);

	// ------------------------------------------------------------ smith
	spd::Ref<ui::RedButton> smith = ui::RedButton::create(
	    messages::Messages::get(&kWndBlacksmithClass, "smith", 2000).str(), 6);
	smith->setOnClick([this, heroPtr, trollPtr]() {
		const std::string title = blacksmithName(*trollPtr);
		showWindow(spd::makeRef<LambdaOptions>(
		    nullptr, title,
		    messages::Messages::get(&kWndBlacksmithClass, "smith_verify").str(),
		    std::vector<std::string>{
		        messages::Messages::get(&kWndBlacksmithClass, "smith_yes")
		            .str(),
		        messages::Messages::get(&kWndBlacksmithClass, "smith_no")
		            .str()},
		    [this, heroPtr, trollPtr](int index) {
			    if (index != 0) return;
			    actors::mobs::npcs::Blacksmith::Quest::favor -= 2000;
			    ++actors::mobs::npcs::Blacksmith::Quest::smiths;
			    hide();
			    showWindow(spd::makeRef<WndSmith>(*trollPtr, *heroPtr));
		    }));
	});
	smith->enable(actors::mobs::npcs::Blacksmith::Quest::favor >= 2000);
	buttons.push_back(smith);

	// --------------------------------------------------------- cash out
	spd::Ref<ui::RedButton> cashOut = ui::RedButton::create(
	    messages::Messages::get(&kWndBlacksmithClass, "cashout").str(), 6);
	cashOut->setOnClick([this, heroPtr, trollPtr]() {
		const std::string title = blacksmithName(*trollPtr);
		showWindow(spd::makeRef<LambdaOptions>(
		    nullptr, title,
		    messages::Messages::get(&kWndBlacksmithClass, "cashout_verify",
		                            actors::mobs::npcs::Blacksmith::Quest::favor)
		        .str(),
		    std::vector<std::string>{
		        messages::Messages::get(&kWndBlacksmithClass, "cashout_yes")
		            .str(),
		        messages::Messages::get(&kWndBlacksmithClass, "cashout_no")
		            .str()},
		    [this, heroPtr](int index) {
			    if (index != 0) return;
			    spd::Ref<items::Gold> gold = spd::makeRef<items::Gold>(
			        actors::mobs::npcs::Blacksmith::Quest::favor);
			    gold->doPickUp(heroPtr, heroPtr->pos);
			    actors::mobs::npcs::Blacksmith::Quest::favor = 0;
			    hide();
		    }));
	});
	cashOut->enable(actors::mobs::npcs::Blacksmith::Quest::favor > 0);
	buttons.push_back(cashOut);

	// Java: float pos = message.bottom() + 3*GAP;
	//       for (RedButton b : buttons) {
	//           b.leftJustify = true; b.multiline = true;
	//           b.setSize(width, b.reqHeight());
	//           b.setRect(0, pos, width, b.reqHeight());
	//           b.enable(b.active);
	//           add(b); pos = b.bottom() + GAP; }
	float pos = message->bottom() + 3.0f * static_cast<float>(GAP);
	for (const spd::Ref<ui::RedButton>& b : buttons) {
		b->leftJustify = true;
		b->multiline = true;
		b->setSize(static_cast<float>(width), b->reqHeight());
		b->setRect(0.0f, pos, static_cast<float>(width), b->reqHeight());
		b->enable(b->active);
		add(b);
		pos = b->bottom() + static_cast<float>(GAP);
	}

	// Java: resize(width, (int)pos);
	resize(width, static_cast<int>(pos));
}

// ---------------------------------------------------------------- WndReforge

// Java: public WndReforge( Blacksmith troll, Window wndParent )
WndBlacksmith::WndReforge::WndReforge(
    actors::mobs::npcs::Blacksmith& troll, WndBlacksmith& wndParent)
    : Window() {
	// Java: IconTitle titlebar = new IconTitle();
	//       titlebar.icon( troll.sprite() );
	//       titlebar.label( Messages.titleCase( troll.name() ) );
	//       titlebar.setRect( 0, 0, WIDTH, 0 );
	//       add( titlebar );
	spd::Ref<IconTitle> titlebar = spd::makeRef<IconTitle>();
	titlebar->label(blacksmithName(troll));
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
	add(titlebar);

	// Java: RenderedTextBlock message = PixelScene.renderTextBlock(
	//           Messages.get(this, "message"), 6 );
	//       message.maxWidth( WIDTH);
	//       message.setPos(0, titlebar.bottom() + GAP);
	//       add( message );
	spd::Ref<ui::RenderedTextBlock> message =
	    spd::makeRef<ui::RenderedTextBlock>(
	        messages::Messages::get(&kWndReforgeClass, "message").str(), 6);
	message->maxWidth(WIDTH);
	message->setPos(0.0f, titlebar->bottom() + GAP);
	add(message);

	// Java: btnItem1 = new ItemButton() { onClick() { btnPressed = btnItem1;
	//             GameScene.selectItem(itemSelector); } };
	//         btnItem1.setRect((WIDTH-BTN_GAP)/2 - BTN_SIZE, ...);
	auto updateReforge = [this]() {
		spd::Ref<items::Item> item1 = btnItem1 ? btnItem1->item() : nullptr;
		spd::Ref<items::Item> item2 = btnItem2 ? btnItem2->item() : nullptr;
		const bool enabled =
		    item1 && item2 && item1 != item2 &&
		    std::strcmp(item1->javaClassName(), item2->javaClassName()) == 0;
		btnReforge->enable(enabled);
	};
	spd::Ref<ReforgeSelector> selector = spd::makeRef<ReforgeSelector>(
	    [this, updateReforge](spd::Ref<items::Item> item) {
		    // Java: if (item != null && btnPressed.parent != null).
		    if (item && btnPressed && btnPressed->parent != nullptr) {
			    btnPressed->item(item);
			    updateReforge();
		    }
	    });

	btnItem1 = spd::makeRef<LambdaItemButton>([this, selector]() {
		btnPressed = btnItem1;
		selectItem(selector);
	});
	btnItem1->init();
	btnItem1->setRect((static_cast<float>(WIDTH) - BTN_GAP) / 2.0f -
	                      static_cast<float>(BTN_SIZE),
	                  message->top() + message->height() + BTN_GAP,
	                  static_cast<float>(BTN_SIZE),
	                  static_cast<float>(BTN_SIZE));
	add(btnItem1);

	btnItem2 = spd::makeRef<LambdaItemButton>([this, selector]() {
		btnPressed = btnItem2;
		selectItem(selector);
	});
	btnItem2->init();
	btnItem2->setRect(btnItem1->right() + BTN_GAP, btnItem1->top(),
	                  static_cast<float>(BTN_SIZE),
	                  static_cast<float>(BTN_SIZE));
	add(btnItem2);

	// Java: btnReforge = new RedButton( Messages.get(this, "reforge") ) {
	//           onClick() { ...upgrade the better item... } };
	//       btnReforge.enable( false );
	//       btnReforge.setRect( 0, btnItem1.bottom() + BTN_GAP, WIDTH, 20 );
	//       add( btnReforge );
	//       resize( WIDTH, (int)btnReforge.bottom() );
	btnReforge = ui::RedButton::create(
	    messages::Messages::get(&kWndReforgeClass, "reforge").str());
	btnReforge->setOnClick([this, &wndParent]() {
		spd::Ref<items::Item> item1 = btnItem1 ? btnItem1->item() : nullptr;
		spd::Ref<items::Item> item2 = btnItem2 ? btnItem2->item() : nullptr;
		if (!item1 || !item2 || item1 == item2) return;

		spd::Ref<items::Item> first =
		    item1->trueLevel() >= item2->trueLevel() ? item1 : item2;
		spd::Ref<items::Item> second = first == item1 ? item2 : item1;

		// Java: Sample.INSTANCE.play(Assets.Sounds.EVOKE). The asset path is
		// declared, but there is no sample bank or path->id mapping, so the
		// placeholder sample id 0 (a synthesised tone) is played.
		watabou::noosa::Sample::instance().play(0);

		actors::hero::Hero* hero = Dungeon::hero.get();
		if (hero != nullptr) {
			items::scrolls::ScrollOfUpgrade::upgrade(hero);
			items::Item::evoke(hero);

			if (second->isEquipped(hero) &&
			    second->isInstanceOf(
			        "com.shatteredpixel.shatteredpixeldungeon.items."
			        "EquipableItem")) {
				static_cast<items::EquipableItem*>(second.get())
				    ->doUnequip(hero, false);
			}
			second->detachAll(&hero->belongings.backpack);
		}

		if (second->isInstanceOf(
		        "com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor")) {
			spd::Ref<items::BrokenSeal> seal =
			    static_cast<items::armor::Armor*>(second.get())->checkSeal();
			if (seal != nullptr && hero != nullptr &&
			    Dungeon::level != nullptr) {
				Dungeon::level->drop(seal, hero->pos);
			}
		}
		// Java: else if (second instanceof MissileWeapon) Buff.affect(hero,
		//   MissileWeapon.UpgradedSetTracker.class).levelThresholds.put(
		//   ((MissileWeapon) second).setID, Integer.MAX_VALUE);
		if (second->isInstanceOf(
		        "com.shatteredpixel.shatteredpixeldungeon.items.weapon."
		        "missiles.MissileWeapon")) {
			// Java assumes Dungeon.hero is non-null; keep this file's guard.
			if (hero != nullptr) {
				actors::buffs::Buff::affect<
					items::weapon::missiles::MissileWeapon::
						UpgradedSetTracker>(Dungeon::hero,
				                            kUpgradedSetTrackerName)
					->levelThresholds.put(
						static_cast<
							items::weapon::missiles::MissileWeapon&>(*second)
							.setID,
						std::numeric_limits<int32_t>::max());
			}
		}

		// Java: preserves enchant/glyphs if present.
		if (first->isInstanceOf(
		        "com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon") &&
		    static_cast<items::weapon::Weapon*>(first.get())->hasGoodEnchant()) {
			static_cast<items::weapon::Weapon*>(first.get())->upgrade(true);
		} else if (first->isInstanceOf(
		               "com.shatteredpixel.shatteredpixeldungeon.items.armor."
		               "Armor") &&
		           static_cast<items::armor::Armor*>(first.get())
		               ->hasGoodGlyph()) {
			static_cast<items::armor::Armor*>(first.get())->upgrade(true);
		} else {
			first->upgrade();
		}
		Badges::validateItemLevelAquired(*first);
		items::Item::updateQuickslot();

		actors::mobs::npcs::Blacksmith::Quest::favor -=
		    500 + 1000 * actors::mobs::npcs::Blacksmith::Quest::reforges;
		++actors::mobs::npcs::Blacksmith::Quest::reforges;

		if (!actors::mobs::npcs::Blacksmith::Quest::rewardsAvailable()) {
			journal::Notes::remove(journal::Notes::Landmark::TROLL);
		}

		hide();
		wndParent.hide();
	});
	btnReforge->enable(false);
	btnReforge->setRect(0.0f, btnItem1->bottom() + BTN_GAP,
	                    static_cast<float>(WIDTH), 20.0f);
	add(btnReforge);

	resize(WIDTH, static_cast<int>(btnReforge->bottom()));
}

// ------------------------------------------------------------------ WndSmith

// Java: public WndSmith( Blacksmith troll, Hero hero )
WndBlacksmith::WndSmith::WndSmith(actors::mobs::npcs::Blacksmith& troll,
                                 actors::hero::Hero& hero)
    : Window() {
	// Java: IconTitle titlebar = new IconTitle();
	//       titlebar.icon(troll.sprite());
	//       titlebar.label(Messages.titleCase(troll.name()));
	//       RenderedTextBlock message =
	//           PixelScene.renderTextBlock( Messages.get(this, "prompt"), 6 );
	//       titlebar.setRect( 0, 0, WIDTH, 0 );
	//       add( titlebar );
	//       message.maxWidth(WIDTH);
	//       message.setPos(0, titlebar.bottom() + GAP);
	//       add( message );
	spd::Ref<IconTitle> titlebar = spd::makeRef<IconTitle>();
	titlebar->label(blacksmithName(troll));
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
	add(titlebar);

	spd::Ref<ui::RenderedTextBlock> message =
	    spd::makeRef<ui::RenderedTextBlock>(
	        messages::Messages::get(&kWndSmithClass, "prompt").str(), 6);
	message->maxWidth(WIDTH);
	message->setPos(0.0f, titlebar->bottom() + static_cast<float>(GAP));
	add(message);

	// Java: if (Blacksmith.Quest.smithRewards == null
	//           || Blacksmith.Quest.smithRewards.isEmpty())
	//           Blacksmith.Quest.generateRewards(false);
	if (actors::mobs::npcs::Blacksmith::Quest::smithRewards.size() == 0) {
		actors::mobs::npcs::Blacksmith::Quest::generateRewards(false);
	}

	// Java: for (Item i : Blacksmith.Quest.smithRewards) { ItemButton
	// btnReward = new ItemButton() { onClick() { GameScene.show(new
	// RewardWindow(troll, hero, item())); } }; btnReward.item(i); ... }
	actors::hero::Hero* heroPtr = &hero;
	int count = 0;
	for (const spd::Ref<items::Item>& reward :
	     actors::mobs::npcs::Blacksmith::Quest::smithRewards) {
		++count;
		spd::Ref<LambdaItemButton> btnReward =
		    spd::makeRef<LambdaItemButton>([this, heroPtr, reward]() {
			    showWindow(spd::makeRef<SmithRewardWindow>(
			        heroPtr, reward, [this]() {
				        hide();
				        actors::mobs::npcs::Blacksmith::Quest::smithRewards
				            .clear();
				        if (!actors::mobs::npcs::Blacksmith::Quest::
				                rewardsAvailable()) {
					        journal::Notes::remove(
					            journal::Notes::Landmark::TROLL);
				        }
			        }));
		    });
		btnReward->init();
		btnReward->item(reward);
		const int rewardCount = static_cast<int>(
		    actors::mobs::npcs::Blacksmith::Quest::smithRewards.size());
		// Java: count*(WIDTH - BTN_GAP) / smithRewards.size() - BTN_SIZE,
		// integer arithmetic.
		btnReward->setRect(
		    static_cast<float>(count * (WIDTH - BTN_GAP) / rewardCount -
		                       BTN_SIZE),
		    message->top() + message->height() +
		        static_cast<float>(BTN_GAP),
		    static_cast<float>(BTN_SIZE), static_cast<float>(BTN_SIZE));
		add(btnReward);
	}

	// Java: resize(WIDTH, (int)message.bottom() + 2*BTN_GAP + BTN_SIZE);
	resize(WIDTH, static_cast<int>(message->bottom()) + 2 * BTN_GAP +
	                  BTN_SIZE);
}

// Java: @Override public void onBackPressed() { // do nothing }
void WndBlacksmith::WndSmith::onBackPressed() {
	// do nothing
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
