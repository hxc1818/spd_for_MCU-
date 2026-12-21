// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.LootIndicator.
// See LootIndicator.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/LootIndicator.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java's anonymous ItemSlot inside createChildren() (:49-78).
class LootIndicator::LootSlot : public ItemSlot {
public:
	explicit LootSlot(LootIndicator* owner) : owner_(owner) {}

protected:
	// Java: @Override protected void onPointerDown() (:52-54)
	void onPointerDown() override {
		if (Dungeon::hero != nullptr && Dungeon::hero->ready_) {
			owner_->brightnessWithColor(1.5f);
		}
	}

	// Java: @Override protected void onPointerUp() (:56-58)
	void onPointerUp() override {
		if (Dungeon::hero != nullptr && Dungeon::hero->ready_) {
			owner_->brightnessWithColor(1.0f);
		}
	}

	// Java: protected void onClick() (:61-67)
	void onClick() override {
		if (owner_ != nullptr) owner_->onClick();
		if (Dungeon::hero != nullptr && Dungeon::hero->ready_) {
			// TODO: Dungeon.hero.handle(Dungeon.hero.pos) is ported (Hero.h)
			// but not called here yet, so the heap cannot be opened from this
			// slot. Java then calls Dungeon.hero.next().
		}
	}

	// Java: @Override public GameAction keyAction() (:69-73)
	watabou::input::GameAction keyAction() override {
		return SPDAction::TAG_LOOT();
	}

	// Java: @Override public GameAction secondaryTooltipAction() (:74-77)
	// Button declares it virtual, but the LootSlot override is not wired yet.

private:
	LootIndicator* owner_;
};

// Java: public LootIndicator() (:37-43)
LootIndicator::LootIndicator() : Tag(0x185898) {
	setSize(SIZE, SIZE);
	visible = false;
}

spd::Ref<LootIndicator> LootIndicator::create() {
	auto indicator = spd::makeRef<LootIndicator>();
	indicator->init();
	return indicator;
}

// Java: @Override protected void createChildren() (:45-81)
void LootIndicator::createChildren() {
	Tag::createChildren();

	auto lootSlot = spd::makeRef<LootSlot>(this);
	// Java's anonymous ItemSlot constructor runs Component's
	// createChildren(); the port is two-phase, so the slot's sprite/status/
	// extra/level children must exist before showExtraInfo() and item() use
	// them (ItemSlot::item and ItemSlot::layout dereference sprite).
	lootSlot->init();
	slot = lootSlot;
	slot->showExtraInfo(false);
	add(slot);
}

// Java: @Override protected void layout() (:83-95)
void LootIndicator::layout() {
	Tag::layout();

	if (!slot) return;
	if (!flipped) {
		slot->setRect(x_, y_, static_cast<float>(SIZE), height_);
		slot->setMargins(2, 2, 0, 2);
	} else {
		slot->setRect(x_ + (width_ - SIZE), y_, static_cast<float>(SIZE),
		              height_);
		slot->setMargins(0, 2, 2, 2);
	}
}

// Java: @Override public void update() (:97-132)
void LootIndicator::update() {
	if (Dungeon::hero != nullptr && Dungeon::hero->ready_) {
		if (Dungeon::level != nullptr) {
			spd::Ref<items::Heap> heap =
			    Dungeon::level->heaps.get(Dungeon::hero->pos);
			if (heap != nullptr) {
				// Java (:104-111): container heaps show their virtual item.
				spd::Ref<items::Item> item;
				switch (heap->type) {
				case items::Heap::Type::CHEST:
					item = ItemSlot::CHEST();
					break;
				case items::Heap::Type::LOCKED_CHEST:
					item = ItemSlot::LOCKED_CHEST();
					break;
				case items::Heap::Type::CRYSTAL_CHEST:
					item = ItemSlot::CRYSTAL_CHEST();
					break;
				case items::Heap::Type::TOMB:
					item = ItemSlot::TOMB();
					break;
				case items::Heap::Type::SKELETON:
					item = ItemSlot::SKELETON();
					break;
				case items::Heap::Type::REMAINS:
					item = ItemSlot::REMAINS();
					break;
				default:
					item = heap->peek();
					break;
				}
				const int quantity = item ? item->quantity() : 0;
				if (item != lastItem || quantity != lastQuantity) {
					lastItem = item;
					lastQuantity = quantity;

					slot->item(item);
					flash();
				}
				visible = true;
			} else {
				lastItem = nullptr;
				visible = false;
			}
		}
	}

	if (slot) {
		slot->enable(visible && Dungeon::hero != nullptr &&
		             Dungeon::hero->ready_);
	}

	Tag::update();
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
