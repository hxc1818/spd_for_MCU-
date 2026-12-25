// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.InventoryPane.
// See InventoryPane.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/InventoryPane.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/InventorySlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RightClickMenu.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUseItem.h"
#include "game/com/watabou/input/GameAction.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/PointerArea.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

// JVM binary names for Java's instanceof checks (no RTTI in the port).
constexpr const char* kBagClass =
    "com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag";
constexpr const char* kBackpackClass =
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$Backpack";

// Java: Actor.chars().contains( lastTarget ). chars() is a set of Actor refs,
// while lastTarget is a Char; compare the addresses as Actor*.
bool actorSetContains(const spd::HashSet<spd::Ref<actors::Actor>>& set,
                      actors::Char* target) {
	if (target == nullptr) return false;
	const actors::Actor* asActor = target;
	for (const spd::Ref<actors::Actor>& actor : set) {
		if (actor.get() == asActor) return true;
	}
	return false;
}

}  // namespace

// Java's anonymous PointerArea (:120-131).
class InventoryPane::Blocker : public watabou::noosa::PointerArea {
public:
	Blocker(InventoryPane* owner, float px, float py, float pw, float ph)
	    : PointerArea(px, py, pw, ph), owner_(owner) {}

protected:
	void onClick(const spd::Ref<watabou::input::PointerEvent>& event) override {
		if (event == nullptr || owner_ == nullptr) return;
		if (owner_->selector != nullptr && owner_->bg != nullptr &&
		    !owner_->bg->overlapsScreenPoint(
		        static_cast<int>(event->current.x),
		        static_cast<int>(event->current.y))) {
			// any window opened as a consequence is centered on the inventory
			scenes::GameScene::centerNextWndOnInvPane();
			owner_->selector->onSelect(nullptr);
			owner_->selector = nullptr;
			owner_->updateInventory();
		}
	}

private:
	InventoryPane* owner_;
};

// Java's anonymous Signal.Listener<KeyEvent> (:135-153).
class InventoryPane::KeyBlocker : public watabou::input::KeyEvent::Listener {
public:
	explicit KeyBlocker(InventoryPane* owner) : owner_(owner) {}

	bool onSignal(
	    const spd::Ref<watabou::input::KeyEvent>& keyEvent) override {
		if (keyEvent == nullptr || owner_ == nullptr) return false;
		const watabou::input::GameAction action =
		    watabou::input::KeyBindings::getActionForKey(*keyEvent);
		if (keyEvent->pressed && owner_->isSelecting() && owner_->visible &&
		    action != SPDAction::BAG_1() && action != SPDAction::BAG_2() &&
		    action != SPDAction::BAG_3() && action != SPDAction::BAG_4() &&
		    action != SPDAction::BAG_5()) {
			// any window opened as a consequence is centered on the inventory
			scenes::GameScene::centerNextWndOnInvPane();
			owner_->selector->onSelect(nullptr);
			owner_->selector = nullptr;
			owner_->updateInventory();
			return true;
		}
		return false;
	}

private:
	InventoryPane* owner_;
};

// Java: private class InventoryPaneSlot extends InventorySlot (:491-607)
class InventoryPane::InventoryPaneSlot : public InventorySlot {
public:
	// Java's inner class captures the outer InventoryPane implicitly; the
	// port passes it explicitly.
	InventoryPaneSlot(InventoryPane* owner, spd::Ref<items::Item> item)
	    : InventorySlot(std::move(item)), owner_(owner) {}

	// Java's outer class reads the protected `sprite` field directly
	// (InventoryPane.useTargeting). C++ has no outer-to-inner private access,
	// so the field is exposed through this accessor.
	spd::Ref<sprites::ItemSprite> spriteRef() const { return sprite; }

protected:
	// Java: @Override protected void onClick() (:497-531)
	void onClick() override {
		if (!lastBag || !item_) {
			owner_->updateInventory();
			return;
		}
		if (static_cast<items::Item*>(lastBag.get()) != item_.get() &&
		    !lastBag->contains(item_.get()) &&
		    !(Dungeon::hero != nullptr &&
		      item_->isEquipped(Dungeon::hero.get()))) {
			owner_->updateInventory();
			return;
		}

		if (targeting) {
			if (targetingSlot == this) {
				const int cell = QuickSlotButton::autoAim(lastTarget, item_);
				if (cell != -1) {
					scenes::GameScene::handleCell(cell);
				} else if (lastTarget != nullptr) {
					// couldn't auto-aim, just target the position and hope
					// for the best.
					scenes::GameScene::handleCell(lastTarget->pos);
				}
				return;
			} else {
				cancelTargeting();
			}
		}

		// any window opened as a consequence is centered on the inventory
		scenes::GameScene::centerNextWndOnInvPane();
		if (owner_->selector != nullptr) {
			spd::Ref<ItemSelector> activating = owner_->selector;
			owner_->selector = nullptr;
			activating->onSelect(item_);
			owner_->updateInventory();
		} else {
			targetingSlot = this;
			// Java: GameScene.show(new WndUseItem(null, item)).
			scenes::GameScene::show(
			    spd::makeRef<windows::WndUseItem>(nullptr, item_));
		}
	}

	// Java: @Override protected boolean onLongClick() (:533-545)
	bool onLongClick() override {
		if (owner_->selector == nullptr && item_ &&
		    !item_->defaultAction().empty()) {
			// Java: QuickSlotButton.set(item).
			QuickSlotButton::set(item_);
			return true;
		} else if (owner_->selector != nullptr) {
			scenes::GameScene::centerNextWndOnInvPane();
			// Java: GameScene.show(new WndInfoItem(item)).
			scenes::GameScene::show(
			    spd::makeRef<windows::WndInfoItem>(item_));
			return true;
		}
		return false;
	}

	// Java: @Override protected void onMiddleClick() (:547-575)
	void onMiddleClick() override {
		if (!lastBag || !item_) {
			owner_->updateInventory();
			return;
		}
		if (static_cast<items::Item*>(lastBag.get()) != item_.get() &&
		    !lastBag->contains(item_.get()) &&
		    !(Dungeon::hero != nullptr &&
		      item_->isEquipped(Dungeon::hero.get()))) {
			owner_->updateInventory();
			return;
		}

		if (Dungeon::hero == nullptr || !Dungeon::hero->isAlive() ||
		    !Dungeon::hero->ready_) {
			return;
		}

		if (targeting) {
			if (targetingSlot == this) {
				onClick();
			}
			return;
		}

		if (owner_->selector == nullptr && !item_->defaultAction().empty()) {
			scenes::GameScene::centerNextWndOnInvPane();
			item_->execute(Dungeon::hero.get());
			if (item_ != nullptr && item_->usesTargeting) {
				targetingSlot = this;
				InventoryPane::useTargeting();
			}
		} else {
			onClick();
		}
	}

	// Java: @Override protected void onRightClick() (:577-606)
	void onRightClick() override {
		if (!lastBag || !item_) {
			owner_->updateInventory();
			return;
		}
		if (static_cast<items::Item*>(lastBag.get()) != item_.get() &&
		    !lastBag->contains(item_.get()) &&
		    !(Dungeon::hero != nullptr &&
		      item_->isEquipped(Dungeon::hero.get()))) {
			owner_->updateInventory();
			return;
		}

		if (Dungeon::hero == nullptr || !Dungeon::hero->isAlive() ||
		    !Dungeon::hero->ready_) {
			return;
		}

		if (targeting) {
			// do nothing
			return;
		}

		if (owner_->selector == nullptr) {
			targetingSlot = this;
			auto r = spd::makeRef<RightClickMenu>(item_);
			if (parent != nullptr) {
				parent->addToFront(r);
			}
			watabou::noosa::Camera* cam = owner_->camera();
			if (cam != nullptr) {
				r->camera_ = cam;
				watabou::utils::PointF mousePos =
				    watabou::input::PointerEvent::currentHoverPos();
				const watabou::utils::PointF cameraPos =
				    cam->screenToCamera(
				        static_cast<int>(mousePos.x),
				        static_cast<int>(mousePos.y));
				mousePos.set(cameraPos);
				r->setPos(mousePos.x - 3, mousePos.y - 3);
				r->setChildWindowOffset(watabou::utils::Point(
				    static_cast<int>(owner_->centerX()) - cam->width / 2,
				    static_cast<int>(owner_->centerY()) - cam->height / 2));
			}
		} else {
			// do nothing
		}
	}

private:
	InventoryPane* owner_;
};

// Java: private class BagButton extends IconButton (:609-712)
class InventoryPane::BagButton : public IconButton {
public:
	// Java: private static final int ACTIVE = 0x9953564D;
	//         INACTIVE = 0x9942443D; (:611-612)
	static constexpr int ACTIVE = static_cast<int>(0x9953564Du);
	static constexpr int INACTIVE = static_cast<int>(0x9942443Du);

	// Java's field `bag` is `bag_`: the class also has the method bag(Bag).
	BagButton(InventoryPane* owner, spd::Ref<items::bags::Bag> bag, int index)
	    : bag_(std::move(bag)), index(index), owner_(owner) {}

	// Java: public void bag( Bag bag ) (:627-639)
	void bag(spd::Ref<items::bags::Bag> bag) {
		bag_ = std::move(bag);
		icon(owner_->bagIcon(bag_));
		visible = active = bag_ != nullptr;

		if (lastBag == bag_) {
			bgTop->setTexture(watabou::noosa::Texture::solid(
			    static_cast<uint32_t>(ACTIVE)));
			bgBottom->setTexture(watabou::noosa::Texture::solid(
			    static_cast<uint32_t>(ACTIVE)));
		} else {
			bgTop->setTexture(watabou::noosa::Texture::solid(
			    static_cast<uint32_t>(INACTIVE)));
			bgBottom->setTexture(watabou::noosa::Texture::solid(
			    static_cast<uint32_t>(INACTIVE)));
		}
	}

	// Java: public void alpha( float value ) (:665-669)
	void alpha(float value) {
		if (bgTop) bgTop->alpha(value);
		if (bgBottom) bgBottom->alpha(value);
		if (icon_) icon_->alpha(value);
	}

	// Java: @Override public GameAction keyAction() (:684-697)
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

	// Java: @Override public GameAction secondaryTooltipAction() (:699-702).
	// Button has no such hook in the C++ port yet, so this is a plain method.
	watabou::input::GameAction secondaryTooltipAction() {
		return SPDAction::INVENTORY_SELECTOR();
	}

protected:
	// Java: @Override protected void createChildren() (:641-650)
	void createChildren() override {
		IconButton::createChildren();

		bgTop = spd::makeRef<watabou::noosa::ColorBlock>(1, 1, ACTIVE);
		add(bgTop);

		bgBottom = spd::makeRef<watabou::noosa::ColorBlock>(1, 1, ACTIVE);
		add(bgBottom);

		// Java's constructor body (:620-625): super(bagIcon(bag)) runs before
		// the fields are assigned in C++, so the icon is applied here, after
		// the background blocks (Java's child order is hotArea, bgTop,
		// bgBottom, icon).
		if (bag_) icon(owner_->bagIcon(bag_));
		visible = active = bag_ != nullptr;
	}

	// Java: @Override protected void layout() (:652-663)
	void layout() override {
		IconButton::layout();

		bgTop->size(width_ - 2, 1);
		bgTop->y = y_;
		bgTop->x = x_ + 1;

		bgBottom->size(width_, height_ - 1);
		bgBottom->y = y_ + 1;
		bgBottom->x = x_;
	}

	// Java: @Override protected void onClick() (:671-681)
	void onClick() override {
		IconButton::onClick();
		scenes::GameScene::cancel();
		if (parent != nullptr && !parent->visible) {
			// show the inventory if it is hidden
			scenes::GameScene::toggleInvPane();
		}
		lastBag = bag_;
		refresh();
	}

	// Java: @Override protected String hoverText() (:704-711)
	std::string hoverText() {
		if (bag_ != nullptr) {
			return messages::Messages::titleCase(bag_->name()).str();
		}
		return std::string();
	}

private:
	// Java: private ColorBlock bgTop; private ColorBlock bgBottom; (:614-615)
	spd::Ref<watabou::noosa::ColorBlock> bgTop;
	spd::Ref<watabou::noosa::ColorBlock> bgBottom;

	// Java: private Bag bag; (:617) -- renamed bag_, see the NAME NOTE.
	spd::Ref<items::bags::Bag> bag_;
	// Java: private int index; (:618)
	int index = 0;

	InventoryPane* owner_;
};

// ------------------------------------------------------------------ statics
InventoryPane* InventoryPane::instance = nullptr;
spd::Ref<watabou::noosa::Image> InventoryPane::crossB;
spd::Ref<watabou::noosa::Image> InventoryPane::crossM;
bool InventoryPane::targeting = false;
InventorySlot* InventoryPane::targetingSlot = nullptr;

// Java: public InventoryPane() (:102-105)
InventoryPane::InventoryPane() {
	instance = this;
}

spd::Ref<InventoryPane> InventoryPane::create() {
	auto pane = spd::makeRef<InventoryPane>();
	pane->init();
	return pane;
}

InventoryPane::~InventoryPane() {
	if (keyBlocker) {
		watabou::input::KeyEvent::removeKeyListener(keyBlocker);
		keyBlocker = nullptr;
	}
	if (instance == this) instance = nullptr;
}

// Java: @Override public synchronized void destroy() (:107-112)
void InventoryPane::destroy() {
	if (keyBlocker) {
		watabou::input::KeyEvent::removeKeyListener(keyBlocker);
		keyBlocker = nullptr;
	}
	watabou::noosa::ui::Component::destroy();
	if (instance == this) instance = nullptr;
	targetingSlot = nullptr;
}

// Java: @Override protected void createChildren() (:114-204)
void InventoryPane::createChildren() {
	watabou::noosa::ui::Component::createChildren();
	if (inventoryInitialized_) return;
	inventoryInitialized_ = true;

	bg = Chrome::get(Chrome::Type::TOAST_TR_HEAVY);
	add(bg);

	const float uiWidth =
	    scenes::PixelScene::uiCamera
	        ? static_cast<float>(scenes::PixelScene::uiCamera->width)
	        : 0.0f;
	const float uiHeight =
	    scenes::PixelScene::uiCamera
	        ? static_cast<float>(scenes::PixelScene::uiCamera->height)
	        : 0.0f;
	blocker = spd::makeRef<Blocker>(this, 0.0f, 0.0f, uiWidth, uiHeight);
	blocker->target = bg.get();  // targets bg when there is no selector
	add(blocker);

	keyBlocker = spd::makeRef<KeyBlocker>(this);

	equipped.clear();
	for (int i = 0; i < 5; i++) {
		auto btn = spd::makeRef<InventoryPaneSlot>(this, nullptr);
		btn->init();
		equipped.push_back(btn);
		add(btn);
	}

	gold = ui::get(Icons::COIN_SML);
	add(gold);
	goldTxt = spd::makeRef<watabou::noosa::BitmapText>();
	goldTxt->hardlight(Window::TITLE_COLOR);
	add(goldTxt);

	energy = ui::get(Icons::ENERGY_SML);
	add(energy);
	energyTxt = spd::makeRef<watabou::noosa::BitmapText>();
	energyTxt->hardlight(0x44CCFF);
	add(energyTxt);

	promptTxt = spd::makeRef<RenderedTextBlock>(6);
	promptTxt->hardlight(Window::TITLE_COLOR);
	add(promptTxt);

	bagItems.clear();
	for (int i = 0; i < 20; i++) {
		auto btn = spd::makeRef<InventoryPaneSlot>(this, nullptr);
		btn->init();
		bagItems.push_back(btn);
		add(btn);
	}

	bags.clear();
	for (int i = 0; i < 5; i++) {
		auto btn = spd::makeRef<BagButton>(this, nullptr, i + 1);
		btn->init();
		bags.push_back(btn);
		add(btn);
	}

	crossB = ui::get(Icons::TARGET);
	crossB->visible = false;
	add(crossB);

	crossM = spd::makeRef<watabou::noosa::Image>();
	crossM->copy(*crossB);

	lastEnabled = true;
	updateInventory();

	width_ = WIDTH;
	height_ = HEIGHT;
}

// Java: @Override protected void layout() (:206-259)
void InventoryPane::layout() {
	width_ = WIDTH;
	height_ = HEIGHT;

	bg->x = x_;
	bg->y = y_;
	bg->size(width_, height_);

	float left = x_ + 4;
	for (const spd::Ref<InventorySlot>& i : equipped) {
		i->setRect(left, y_ + 4, SLOT_WIDTH, SLOT_HEIGHT);
		left = i->right() + 1;
	}

	promptTxt->maxWidth(static_cast<int>(width_ - (left - x_) -
	                                    bg->marginRight()));
	if (promptTxt->height() > 10) {
		promptTxt->setPos(left, y_ + 2 + (12 - promptTxt->height()) / 2);
	} else {
		promptTxt->setPos(left, y_ + 4 + (10 - promptTxt->height()) / 2);
	}

	goldTxt->x = left;
	goldTxt->y = y_ + 5.5f;
	scenes::PixelScene::align(goldTxt.get());

	gold->x = goldTxt->x + goldTxt->width + 1;
	gold->y = goldTxt->y;

	energyTxt->x = gold->x + gold->width + 2;
	energyTxt->y = y_ + 5.5f;
	scenes::PixelScene::align(energyTxt.get());

	energy->x = energyTxt->x + energyTxt->width + 1;
	energy->y = energyTxt->y;

	for (const spd::Ref<BagButton>& b : bags) {
		b->setRect(left, y_ + 14, SLOT_WIDTH, 14);
		left = b->right() + 1;
	}

	left = x_ + 4;
	float top = y_ + 4 + SLOT_HEIGHT + 1;
	for (const spd::Ref<InventorySlot>& b : bagItems) {
		b->setRect(left, top, SLOT_WIDTH, SLOT_HEIGHT);
		left = b->right() + 1;
		if (left - x_ > width_ - 17) {
			left = x_ + 4;
			top += SLOT_HEIGHT + 1;
		}
	}

	watabou::noosa::ui::Component::layout();
}

// Java: public void alpha( float value ) (:261-279)
void InventoryPane::alpha(float value) {
	bg->alpha(value);

	for (const spd::Ref<InventorySlot>& slot : equipped) {
		slot->alpha(value);
	}
	for (const spd::Ref<InventorySlot>& slot : bagItems) {
		slot->alpha(value);
	}

	gold->alpha(value);
	goldTxt->alpha(value);
	energy->alpha(value);
	energyTxt->alpha(value);

	for (const spd::Ref<BagButton>& bag : bags) {
		bag->alpha(value);
	}
}

// Java: public static void refresh() (:281-283)
void InventoryPane::refresh() {
	if (instance != nullptr) instance->updateInventory();
}

// Java: public void updateInventory() (:285-381)
void InventoryPane::updateInventory() {
	if (selector == nullptr) {
		if (blocker && bg) blocker->target = bg.get();
		if (keyBlocker) {
			watabou::input::KeyEvent::removeKeyListener(keyBlocker);
		}
	} else {
		if (blocker) blocker->target = blocker.get();
		if (keyBlocker) {
			watabou::input::KeyEvent::addKeyListener(keyBlocker);
		}
	}

	if (Dungeon::hero == nullptr) {
		// Java NPEs without a hero; outside a run there is nothing to show.
		return;
	}

	actors::hero::Belongings& stuff = Dungeon::hero->belongings;

	// Java: stuff.getBags(). The raw borrows become aliasing Refs onto the
	// hero (the same strong reference Java's static lastBag holds).
	std::vector<spd::Ref<items::bags::Bag>> inventBags;
	for (items::bags::Bag* bag : stuff.getBags()) {
		if (bag != nullptr) {
			inventBags.push_back(spd::Ref<items::bags::Bag>(Dungeon::hero,
			                                                bag));
		}
	}

	if (lastBag == nullptr ||
	    std::find(inventBags.begin(), inventBags.end(), lastBag) ==
	        inventBags.end()) {
		lastBag = inventBags.empty() ? nullptr : inventBags[0];
	}

	// Java: equipped.get(i).item(stuff.x == null
	//     ? new WndBag.Placeholder(ItemSpriteSheet.Y_HOLDER) : stuff.x).
	auto orPlaceholder =
	    [](spd::Ref<items::Item> item,
	       int image) -> spd::Ref<items::Item> {
		return item ? item : spd::makeRef<windows::WndBag::Placeholder>(image);
	};
	equipped[0]->item(orPlaceholder(
	    stuff.weapon_, sprites::ItemSpriteSheet::WEAPON_HOLDER));
	equipped[1]->item(
	    orPlaceholder(stuff.armor_, sprites::ItemSpriteSheet::ARMOR_HOLDER));
	equipped[2]->item(orPlaceholder(stuff.artifact_,
	                                sprites::ItemSpriteSheet::ARTIFACT_HOLDER));
	equipped[3]->item(
	    orPlaceholder(stuff.misc_, sprites::ItemSpriteSheet::SOMETHING));
	equipped[4]->item(
	    orPlaceholder(stuff.ring_, sprites::ItemSpriteSheet::RING_HOLDER));

	spd::ArrayList<spd::Ref<items::Item>> items = lastBag->items;

	if (lastBag.get() == &stuff.backpack && stuff.secondWep_ != nullptr) {
		items.add(0, stuff.secondWep_);
	}

	int j = 0;
	for (int i = 0; i < 20; i++) {
		if (i == 0 && lastBag.get() != &stuff.backpack) {
			bagItems[i]->item(lastBag);
			continue;
		}
		if (items.size() > j) {
			if (items.get(j)->isInstanceOf(kBagClass)) {
				j++;
				i--;
				continue;
			}
			bagItems[i]->item(items.get(j));
			j++;
		} else {
			bagItems[i]->item(nullptr);
		}
	}

	if (selector == nullptr) {
		promptTxt->visible = false;

		goldTxt->text(std::to_string(Dungeon::gold));
		goldTxt->measure();
		goldTxt->visible = gold->visible = true;

		energyTxt->text(std::to_string(Dungeon::energy));
		energyTxt->measure();
		energyTxt->visible = energy->visible = Dungeon::energy > 0;
	} else {
		promptTxt->text(selector->textPrompt());
		promptTxt->visible = true;

		goldTxt->visible = gold->visible = false;
		energyTxt->visible = energy->visible = false;
	}

	for (int i = 0; i < static_cast<int>(bags.size()); i++) {
		if (static_cast<int>(inventBags.size()) > i) {
			bags[i]->bag(inventBags[i]);
		} else {
			bags[i]->bag(nullptr);
		}
	}

	const bool lostInvent = stuff.lostInventory();
	// Java: !(b.item() instanceof WndBag.Placeholder).
	const char* const kPlaceholder =
	    "com.shatteredpixel.shatteredpixeldungeon.windows.WndBag$Placeholder";
	for (const spd::Ref<InventorySlot>& b : equipped) {
		b->enable(lastEnabled && b->item() != nullptr &&
		          !b->item()->isInstanceOf(kPlaceholder) &&
		          (selector == nullptr || selector->itemSelectable(b->item())) &&
		          (!lostInvent || b->item()->keptThroughLostInventory()));
	}
	for (const spd::Ref<InventorySlot>& b : bagItems) {
		b->enable(lastEnabled && b->item() != nullptr &&
		          (selector == nullptr || selector->itemSelectable(b->item())) &&
		          (!lostInvent || b->item()->keptThroughLostInventory()));
	}
	for (const spd::Ref<BagButton>& b : bags) {
		b->enable(lastEnabled);
	}

	goldTxt->alpha(lastEnabled ? 1.0f : 0.3f);
	gold->alpha(lastEnabled ? 1.0f : 0.3f);
	energyTxt->alpha(lastEnabled ? 1.0f : 0.3f);
	energy->alpha(lastEnabled ? 1.0f : 0.3f);

	layout();
}

// Java: public void setSelector(WndBag.ItemSelector selector) (:383-394)
void InventoryPane::setSelector(spd::Ref<ItemSelector> selector) {
	this->selector = std::move(selector);
	if (this->selector == nullptr) {
		// Java NPEs on selector.preferredBag(); the port treats null as
		// "no selector".
		updateInventory();
		return;
	}

	if (Dungeon::hero == nullptr) {
		updateInventory();
		return;
	}

	const spd::Class* preferred = this->selector->preferredBag();
	const spd::Class* backpackClass = spd::findClass(kBackpackClass);
	if (backpackClass != nullptr && preferred == backpackClass) {
		lastBag = spd::Ref<items::bags::Bag>(Dungeon::hero,
		                                    &Dungeon::hero->belongings.backpack);
	} else if (preferred != nullptr) {
		spd::Ref<items::Item> preferredBag =
		    Dungeon::hero->belongings.getItem(preferred->name);
		if (preferredBag != nullptr) {
			// preferredBag() is a Bag class by contract; no RTTI to re-check.
			lastBag = std::static_pointer_cast<items::bags::Bag>(preferredBag);
		}
		// if a specific preferred bag isn't present, then the relevant items
		// will be in backpack
		else {
			lastBag = spd::Ref<items::bags::Bag>(
			    Dungeon::hero, &Dungeon::hero->belongings.backpack);
		}
	}
	updateInventory();
}

// Java: public WndBag.ItemSelector getSelector() (:396-398)
spd::Ref<InventoryPane::ItemSelector> InventoryPane::getSelector() {
	return selector;
}

// Java: public boolean isSelecting() (:400-402)
bool InventoryPane::isSelecting() {
	return selector != nullptr;
}

// Java: public static void clearTargetingSlot() (:404-406)
void InventoryPane::clearTargetingSlot() {
	targetingSlot = nullptr;
}

// Java: public static void useTargeting() (:408-435)
void InventoryPane::useTargeting() {
	if (instance != nullptr && instance->visible && lastTarget != nullptr &&
	    targetingSlot != nullptr &&
	    actorSetContains(actors::Actor::chars(), lastTarget) &&
	    lastTarget->isAlive() &&
	    lastTarget->alignment != actors::Char::Alignment::ALLY &&
	    Dungeon::level != nullptr &&
	    lastTarget->pos >= 0 &&
	    lastTarget->pos < static_cast<int>(Dungeon::level->heroFOV.size()) &&
	    Dungeon::level->heroFOV[lastTarget->pos]) {
		targeting = true;
		actors::sprites::CharSprite* sprite = lastTarget->sprite;

		if (sprite != nullptr && sprite->parent != nullptr) {
			sprite->parent->addToFront(crossM);
			watabou::utils::PointF p = sprite->center(*crossM);
			crossM->point(p);
		}

		// Java's static field is typed InventorySlot but always holds an
		// InventoryPaneSlot (no RTTI in the port).
		auto* slot = static_cast<InventoryPaneSlot*>(targetingSlot);
		if (slot->spriteRef() != nullptr) {
			watabou::utils::PointF p = slot->spriteRef()->center(*crossB);
			crossB->point(p);
			crossB->visible = true;
		}
	} else {
		lastTarget = nullptr;
		targeting = false;
	}
}

// Java: public static void cancelTargeting() (:437-443)
void InventoryPane::cancelTargeting() {
	if (targeting) {
		crossB->visible = false;
		crossM->remove();
		targeting = false;
	}
}

// Java: @Override public synchronized void update() (:445-475)
void InventoryPane::update() {
	watabou::noosa::ui::Component::update();

	if (Dungeon::hero == nullptr) {
		// Java NPEs without a hero.
		return;
	}

	if (lastEnabled != (Dungeon::hero->ready_ || !Dungeon::hero->isAlive())) {
		lastEnabled = (Dungeon::hero->ready_ || !Dungeon::hero->isAlive());

		const bool lostInvent = Dungeon::hero->belongings.lostInventory();
		for (const spd::Ref<InventorySlot>& b : equipped) {
			b->enable(lastEnabled && b->item() != nullptr &&
			          (selector == nullptr ||
			           selector->itemSelectable(b->item())) &&
			          (!lostInvent || b->item()->keptThroughLostInventory()));
		}
		for (const spd::Ref<InventorySlot>& b : bagItems) {
			b->enable(lastEnabled && b->item() != nullptr &&
			          (selector == nullptr ||
			           selector->itemSelectable(b->item())) &&
			          (!lostInvent || b->item()->keptThroughLostInventory()));
		}
		for (const spd::Ref<BagButton>& b : bags) {
			b->enable(lastEnabled);
		}

		goldTxt->alpha(lastEnabled ? 1.0f : 0.3f);
		gold->alpha(lastEnabled ? 1.0f : 0.3f);
		energyTxt->alpha(lastEnabled ? 1.0f : 0.3f);
		energy->alpha(lastEnabled ? 1.0f : 0.3f);
	}
}

// Java: private Image bagIcon( Bag bag ) (:477-489)
spd::Ref<watabou::noosa::Image> InventoryPane::bagIcon(
    spd::Ref<items::bags::Bag> bag) {
	// Java's `instanceof` on the concrete bag classes goes through the JVM
	// class name; the bag classes are ported, and the name check is the
	// no-RTTI form of the same test.
	if (bag != nullptr && bag->isInstanceOf(
	                          "com.shatteredpixel.shatteredpixeldungeon."
	                          "items.bags.VelvetPouch")) {
		return ui::get(Icons::SEED_POUCH);
	} else if (bag != nullptr && bag->isInstanceOf(
	                                 "com.shatteredpixel.shatteredpixeldungeon."
	                                 "items.bags.ScrollHolder")) {
		return ui::get(Icons::SCROLL_HOLDER);
	} else if (bag != nullptr && bag->isInstanceOf(
	                                 "com.shatteredpixel.shatteredpixeldungeon."
	                                 "items.bags.MagicalHolster")) {
		return ui::get(Icons::WAND_HOLSTER);
	} else if (bag != nullptr && bag->isInstanceOf(
	                                 "com.shatteredpixel.shatteredpixeldungeon."
	                                 "items.bags.PotionBandolier")) {
		return ui::get(Icons::POTION_BANDOLIER);
	}
	return ui::get(Icons::BACKPACK);
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
