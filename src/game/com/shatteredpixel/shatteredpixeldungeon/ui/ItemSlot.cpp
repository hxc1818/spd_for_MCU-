// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.ItemSlot.
// See ItemSlot.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/UiAtlas.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Texture;

// JVM binary names for the `instanceof` checks (no RTTI in the port).
constexpr const char* kMissileWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "MissileWeapon";
constexpr const char* kRing =
    "com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
constexpr const char* kWeapon =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
constexpr const char* kArmor =
    "com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
constexpr const char* kWand =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";

// Java: `item instanceof T` followed by a cast. Only called after the class
// check succeeded, so the downcast is valid.
template <class T>
T* as(const spd::Ref<items::Item>& item, const char* javaClassName) {
	if (item && item->isInstanceOf(javaClassName)) {
		return static_cast<T*>(item.get());
	}
	return nullptr;
}

// Java: TextureCache.get( Assets.Sprites.ITEM_ICONS ). UiAtlas resolves the
// real 128x64 sheet whenever it is available and keeps a neutral grey
// stand-in of the same size for headless runs.
const spd::Ref<Texture>& itemIconsAtlas() {
	return uiAtlas(Assets::Sprites::ITEM_ICONS);
}

// Java's anonymous Item subclasses (:69-92): a fixed sprite id and a fixed
// name, everything else is Item's default.
class VirtualItem : public items::Item {
public:
	VirtualItem(int image, const std::string& name) : name_(name) {
		setImage(image);
	}

	spd::String name() override { return spd::String(name_); }

private:
	std::string name_;
};

// Java: Messages.get( Heap.class, "chest" ) etc.
const messages::MessageClass* heapMessageClass() {
	static const messages::MessageClass cls = {
	    "com.shatteredpixel.shatteredpixeldungeon.items.Heap", nullptr};
	return &cls;
}

spd::Ref<items::Item> makeVirtualItem(int image, const char* messageKey) {
	return spd::makeRef<VirtualItem>(
	    image, messages::Messages::get(heapMessageClass(), messageKey).str());
}

}  // namespace

// Java: public ItemSlot() (:94-98)
ItemSlot::ItemSlot() = default;

// Java: public ItemSlot( Item item ) (:100-103)
ItemSlot::ItemSlot(spd::Ref<items::Item> item) : initialItem_(std::move(item)) {}

// The virtual items stay alive for the whole program (Java's static fields),
// so every call returns the same instance and pointer comparisons keep
// working across frames.
spd::Ref<items::Item> ItemSlot::CHEST() {
	static const spd::Ref<items::Item> item =
	    makeVirtualItem(sprites::ItemSpriteSheet::CHEST, "chest");
	return item;
}

spd::Ref<items::Item> ItemSlot::LOCKED_CHEST() {
	static const spd::Ref<items::Item> item =
	    makeVirtualItem(sprites::ItemSpriteSheet::LOCKED_CHEST,
	                    "locked_chest");
	return item;
}

spd::Ref<items::Item> ItemSlot::CRYSTAL_CHEST() {
	static const spd::Ref<items::Item> item =
	    makeVirtualItem(sprites::ItemSpriteSheet::CRYSTAL_CHEST,
	                    "crystal_chest");
	return item;
}

spd::Ref<items::Item> ItemSlot::TOMB() {
	static const spd::Ref<items::Item> item =
	    makeVirtualItem(sprites::ItemSpriteSheet::TOMB, "tomb");
	return item;
}

spd::Ref<items::Item> ItemSlot::SKELETON() {
	static const spd::Ref<items::Item> item =
	    makeVirtualItem(sprites::ItemSpriteSheet::BONES, "skeleton");
	return item;
}

spd::Ref<items::Item> ItemSlot::REMAINS() {
	static const spd::Ref<items::Item> item =
	    makeVirtualItem(sprites::ItemSpriteSheet::REMAINS, "remains");
	return item;
}

// Java: @Override protected void createChildren() (:105-121)
void ItemSlot::createChildren() {
	Button::createChildren();

	sprite = spd::makeRef<sprites::ItemSprite>();
	add(sprite);

	status = spd::makeRef<watabou::noosa::BitmapText>();
	add(status);

	extra = spd::makeRef<watabou::noosa::BitmapText>();
	add(extra);

	level = spd::makeRef<watabou::noosa::BitmapText>();
	add(level);

	// The tail of Java's no-arg constructor, then ItemSlot(Item)'s item(item).
	sprite->visible = false;
	enable(false);
	if (initialItem_) item(initialItem_);
}

// Java: @Override protected void layout() (:123-173)
void ItemSlot::layout() {
	Button::layout();

	sprite->x = x_ + margin.left +
	            (width_ - sprite->width - (margin.left + margin.right)) / 2.0f;
	sprite->y = y_ + margin.top +
	            (height_ - sprite->height - (margin.top + margin.bottom)) /
	                2.0f;
	scenes::PixelScene::align(sprite.get());

	if (status) {
		status->measure();
		if (status->width > width_ - (margin.left + margin.right)) {
			status->scale.set(scenes::PixelScene::align(0.8f));
		} else {
			status->scale.set(1.0f);
		}
		status->x = x_ + margin.left;
		status->y = y_ + margin.top;
		scenes::PixelScene::align(status.get());
	}

	if (extra) {
		extra->x = x_ + (width_ - extra->widthScaled()) - margin.right;
		extra->y = y_ + margin.top;
		scenes::PixelScene::align(extra.get());

		if ((status->widthScaled() + extra->widthScaled()) > width_) {
			extra->visible = false;
		} else if (item_ != nullptr) {
			extra->visible = true;
		}
	}

	if (itemIcon) {
		// Center the icon slightly if there is enough room.
		if (width_ >= 24 || height_ >= 24) {
			itemIcon->x = x_ + width_ -
			              (sprites::ItemSpriteSheet::Icons::SIZE +
			               itemIcon->widthScaled()) /
			                  2.0f -
			              margin.right;
			itemIcon->y = y_ +
			              (sprites::ItemSpriteSheet::Icons::SIZE -
			               itemIcon->height) /
			                  2.0f +
			              margin.top;
		} else {
			itemIcon->x = x_ + width_ - itemIcon->widthScaled() - margin.right;
			itemIcon->y = y_ + margin.top;
		}
		scenes::PixelScene::align(itemIcon.get());
	}

	if (level) {
		level->x = x_ + (width_ - level->widthScaled()) - margin.right;
		level->y = y_ + (height_ - level->baseLine() - 1) - margin.bottom;
		scenes::PixelScene::align(level.get());
	}
}

// Java: public void alpha( float value ) (:175-182)
void ItemSlot::alpha(float value) {
	if (!active) value *= 0.3f;
	if (sprite) sprite->alpha(value);
	if (extra) extra->alpha(value);
	if (status) status->alpha(value);
	if (itemIcon) itemIcon->alpha(value);
	if (level) level->alpha(value);
}

// Java: public void clear() (:184-190)
void ItemSlot::clear() {
	item(nullptr);
	enable(true);
	sprite->visible = true;
	sprite->view(sprites::ItemSpriteSheet::SOMETHING, nullptr);
	layout();
}

// Java: public void item( Item item ) (:192-218)
void ItemSlot::item(spd::Ref<items::Item> item) {
	if (item_ == item) {
		if (item != nullptr) {
			sprite->view(item.get());
		}
		updateText();
		return;
	}

	item_ = item;

	if (item == nullptr) {
		enable(false);
		sprite->visible = false;

		updateText();
	} else {
		enable(true);
		sprite->visible = true;

		sprite->view(item.get());
		updateText();
	}
}

// Java: public void updateText() (:220-305)
void ItemSlot::updateText() {
	if (itemIcon) {
		remove(itemIcon);
		itemIcon = nullptr;
	}

	if (item_ == nullptr) {
		status->visible = false;
		extra->visible = false;
		level->visible = false;
		return;
	} else {
		status->visible = true;
		extra->visible = true;
		level->visible = true;
	}

	status->text(item_->status().str());

	// Thrown weapons on their last use show quantity in orange, unless they
	// are single-use.
	auto* missile = as<items::weapon::missiles::MissileWeapon>(
	    item_, kMissileWeapon);
	if (missile != nullptr && missile->durabilityLeft() <= 50.0f &&
	    missile->durabilityLeft() <= missile->durabilityPerUse()) {
		status->hardlight(WARNING);
	} else {
		status->resetColor();
	}

	auto* ring = as<items::rings::Ring>(item_, kRing);
	auto* weapon = as<items::weapon::Weapon>(item_, kWeapon);
	auto* armor = as<items::armor::Armor>(item_, kArmor);
	auto* wand = as<items::wands::Wand>(item_, kWand);

	// Java: item.icon, assigned by each item class's instance initializer
	// (PotionOfHealing: icon = ItemSpriteSheet.Icons.POTION_HEALING). Those
	// assignments are still documented as unported asset fields in the item
	// classes, so an unset field resolves the same Java id from the JVM class
	// name; a real assignment always wins.
	const int iconId =
	    item_->icon != -1
	        ? item_->icon
	        : sprites::ItemSpriteSheet::Icons::iconFor(item_->javaClassName());

	if (iconId != -1 &&
	    (item_->isIdentified() || (ring != nullptr && ring->isKnown()))) {
		extra->text("");

		// ensureFilm() retries the icon sheet through UiAtlas, so an icon
		// drawn after a late asset install uses the real film (and a
		// headless run simply has no icon to frame yet).
		const watabou::noosa::TextureFilm* const iconFilm =
		    sprites::ItemSpriteSheet::Icons::ensureFilm();
		const watabou::utils::RectF* const iconFrame =
		    iconFilm != nullptr ? iconFilm->get(iconId) : nullptr;
		if (iconFrame != nullptr) {
			itemIcon = spd::makeRef<Image>(itemIconsAtlas());
			itemIcon->frame(*iconFrame);
			add(itemIcon);
		}
	} else if (weapon != nullptr || armor != nullptr) {
		if (item_->levelKnown) {
			const int str =
			    weapon != nullptr ? weapon->STRReq() : armor->STRReq();
			extra->text(messages::Messages::format(TXT_STRENGTH, str).str());
			if (Dungeon::hero != nullptr && str > Dungeon::hero->STR()) {
				extra->hardlight(DEGRADED);
			} else if (weapon != nullptr &&
			           weapon->masteryPotionBonus) {
				extra->hardlight(MASTERED);
			} else if (armor != nullptr &&
			           armor->masteryPotionBonus) {
				extra->hardlight(MASTERED);
			} else {
				extra->resetColor();
			}
		} else {
			const int str = weapon != nullptr ? weapon->STRReq(0)
			                                 : armor->STRReq(0);
			extra->text(
			    messages::Messages::format(TXT_TYPICAL_STR, str).str());
			extra->hardlight(WARNING);
		}
		extra->measure();
	} else {
		extra->text("");
	}

	const int trueLvl = item_->visiblyUpgraded();
	const int buffedLvl = item_->buffedVisiblyUpgraded();

	if (trueLvl != 0 || buffedLvl != 0) {
		level->text(messages::Messages::format(TXT_LEVEL, buffedLvl).str());
		level->measure();
		if (trueLvl == buffedLvl || buffedLvl <= 0) {
			if (buffedLvl > 0) {
				if ((weapon != nullptr && weapon->curseInfusionBonus) ||
				    (armor != nullptr && armor->curseInfusionBonus) ||
				    (wand != nullptr && wand->curseInfusionBonus)) {
					level->hardlight(CURSE_INFUSED);
				} else {
					level->hardlight(UPGRADED);
				}
			} else {
				level->hardlight(DEGRADED);
			}
		} else {
			level->hardlight(buffedLvl > trueLvl ? ENHANCED : WARNING);
		}
	} else {
		level->text("");
	}

	layout();
}

// Java: public void enable( boolean value ) (:307-324)
void ItemSlot::enable(bool value) {
	active = value;
	// Reset properties if the button was pressed.
	if (!active && pressed_) {
		if (hotArea) hotArea->reset();
		pressed_ = false;
		onPointerUp();
	}

	const float a = value ? ENABLED : DISABLED;
	if (sprite) sprite->alpha(a);
	if (status) status->alpha(a);
	if (extra) extra->alpha(a);
	if (level) level->alpha(a);
	if (itemIcon) itemIcon->alpha(a);
}

// Java: public void showExtraInfo( boolean show ) (:326-334)
void ItemSlot::showExtraInfo(bool show) {
	if (show) {
		add(extra);
	} else {
		remove(extra);
	}
}

// Java: public void textVisible( boolean visible ) (:336-346)
void ItemSlot::textVisible(bool visible) {
	if (visible) {
		add(status);
		add(extra);
		add(level);
	} else {
		remove(status);
		remove(extra);
		remove(level);
	}
}

// Java: public void setMargins( int left, int top, int right, int bottom )
// (:348-351)
void ItemSlot::setMargins(int left, int top, int right, int bottom) {
	margin.set(left, top, right, bottom);
	layout();
}

// Java: @Override protected String hoverText() (:353-360)
std::string ItemSlot::hoverText() {
	if (item_ != nullptr && !item_->name().empty()) {
		return messages::Messages::titleCase(item_->name()).str();
	}
	return "";
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
