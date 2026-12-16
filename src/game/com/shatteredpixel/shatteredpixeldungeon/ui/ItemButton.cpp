// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.ItemButton.
// See ItemButton.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemButton.h"

#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/watabou/noosa/Audio.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java's anonymous ItemSlot in createChildren(): forwards every hook to the
// owning ItemButton.
class ItemButton::Slot : public ItemSlot {
public:
	explicit Slot(ItemButton* owner) : owner_(owner) {}

	// Port-only: ItemSlot keeps `item` protected (Java had it public), so the
	// subclass reads it for ItemButton::item().
	spd::Ref<items::Item> currentItem() const { return item_; }

protected:
	void onPointerDown() override {
		if (owner_ != nullptr && owner_->bg != nullptr) {
			owner_->bg->brightness(1.2f);
		}
		// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK ).
		watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK);
	}

	void onPointerUp() override {
		if (owner_ != nullptr && owner_->bg != nullptr) {
			owner_->bg->resetColor();
		}
	}

	void onClick() override {
		if (owner_ != nullptr) owner_->onClick();
	}

	bool onLongClick() override {
		return owner_ != nullptr && owner_->onLongClick();
	}

private:
	ItemButton* owner_;
};

ItemButton::ItemButton() = default;

spd::Ref<ItemButton> ItemButton::create() {
	auto button = spd::makeRef<ItemButton>();
	button->init();
	return button;
}

// Java: @Override protected void createChildren() (:37-68)
void ItemButton::createChildren() {
	watabou::noosa::ui::Component::createChildren();
	if (itemButtonInitialized_) return;
	itemButtonInitialized_ = true;

	bg = Chrome::get(Chrome::Type::RED_BUTTON);
	add(bg);

	slot_ = spd::makeRef<Slot>(this);
	slot_->init();
	slot_->enable(true);
	add(slot_);
}

// Java: @Override protected void layout() (:76-90)
void ItemButton::layout() {
	watabou::noosa::ui::Component::layout();

	if (bg) {
		bg->x = x_;
		bg->y = y_;
		bg->size(width_, height_);
	}

	if (slot_) {
		slot_->setRect(x_, y_, width_, height_);
		// Java tests width() >= 24 || height >= 24 (same value, both axes).
		if (width_ >= 24.0f || height_ >= 24.0f) {
			slot_->setMargins(2, 2, 2, 2);
		} else {
			slot_->setMargins(1, 1, 1, 1);
		}
	}
}

// Java: public Item item() (:92-94)
spd::Ref<items::Item> ItemButton::item() const {
	// createChildren() always builds Slot, so the downcast is valid.
	if (slot_ == nullptr) return nullptr;
	return static_cast<Slot*>(slot_.get())->currentItem();
}

// Java: public void item( Item item ) (:96-98)
void ItemButton::item(spd::Ref<items::Item> itemArg) {
	if (slot_) slot_->item(std::move(itemArg));
}

// Java: public void clear() (:100-102)
void ItemButton::clear() {
	if (slot_) slot_->clear();
}

// Java: public ItemSlot slot() (:104-106)
spd::Ref<ItemSlot> ItemButton::slot() const {
	return slot_;
}

// Java: protected void onClick() {}
void ItemButton::onClick() {}

// Java: protected boolean onLongClick() { return false; }
bool ItemButton::onLongClick() {
	return false;
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
