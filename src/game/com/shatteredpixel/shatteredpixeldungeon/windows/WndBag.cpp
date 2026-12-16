// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndBag.
// See WndBag.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindofMisc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/InventorySlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RightClickMenu.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUseItem.h"
#include "game/com/watabou/input/GameAction.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

ui::Window* WndBag::INSTANCE = nullptr;
items::bags::Bag* WndBag::lastBag_ = nullptr;

int WndBag::SLOT_WIDTH_P = 28;
int WndBag::SLOT_WIDTH_L = 28;
int WndBag::SLOT_HEIGHT_P = 28;
int WndBag::SLOT_HEIGHT_L = 28;

namespace {

const char* const BAG_CLASS =
    "com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag";
const char* const BACKPACK_CLASS =
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$Backpack";

// Java: Dungeon.hero.belongings.getBags(): the backpack first, then every bag
// reached through the belongings iterator (which flattens nested bags).
// Belongings::getBags() itself is not ported; its two steps are.
std::vector<items::bags::Bag*> bagsOf(actors::hero::Hero& hero) {
	std::vector<items::bags::Bag*> bags;
	bags.push_back(&hero.belongings.backpack);
	actors::hero::Belongings::ItemIterator it = hero.belongings.iterator();
	while (it.hasNext()) {
		spd::Ref<items::Item> item = it.next();
		if (item && item->isInstanceOf(BAG_CLASS)) {
			bags.push_back(static_cast<items::bags::Bag*>(item.get()));
		}
	}
	return bags;
}

// Java: Game.scene().addToFront(...). The scene owns the window.
void showWindow(const spd::Ref<ui::Window>& w) {
	if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

// Java's anonymous RightClickMenu subclass in BagSlot::onRightClick():
// selecting an action closes the bag window too.
class BagRightClickMenu : public ui::RightClickMenu {
public:
	BagRightClickMenu(WndBag* owner, spd::Ref<items::Item> item)
	    : RightClickMenu(std::move(item)), owner_(owner) {}

	void onSelect(int index) override {
		ui::RightClickMenu::onSelect(index);
		if (owner_ != nullptr) owner_->hide();
	}

private:
	WndBag* owner_;
};

}  // namespace

// Java: @Override public boolean onSignal(KeyEvent event) -- the INVENTORY key
// closes the bag. Window has no virtual onSignal in the port, so this is a
// separate key listener, the WndTabbed::TabKeyListener pattern.
class WndBag::InventoryKeyListener
    : public watabou::input::KeyEvent::Listener {
public:
	explicit InventoryKeyListener(WndBag* owner) : owner_(owner) {}

	bool onSignal(
	    const spd::Ref<watabou::input::KeyEvent>& event) override {
		if (owner_ == nullptr || !event) return false;
		if (event->pressed &&
		    watabou::input::KeyBindings::getActionForKey(*event) ==
		        SPDAction::INVENTORY()) {
			owner_->onBackPressed();
			return true;
		}
		return false;
	}

private:
	WndBag* owner_;
};

// Java's anonymous InventorySlot inside placeItem().
class WndBag::BagSlot : public ui::InventorySlot {
public:
	BagSlot(WndBag* owner, spd::Ref<items::Item> item)
	    : InventorySlot(item), owner_(owner), item_(std::move(item)) {}

protected:
	void onClick() override {
		if (owner_ == nullptr) return;

		// Copy everything the branches need: hiding the WndBag destroys its
		// children (this slot included) right away, so the members must not
		// be read after hide().
		WndBag* owner = owner_;
		spd::Ref<items::Item> item = item_;
		spd::Ref<WndBag::ItemSelector> selector = owner->selector_;

		const bool isLastBag = owner->lastBag_ == item.get();
		const bool contained =
		    item && owner->lastBag_ &&
		    owner->lastBag_->contains(item.get());
		const bool equipped =
		    item && Dungeon::hero && item->isEquipped(Dungeon::hero.get());

		if (!isLastBag && !contained && !equipped) {
			owner->hide();
		} else if (selector) {
			if (selector->hideAfterSelecting()) {
				owner->hide();
			}
			selector->onSelect(item);
		} else if (item) {
			showWindow(spd::makeRef<WndUseItem>(owner, item));
		}
	}

	void onRightClick() override {
		if (owner_ == nullptr) return;

		WndBag* owner = owner_;
		spd::Ref<items::Item> item = item_;
		spd::Ref<WndBag::ItemSelector> selector = owner->selector_;

		const bool isLastBag = owner->lastBag_ == item.get();
		const bool contained =
		    item && owner->lastBag_ &&
		    owner->lastBag_->contains(item.get());
		const bool equipped =
		    item && Dungeon::hero && item->isEquipped(Dungeon::hero.get());

		if (!isLastBag && !contained && !equipped) {
			owner->hide();
		} else if (selector) {
			if (selector->hideAfterSelecting()) {
				owner->hide();
			}
			selector->onSelect(item);
		} else if (item) {
			spd::Ref<BagRightClickMenu> menu =
			    spd::makeRef<BagRightClickMenu>(owner, item);
			if (owner->parent != nullptr) {
				owner->parent->addToFront(menu);
			}
			menu->camera_ = owner->camera();
			watabou::utils::PointF mousePos =
			    watabou::input::PointerEvent::currentHoverPos();
			if (menu->camera_ != nullptr) {
				mousePos = menu->camera_->screenToCamera(
				    static_cast<int>(mousePos.x),
				    static_cast<int>(mousePos.y));
			}
			menu->setPos(mousePos.x - 3.0f, mousePos.y - 3.0f);
		}
	}

	bool onLongClick() override {
		if (owner_ == nullptr) return false;

		WndBag* owner = owner_;
		spd::Ref<items::Item> item = item_;
		spd::Ref<WndBag::ItemSelector> selector = owner->selector_;

		if (!selector && item && !item->defaultAction().empty()) {
			// State first, hide last (the WndOptions rule): hide() destroys
			// this slot while its callback is still running.
			ui::QuickSlotButton::set(item);
			owner->hide();
			return true;
		} else if (selector) {
			showWindow(spd::makeRef<WndInfoItem>(item));
			return true;
		}
		return false;
	}

private:
	WndBag* owner_;
	spd::Ref<items::Item> item_;
};

// Java's private inner class BagTab extends IconTab.
class WndBag::BagTab : public IconTab {
public:
	BagTab(WndBag* owner, items::bags::Bag* bag, int index)
	    : IconTab(owner, owner->icon(bag)), bag(bag), index(index) {}

	// Java's field is private; the enclosing WndBag reads it, which C++
	// nested classes cannot do in the other direction, so it is public here.
	items::bags::Bag* bag = nullptr;
	int index = 0;

protected:
	watabou::input::GameAction keyAction() override {
		switch (index) {
			case 1:
			default:
				return SPDAction::BAG_1();
			case 2:
				return SPDAction::BAG_2();
			case 3:
				return SPDAction::BAG_3();
			case 4:
				return SPDAction::BAG_4();
			case 5:
				return SPDAction::BAG_5();
		}
	}

public:
	std::string hoverText() override {
		return messages::Messages::titleCase(bag ? bag->name()
		                                         : spd::String())
		    .str();
	}
};

WndBag::Placeholder::Placeholder(int image) { image_ = image; }

spd::String WndBag::Placeholder::name() {
	// Java returns null; the port's null String is the empty string.
	return spd::String();
}

bool WndBag::Placeholder::isIdentified() { return true; }

bool WndBag::Placeholder::isEquipped(actors::hero::Hero* hero) {
	(void)hero;
	return true;
}

bool WndBag::Placeholder::isInstanceOf(const char* javaClassName) const {
	// The nested class is not in the save registry (permanent exclusion), so
	// its JVM name is spelled here for the port's instanceof checks.
	static constexpr const char* kPlaceholder =
	    "com.shatteredpixel.shatteredpixeldungeon.windows.WndBag$Placeholder";
	if (javaClassName != nullptr &&
	    std::strcmp(javaClassName, kPlaceholder) == 0) {
		return true;
	}
	return items::Item::isInstanceOf(javaClassName);
}

WndBag::WndBag(items::bags::Bag* bag) : WndBag(bag, nullptr) {}

WndBag::WndBag(items::bags::Bag* bag, spd::Ref<ItemSelector> selector)
    : WndTabbed(), selector_(std::move(selector)) {
	if (INSTANCE != nullptr) {
		INSTANCE->hide();
	}
	INSTANCE = this;

	// Java's onSignal override: INVENTORY closes the bag. Added after
	// WndTabbed's tab listener, so (stack mode) it runs first.
	inventoryListener_ = spd::makeRef<InventoryKeyListener>(this);
	watabou::input::KeyEvent::addKeyListener(inventoryListener_);

	lastBag_ = bag;

	slotWidth = scenes::PixelScene::landscape() ? SLOT_WIDTH_L
	                                           : SLOT_WIDTH_P;
	slotHeight = scenes::PixelScene::landscape() ? SLOT_HEIGHT_L
	                                             : SLOT_HEIGHT_P;

	nCols = scenes::PixelScene::landscape() ? COLS_L : COLS_P;
	// We expect to lay out 25 slots in all cases.
	nRows = static_cast<int>(
	    std::ceil(25.0f / static_cast<float>(nCols)));

	int windowWidth = slotWidth * nCols + SLOT_MARGIN * (nCols - 1);
	int windowHeight =
	    TITLE_HEIGHT + slotHeight * nRows + SLOT_MARGIN * (nRows - 1);

	const int screenW = scenes::PixelScene::uiCamera
	                        ? scenes::PixelScene::uiCamera->width
	                        : watabou::noosa::Game::width;
	const int screenH = scenes::PixelScene::uiCamera
	                        ? scenes::PixelScene::uiCamera->height
	                        : watabou::noosa::Game::height;

	if (scenes::PixelScene::landscape()) {
		while (slotHeight >= 24 &&
		       (windowHeight + 20 + chrome->marginTop()) > screenH) {
			slotHeight--;
			windowHeight -= nRows;
		}
	} else {
		while (slotWidth >= 26 &&
		       (windowWidth + chrome->marginHor()) > screenW) {
			slotWidth--;
			windowWidth -= nCols;
		}
	}

	placeTitle(bag, windowWidth);
	placeItems(bag);

	resize(windowWidth, windowHeight);

	// Java: for (Bag b : Dungeon.hero.belongings.getBags()) { if (b != null) {
	//   BagTab tab = new BagTab(b, i++); add(tab); tab.select(b == bag);
	//   if (b == bag) selected = tab; } }
	if (Dungeon::hero) {
		int i = 1;
		for (items::bags::Bag* b : bagsOf(*Dungeon::hero)) {
			if (b == nullptr) continue;
			spd::Ref<BagTab> tab = spd::makeRef<BagTab>(this, b, i++);
			add(spd::Ref<WndTabbed::Tab>(tab));
			tab->select(b == bag);
			if (b == bag) selected = tab.get();
		}
	}

	layoutTabs();
}

spd::Ref<WndBag::ItemSelector> WndBag::getSelector() { return selector_; }

spd::Ref<WndBag> WndBag::lastBag(spd::Ref<ItemSelector> selector) {
	if (lastBag_ != nullptr && Dungeon::hero &&
	    Dungeon::hero->belongings.backpack.contains(lastBag_)) {
		return spd::makeRef<WndBag>(lastBag_, selector);
	}
	return spd::makeRef<WndBag>(
	    Dungeon::hero ? static_cast<items::bags::Bag*>(
	                        &Dungeon::hero->belongings.backpack)
	                  : nullptr,
	    selector);
}

spd::Ref<WndBag> WndBag::getBag(spd::Ref<ItemSelector> selector) {
	if (selector && selector->preferredBag() != nullptr &&
	    Dungeon::hero) {
		// Java: if (preferredBag() == Belongings.Backpack.class) -- the
		// backpack is not reachable through the belongings iterator, so
		// this branch is explicit (Class identity via the registry).
		const spd::Class* backpackClass = spd::findClass(BACKPACK_CLASS);
		if (backpackClass != nullptr &&
		    selector->preferredBag() == backpackClass) {
			return spd::makeRef<WndBag>(
			    static_cast<items::bags::Bag*>(
			        &Dungeon::hero->belongings.backpack),
			    selector);
		}
		const char* preferredName = selector->preferredBag()->name;
		spd::Ref<items::Item> found =
		    Dungeon::hero->belongings.getItem(preferredName);
		if (found && found->isInstanceOf(BAG_CLASS)) {
			return spd::makeRef<WndBag>(
			    static_cast<items::bags::Bag*>(found.get()), selector);
		}
		return spd::makeRef<WndBag>(
		    static_cast<items::bags::Bag*>(
		        &Dungeon::hero->belongings.backpack),
		    selector);
	}
	return lastBag(selector);
}

void WndBag::placeTitle(items::bags::Bag* bag, int width) {
	float titleWidth = 0.0f;

	if (Dungeon::energy == 0) {
		spd::Ref<sprites::ItemSprite> gold =
		    spd::makeRef<sprites::ItemSprite>(sprites::ItemSpriteSheet::GOLD,
		                                     nullptr);
		gold->x = static_cast<float>(width) - gold->width;
		gold->y = (static_cast<float>(TITLE_HEIGHT) - gold->height) / 2.0f;
		scenes::PixelScene::align(gold.get());
		add(gold);

		spd::Ref<watabou::noosa::BitmapText> amt =
		    scenes::PixelScene::renderTextBlock(std::to_string(Dungeon::gold),
		                                       8);
		amt->hardlight(TITLE_COLOR);
		amt->measure();
		amt->x = static_cast<float>(width) - gold->width -
		         amt->widthScaled() - 1.0f;
		amt->y = (static_cast<float>(TITLE_HEIGHT) - amt->baseLine()) / 2.0f -
		         1.0f;
		scenes::PixelScene::align(amt.get());
		add(amt);

		titleWidth = amt->x;
	} else {
		spd::Ref<watabou::noosa::Image> gold = ui::get(ui::Icons::COIN_SML);
		gold->x = static_cast<float>(width) - gold->width - 0.5f;
		gold->y = 0.0f;
		scenes::PixelScene::align(gold.get());
		add(gold);

		spd::Ref<watabou::noosa::BitmapText> amt =
		    scenes::PixelScene::renderTextBlock(std::to_string(Dungeon::gold),
		                                       8);
		amt->hardlight(TITLE_COLOR);
		amt->measure();
		amt->x = static_cast<float>(width) - gold->width -
		         amt->widthScaled() - 2.0f;
		amt->y = 0.0f;
		scenes::PixelScene::align(amt.get());
		add(amt);

		titleWidth = amt->x;

		spd::Ref<watabou::noosa::Image> energy =
		    ui::get(ui::Icons::ENERGY_SML);
		energy->x = static_cast<float>(width) - energy->width;
		energy->y = gold->height;
		scenes::PixelScene::align(energy.get());
		add(energy);

		amt = scenes::PixelScene::renderTextBlock(
		    std::to_string(Dungeon::energy), 8);
		amt->hardlight(0x44CCFF);
		amt->measure();
		amt->x = static_cast<float>(width) - energy->width -
		         amt->widthScaled() - 1.0f;
		amt->y = energy->y;
		scenes::PixelScene::align(amt.get());
		add(amt);

		titleWidth = std::min(titleWidth, amt->x);
	}

	const std::string prompt = selector_ ? selector_->textPrompt()
	                                     : std::string();
	spd::Ref<watabou::noosa::BitmapText> txtTitle =
	    scenes::PixelScene::renderTextBlock(
	        messages::Messages::titleCase(
	            !prompt.empty() ? spd::String(prompt)
	                            : (bag ? bag->name() : spd::String()))
	            .str(),
	        8);
	txtTitle->hardlight(TITLE_COLOR);
	txtTitle->maxWidth(static_cast<int>(titleWidth) - 2);
	txtTitle->x = 1.0f;
	txtTitle->y =
	    (static_cast<float>(TITLE_HEIGHT) - txtTitle->heightScaled()) / 2.0f -
	    1.0f;
	scenes::PixelScene::align(txtTitle.get());
	add(txtTitle);
}

void WndBag::placeItems(items::bags::Bag* container) {
	if (!Dungeon::hero) {
		// Java assumes a live hero; headless there is nothing to show.
		return;
	}

	// Equipped items.
	actors::hero::Belongings& stuff = Dungeon::hero->belongings;

	auto orPlaceholder = [](spd::Ref<items::Item> item,
	                        int image) -> spd::Ref<items::Item> {
		return item ? item : spd::makeRef<WndBag::Placeholder>(image);
	};

	placeItem(orPlaceholder(stuff.weapon_,
	                        sprites::ItemSpriteSheet::WEAPON_HOLDER));
	placeItem(orPlaceholder(stuff.armor_,
	                        sprites::ItemSpriteSheet::ARMOR_HOLDER));
	placeItem(orPlaceholder(stuff.artifact_,
	                        sprites::ItemSpriteSheet::ARTIFACT_HOLDER));
	placeItem(orPlaceholder(stuff.misc_,
	                        sprites::ItemSpriteSheet::SOMETHING));
	placeItem(orPlaceholder(stuff.ring_,
	                        sprites::ItemSpriteSheet::RING_HOLDER));

	int equipped = 5;

	// The container itself if it is not the root backpack.
	if (container != nullptr &&
	    container != &stuff.backpack) {
		// A non-owning alias: the bag is owned by the hero's inventory
		// graph, exactly like Java's borrowed reference.
		placeItem(spd::Ref<items::Item>(spd::Ref<items::Item>(), container));
		count--;  // not actually inside itself
	} else if (stuff.secondWep_) {
		// The second weapon always goes to the front of the main bag.
		placeItem(stuff.secondWep_);
		equipped++;
	}

	// Items in the bag, except other containers (they have tabs at the
	// bottom in Java).
	if (container != nullptr) {
		for (const spd::Ref<items::Item>& item : container->items) {
			if (!item || !item->isInstanceOf(BAG_CLASS)) {
				placeItem(item);
			} else {
				count++;
			}
		}

		// Free space.
		while ((count - equipped) < container->capacity()) {
			placeItem(nullptr);
		}
	}
}

void WndBag::placeItem(spd::Ref<items::Item> item) {
	count++;

	const int x = col * (slotWidth + SLOT_MARGIN);
	const int y = TITLE_HEIGHT + row * (slotHeight + SLOT_MARGIN);

	spd::Ref<BagSlot> slot = spd::makeRef<BagSlot>(this, item);
	// C++ two-phase construction: Java's constructor already ran
	// createChildren().
	slot->init();
	slot->setRect(static_cast<float>(x), static_cast<float>(y),
	              static_cast<float>(slotWidth),
	              static_cast<float>(slotHeight));
	add(slot);

	if (!item || (selector_ && !selector_->itemSelectable(item))) {
		slot->enable(false);
	}

	if (++col >= nCols) {
		col = 0;
		row++;
	}
}

void WndBag::onClick(Tab* tab) {
	// No RTTI: every tab added by WndBag is a BagTab.
	BagTab* bagTab = static_cast<BagTab*>(tab);
	items::bags::Bag* bag = bagTab->bag;
	spd::Ref<ItemSelector> selector = selector_;

	hide();

	spd::Ref<ui::Window> w = spd::makeRef<WndBag>(bag, selector);
	if (scenes::GameScene::scene != nullptr &&
	    watabou::noosa::Game::scene() ==
	        static_cast<watabou::noosa::Scene*>(scenes::GameScene::scene)) {
		scenes::GameScene::show(w);
	} else if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

int WndBag::tabHeight() {
	return 20;
}

WndBag::~WndBag() {
	if (inventoryListener_) {
		watabou::input::KeyEvent::removeKeyListener(inventoryListener_);
		inventoryListener_ = nullptr;
	}
	if (INSTANCE == this) {
		INSTANCE = nullptr;
	}
}

void WndBag::destroy() {
	if (inventoryListener_) {
		watabou::input::KeyEvent::removeKeyListener(inventoryListener_);
		inventoryListener_ = nullptr;
	}
	WndTabbed::destroy();
}

void WndBag::hide() {
	WndTabbed::hide();
	if (INSTANCE == this) {
		INSTANCE = nullptr;
	}
}

void WndBag::onBackPressed() {
	// Java: if (selector != null) selector.onSelect( null );
	//       super.onBackPressed();
	spd::Ref<ItemSelector> selector = selector_;
	if (selector) selector->onSelect(nullptr);
	ui::Window::onBackPressed();
}

spd::Ref<watabou::noosa::Image> WndBag::icon(items::bags::Bag* bag) {
	if (bag && bag->isInstanceOf(
	               "com.shatteredpixel.shatteredpixeldungeon.items.bags."
	               "VelvetPouch")) {
		return ui::get(ui::Icons::SEED_POUCH);
	} else if (bag && bag->isInstanceOf(
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "bags.ScrollHolder")) {
		return ui::get(ui::Icons::SCROLL_HOLDER);
	} else if (bag && bag->isInstanceOf(
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "bags.MagicalHolster")) {
		return ui::get(ui::Icons::WAND_HOLSTER);
	} else if (bag && bag->isInstanceOf(
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "bags.PotionBandolier")) {
		return ui::get(ui::Icons::POTION_BANDOLIER);
	}
	return ui::get(ui::Icons::BACKPACK);
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
