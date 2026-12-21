// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.InventorySlot.
// See InventorySlot.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/InventorySlot.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

// Java compares references regardless of their static type. std::shared_ptr
// only compares same-typed pointers, so compare the addresses as void* --
// that also works when the other class is only forward-declared here.
template <class T>
bool sameRef(const spd::Ref<items::Item>& a, const spd::Ref<T>& b) {
	return static_cast<const void*>(a.get()) ==
	       static_cast<const void*>(b.get());
}

}  // namespace

// Java: public InventorySlot( Item item ) (:42-45)
InventorySlot::InventorySlot(spd::Ref<items::Item> item)
    : ItemSlot(std::move(item)) {}

// Java: @Override protected void createChildren() (:47-53)
void InventorySlot::createChildren() {
	bg = spd::makeRef<watabou::noosa::ColorBlock>(1, 1, NORMAL);
	add(bg);

	ItemSlot::createChildren();
}

// Java: @Override protected void layout() (:55-62)
void InventorySlot::layout() {
	bg->size(width_, height_);
	bg->x = x_;
	bg->y = y_;

	ItemSlot::layout();
}

// Java: @Override public void alpha( float value ) (:64-68)
void InventorySlot::alpha(float value) {
	ItemSlot::alpha(value);
	bg->alpha(value);
}

// Java: @Override public void item( Item item ) (:70-113)
void InventorySlot::item(spd::Ref<items::Item> item) {
	ItemSlot::item(item);

	bg->visible = !(item && (item->isInstanceOf(
	                          "com.shatteredpixel.shatteredpixeldungeon."
	                          "items.Gold") ||
	                      item->isInstanceOf(
	                          "com.shatteredpixel.shatteredpixeldungeon."
	                          "items.bags.Bag")));

	if (item != nullptr) {
		// Java would NPE without a hero; outside a run the slot simply is
		// not marked equipped.
		bool equipped = false;
		if (Dungeon::hero != nullptr) {
			const auto& bel = Dungeon::hero->belongings;
			equipped = item->isEquipped(Dungeon::hero.get()) ||
			           sameRef(item, bel.weapon()) ||
			           sameRef(item, bel.armor()) ||
			           sameRef(item, bel.artifact()) ||
			           sameRef(item, bel.misc()) ||
			           sameRef(item, bel.ring()) ||
			           sameRef(item, bel.secondWep());
		}

		bg->setTexture(watabou::noosa::Texture::solid(
		    static_cast<uint32_t>(equipped ? EQUIPPED : NORMAL)));
		bg->resetColor();
		if (item->cursed && item->cursedKnown) {
			bg->ra = +0.3f;
			bg->ga = -0.15f;
			bg->ba = -0.15f;
		} else if (!item->isIdentified()) {
			if ((item->isInstanceOf(
			         "com.shatteredpixel.shatteredpixeldungeon.items."
			         "EquipableItem") ||
			     item->isInstanceOf(
			         "com.shatteredpixel.shatteredpixeldungeon.items."
			         "wands.Wand")) &&
			    item->cursedKnown) {
				bg->ba = +0.3f;
				bg->ra = -0.1f;
			} else {
				bg->ra = +0.35f;
				bg->ba = +0.35f;
			}
		}

		if (item->name().empty()) {
			enable(false);
		} else if (Dungeon::hero != nullptr &&
		           Dungeon::hero->belongings.lostInventory() &&
		           !item->keptThroughLostInventory()) {
			enable(false);
		}
	} else {
		bg->setTexture(watabou::noosa::Texture::solid(
		    static_cast<uint32_t>(NORMAL)));
		bg->resetColor();
	}
}

// Java: public Item item() (:115-117)
spd::Ref<items::Item> InventorySlot::item() const {
	return item_;
}

// Java: @Override protected void onPointerDown() (:119-123)
void InventorySlot::onPointerDown() {
	bg->brightness(1.5f);
	// M1 seam: Java plays Assets.Sounds.CLICK here; Sample is ported, but this
	// call site does not play it yet.
}

void InventorySlot::onPointerUp() {
	bg->brightness(1.0f);
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
