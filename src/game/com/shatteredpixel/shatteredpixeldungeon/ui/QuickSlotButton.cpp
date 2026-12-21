// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.QuickSlotButton.
// See QuickSlotButton.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"

#include <cstdint>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Waterskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/InventoryPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TargetHealthIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Toolbar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

// JVM binary names for the `instanceof` checks (no RTTI in the port).
constexpr const char* kWaterskin =
    "com.shatteredpixel.shatteredpixeldungeon.items.Waterskin";

// Java: Messages.get(WndKeyBindings.class, ...). WndKeyBindings is ported;
// this TU only needs its message class, so it is spelled here instead of
// pulling the window header in.
const messages::MessageClass* wndKeyBindingsClass() {
	static const messages::MessageClass cls = {
	    "com.shatteredpixel.shatteredpixeldungeon.windows.WndKeyBindings",
	    nullptr};
	return &cls;
}

// Java: Messages.get(QuickSlotButton.class, "select_item") (:245).
const messages::MessageClass* quickSlotButtonClass() {
	static const messages::MessageClass cls = {
	    "com.shatteredpixel.shatteredpixeldungeon.ui.QuickSlotButton",
	    nullptr};
	return &cls;
}

// Java: private WndBag.ItemSelector itemSelector = new WndBag.ItemSelector()
// (:241-259). Java keeps one instance per button; the port builds it on
// demand with the same captured slot number.
class QuickSlotAssignSelector : public windows::WndBag::ItemSelector {
public:
	explicit QuickSlotAssignSelector(int slotNum) : slotNum_(slotNum) {}

	std::string textPrompt() override {
		return messages::Messages::get(quickSlotButtonClass(), "select_item")
		    .str();
	}

	bool itemSelectable(spd::Ref<items::Item> item) override {
		return item != nullptr && !item->defaultAction().empty();
	}

	void onSelect(spd::Ref<items::Item> item) override {
		if (item != nullptr) {
			QuickSlotButton::set(slotNum_, item);
		}
	}

private:
	int slotNum_;
};

}  // namespace

// Java's anonymous ItemSlot in createChildren().
class QuickSlotButton::Slot : public ItemSlot {
public:
	explicit Slot(QuickSlotButton* owner) : owner_(owner) {}

	// Port-only: ItemSlot keeps `item` protected (Java had it public).
	spd::Ref<items::Item> currentItem() const { return item_; }
	// Port-only: same for `sprite`, needed by QuickSlotButton::useTargeting().
	spd::Ref<sprites::ItemSprite> spriteRef() const { return sprite; }

protected:
	void onClick() override {
		if (owner_ == nullptr) return;
		if (Dungeon::hero == nullptr || !Dungeon::hero->isAlive() ||
		    !Dungeon::hero->ready_) {
			return;
		}

		if (owner_->targetingSlot == owner_->slotNum &&
		    owner_->lastTarget != nullptr) {
			const int cell = QuickSlotButton::autoAim(
			    owner_->lastTarget,
			    QuickSlotButton::select(owner_->slotNum));

			if (cell != -1) {
				scenes::GameScene::handleCell(cell);
			} else {
				// Couldn't auto-aim, just target the position and hope for
				// the best.
				scenes::GameScene::handleCell(owner_->lastTarget->pos);
			}
		} else {
			spd::Ref<items::Item> item =
			    QuickSlotButton::select(owner_->slotNum);
			if (item != nullptr &&
			    Dungeon::hero->belongings.contains(item.get()) &&
			    !scenes::GameScene::cancel()) {
				scenes::GameScene::centerNextWndOnInvPane();
				item->execute(Dungeon::hero.get());
				if (item->usesTargeting) {
					owner_->useTargeting();
				}
			}
		}
	}

	void onRightClick() override {
		if (owner_) owner_->onLongClick();
	}

	void onMiddleClick() override { onClick(); }

	watabou::input::GameAction keyAction() override {
		return owner_ ? owner_->keyAction() : ItemSlot::keyAction();
	}

	// Java overrides Button.secondaryTooltipAction().
	watabou::input::GameAction secondaryTooltipAction() override {
		return owner_ ? owner_->secondaryTooltipAction()
		              : watabou::input::GameAction::none();
	}

	bool onLongClick() override {
		return owner_ ? owner_->onLongClick() : false;
	}

	void onPointerDown() override {
		if (sprite) sprite->lightness(0.7f);
	}

	void onPointerUp() override {
		if (sprite) sprite->resetColor();
	}

	std::string hoverText() override {
		if (owner_ == nullptr) return std::string();
		if (item_ == nullptr) {
			// The ported WndKeyBindings is the message source; this TU
			// spells its class locally (see wndKeyBindingsClass()).
			return messages::Messages::titleCase(
			           messages::Messages::get(
			               wndKeyBindingsClass(),
			               "quickslot_" + std::to_string(owner_->slotNum + 1)))
			    .str();
		}
		return ItemSlot::hoverText();
	}

private:
	QuickSlotButton* owner_;
};

// Java: private static QuickSlotButton[] instance =
//             new QuickSlotButton[QuickSlot.SIZE];
std::array<QuickSlotButton*, QuickSlot::SIZE> QuickSlotButton::instance{};

// Java: public QuickSlotButton( int slotNum ) (:57-63)
QuickSlotButton::QuickSlotButton(int slotNumArg) : slotNum(slotNumArg) {
	if (slotNum < 0 || slotNum >= QuickSlot::SIZE) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "QuickSlotButton slot %d (size %d)", slotNum,
		                        static_cast<int>(QuickSlot::SIZE));
	}
	// Java's super() ran createChildren(); init() is the C++ stand-in, then
	// the constructor tail runs in Java's order.
	init();

	item(select(slotNum));

	instance[static_cast<size_t>(slotNum)] = this;
}

// Java: @Override public void destroy() (:65-70)
void QuickSlotButton::destroy() {
	Button::destroy();
	reset();
}

// Java: public static void reset() (:72-77)
void QuickSlotButton::reset() {
	// Java: instance = new QuickSlotButton[QuickSlot.SIZE];
	instance.fill(nullptr);

	lastTarget = nullptr;
	targetingSlot = -1;
}

// Java: @Override protected void createChildren() (:79-159)
void QuickSlotButton::createChildren() {
	Button::createChildren();
	if (quickSlotInitialized_) return;
	quickSlotInitialized_ = true;

	slot = spd::makeRef<Slot>(this);
	slot->init();
	slot->showExtraInfo(false);
	add(slot);

	crossB = ui::get(Icons::TARGET);
	crossB->visible = false;
	add(crossB);

	crossM = spd::makeRef<watabou::noosa::Image>();
	crossM->copy(*crossB);
}

// Java: @Override protected void layout() (:161-170)
void QuickSlotButton::layout() {
	Button::layout();

	if (slot) slot->fill(*this);

	if (crossB) {
		crossB->x = x_ + (width_ - crossB->width) / 2.0f;
		crossB->y = y_ + (height_ - crossB->height) / 2.0f;
		scenes::PixelScene::align(crossB.get());
	}
}

// Java: public void alpha( float value ) (:172-174)
void QuickSlotButton::alpha(float value) {
	if (slot) slot->alpha(value);
}

// Java: @Override public void update() (:176-182)
void QuickSlotButton::update() {
	Button::update();

	if (targetingSlot != -1 && lastTarget != nullptr &&
	    lastTarget->sprite != nullptr && crossM) {
		watabou::utils::PointF p = lastTarget->sprite->center(*crossM);
		crossM->point(p);
	}
}

// Java: @Override public GameAction keyAction() (:184-202)
watabou::input::GameAction QuickSlotButton::keyAction() {
	switch (slotNum) {
	case 0: return SPDAction::QUICKSLOT_1();
	case 1: return SPDAction::QUICKSLOT_2();
	case 2: return SPDAction::QUICKSLOT_3();
	case 3: return SPDAction::QUICKSLOT_4();
	case 4: return SPDAction::QUICKSLOT_5();
	case 5: return SPDAction::QUICKSLOT_6();
	default: return Button::keyAction();
	}
}

// Java: @Override public GameAction secondaryTooltipAction() (:204-207)
watabou::input::GameAction QuickSlotButton::secondaryTooltipAction() {
	return SPDAction::QUICKSLOT_SELECTOR();
}

// Java: @Override protected String hoverText() (:209-216)
std::string QuickSlotButton::hoverText() {
	if (slot == nullptr) return std::string();
	if (static_cast<Slot*>(slot.get())->currentItem() == nullptr) {
		return messages::Messages::titleCase(
		           messages::Messages::get(
		               wndKeyBindingsClass(),
		               "quickslot_" + std::to_string(slotNum + 1)))
		    .str();
	}
	// Java: super.hoverText(). Button's base body returns null in Java; the
	// port returns an empty string, its null.
	return std::string();
}

// Java: @Override protected void onClick() (:218-223)
void QuickSlotButton::onClick() {
	if (Dungeon::hero != nullptr && Dungeon::hero->ready_ &&
	    !scenes::GameScene::cancel()) {
		scenes::GameScene::selectItem(
		    spd::makeRef<QuickSlotAssignSelector>(slotNum));
	}
}

// Java: @Override protected void onRightClick() (:225-228)
void QuickSlotButton::onRightClick() {
	onClick();
}

// Java: @Override protected void onMiddleClick() (:230-233)
void QuickSlotButton::onMiddleClick() {
	onClick();
}

// Java: @Override protected boolean onLongClick() (:235-239)
bool QuickSlotButton::onLongClick() {
	onClick();
	return true;
}

// Java: public static void set( Item item ) (:263-271)
void QuickSlotButton::set(spd::Ref<items::Item> item) {
	for (int i = 0; i < lastVisible; i++) {
		spd::Ref<items::Item> current = select(i);
		if (current == nullptr || current == item) {
			set(i, item);
			return;
		}
	}
	set(0, item);
}

// Java: public static void set( int slotNum, Item item ) (:273-285)
void QuickSlotButton::set(int slotNumArg, spd::Ref<items::Item> item) {
	Dungeon::quickslot.setSlot(slotNumArg, item);
	items::Item::updateQuickslot();

	// Remember if the player adds the waterskin as one of their first
	// actions.
	if (Statistics::duration + actors::Actor::now() <= 10.0f) {
		bool containsWaterskin = false;
		for (int i = 0; i < static_cast<int>(instance.size()); i++) {
			spd::Ref<items::Item> slotted = select(i);
			if (slotted != nullptr && slotted->isInstanceOf(kWaterskin)) {
				containsWaterskin = true;
			}
		}
		if (containsWaterskin) SPDSettings::quickslotWaterskin(true);
	}
}

// Java: private static Item select( int slotNum ) (:287-289)
spd::Ref<items::Item> QuickSlotButton::select(int slotNumArg) {
	return Dungeon::quickslot.getItem(slotNumArg);
}

// Java: public void item( Item item ) (:291-294)
void QuickSlotButton::item(spd::Ref<items::Item> itemArg) {
	if (slot) slot->item(std::move(itemArg));
	enableSlot();
}

// Java: public void enable( boolean value ) (:296-303)
void QuickSlotButton::enable(bool value) {
	active = value;
	if (value) {
		enableSlot();
	} else {
		if (slot) slot->enable(false);
	}
}

// Java: private void enableSlot() (:305-308)
void QuickSlotButton::enableSlot() {
	if (slot == nullptr) return;

	if (Dungeon::hero == nullptr) {
		// Java would NPE on the hero; outside a run nothing is enabled.
		slot->enable(false);
		return;
	}

	spd::Ref<items::Item> item = Dungeon::quickslot.getItem(slotNum);
	slot->enable(Dungeon::quickslot.isNonePlaceholder(slotNum) &&
	             (!Dungeon::hero->belongings.lostInventory() ||
	              (item != nullptr && item->keptThroughLostInventory())));
}

// Java: public void slotMargins( int left, int top, int right, int bottom )
// (:310-312)
void QuickSlotButton::slotMargins(int left, int top, int right, int bottom) {
	if (slot) slot->setMargins(left, top, right, bottom);
}

// Java: public static void useTargeting( int idx ) (:314-316)
void QuickSlotButton::useTargeting(int idx) {
	if (idx < 0 || idx >= QuickSlot::SIZE) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "QuickSlotButton.useTargeting %d", idx);
	}
	if (instance[static_cast<size_t>(idx)] != nullptr) {
		instance[static_cast<size_t>(idx)]->useTargeting();
	}
}

// Java: private void useTargeting() (:318-344)
void QuickSlotButton::useTargeting() {
	bool targetIsValid = false;

	if (lastTarget != nullptr) {
		// Java: Actor.chars().contains(lastTarget). The set holds Refs and
		// lastTarget is a borrow, so compare the Char pointers.
		const spd::HashSet<spd::Ref<actors::Actor>> chars = actors::Actor::chars();
		for (const spd::Ref<actors::Actor>& actor : chars) {
			if (actor && actor->asChar() == lastTarget) {
				targetIsValid = true;
				break;
			}
		}

		targetIsValid =
		    targetIsValid && lastTarget->isAlive() &&
		    lastTarget->alignment != actors::Char::Alignment::ALLY;

		if (targetIsValid) {
			if (Dungeon::level != nullptr && lastTarget->pos >= 0 &&
			    lastTarget->pos <
			        static_cast<int>(Dungeon::level->heroFOV.size())) {
				targetIsValid =
				    Dungeon::level->heroFOV[static_cast<size_t>(
				        lastTarget->pos)] != 0;
			} else {
				// Java would NPE/AIOOBE on a missing level or position.
				targetIsValid = false;
			}
		}
	}

	if (targetIsValid) {
		targetingSlot = slotNum;

		// Java: CharSprite sprite = lastTarget.sprite;
		//       if (sprite.parent != null) { ... }
		// CharSprite lives in actors::sprites in the port (see CharSprite.h).
		actors::sprites::CharSprite* sprite = lastTarget->sprite;
		if (sprite != nullptr && sprite->parent != nullptr && crossM) {
			sprite->parent->addToFront(crossM);
			watabou::utils::PointF p = sprite->center(*crossM);
			crossM->point(p);
		}

		if (crossB && slot) {
			watabou::utils::PointF p =
			    static_cast<Slot*>(slot.get())->spriteRef()->center(*crossB);
			crossB->point(p);
			crossB->visible = true;
		}
	} else {
		lastTarget = nullptr;
		targetingSlot = -1;
	}
}

// Java: public static int autoAim( Char target ) (:346-349)
int QuickSlotButton::autoAim(actors::Char* target) {
	// Will use generic projectile logic if no item is specified.
	return autoAim(target, spd::makeRef<items::Item>());
}

// Java: public static int autoAim( Char target, Item item ) (:351-372)
int QuickSlotButton::autoAim(actors::Char* target,
                             spd::Ref<items::Item> item) {
	if (Dungeon::hero == nullptr || target == nullptr || item == nullptr) {
		return -1;
	}

	// First try to directly target.
	if (item->targetingPos(Dungeon::hero.get(), target->pos) == target->pos) {
		return target->pos;
	}

	if (Dungeon::level == nullptr) {
		// Java would NPE on Dungeon.level; outside a run there is no aim.
		return -1;
	}

	// Otherwise pick nearby tiles to try and 'angle' the shot, auto-aim
	// basically. Java: BArray.not( new boolean[Dungeon.level.length()], null )
	watabou::utils::BoolArray passable = watabou::utils::BArray::not_(
	    watabou::utils::BoolArray(
	        static_cast<size_t>(Dungeon::level->length()), 0),
	    nullptr);
	watabou::utils::PathFinder::buildDistanceMap(target->pos, passable, 2);

	for (int i = 0;
	     i < static_cast<int>(watabou::utils::PathFinder::distance.size());
	     i++) {
		if (watabou::utils::PathFinder::distance[static_cast<size_t>(i)] <
		        INT32_MAX &&
		    item->targetingPos(Dungeon::hero.get(), i) == target->pos) {
			return i;
		}
	}

	// Couldn't find a cell, give up.
	return -1;
}

// Java: public static void refresh() (:374-392)
void QuickSlotButton::refresh() {
	for (int i = 0; i < static_cast<int>(instance.size()); i++) {
		if (instance[static_cast<size_t>(i)] != nullptr) {
			instance[static_cast<size_t>(i)]->item(select(i));
			instance[static_cast<size_t>(i)]->enable(
			    instance[static_cast<size_t>(i)]->active);
		}
	}

	// Java: if (Toolbar.SWAP_INSTANCE != null) Toolbar.SWAP_INSTANCE
	//     .updateVisuals();
	Toolbar::updateSwapVisuals();

	// Remember if the player removes the waterskin as one of their first
	// actions.
	if (Statistics::duration + actors::Actor::now() <= 10.0f) {
		bool containsWaterskin = false;
		for (int i = 0; i < static_cast<int>(instance.size()); i++) {
			spd::Ref<items::Item> slotted = select(i);
			if (slotted != nullptr && slotted->isInstanceOf(kWaterskin)) {
				containsWaterskin = true;
			}
		}
		if (!containsWaterskin) SPDSettings::quickslotWaterskin(false);
	}
}

// Java: public static void target( Char target ) (:394-403)
void QuickSlotButton::target(actors::Char* target) {
	if (target != nullptr &&
	    target->alignment != actors::Char::Alignment::ALLY &&
	    !actors::Char::hasProp(target, actors::Char::Property::OBJECT)) {
		lastTarget = target;

		if (TargetHealthIndicator::instance != nullptr) {
			TargetHealthIndicator::instance->target(target);
		}
		InventoryPane::lastTarget = target;
	}
}

// Java: public static void cancel() (:405-413)
void QuickSlotButton::cancel() {
	if (targetingSlot != -1) {
		for (int i = 0; i < static_cast<int>(instance.size()); i++) {
			QuickSlotButton* btn = instance[static_cast<size_t>(i)];
			// Java's array has no null slots while targeting is active; the
			// port guards instead of dereferencing.
			if (btn == nullptr) continue;
			if (btn->crossB) btn->crossB->visible = false;
			if (btn->crossM) btn->crossM->remove();
			targetingSlot = -1;
		}
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
