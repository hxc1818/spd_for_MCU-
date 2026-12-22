// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndSadGhost.
// See WndSadGhost.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndSadGhost.h"

#include <cmath>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Ghost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FetidRatSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollTricksterSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GreatCrabSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/InventorySlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

const messages::MessageClass WND_SAD_GHOST = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndSadGhost", nullptr};

// Java: Messages.get(Dungeon.hero, ...) resolves against the Hero class. Hero
// declares no messageClass() seam, so the descriptor is repeated here; the
// you_now_have key lives under actors.hero.hero.
const messages::MessageClass HERO_MESSAGES = {
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero", nullptr};

constexpr int WIDTH = 120;
constexpr int BTN_SIZE = 32;
constexpr int BTN_GAP = 5;
constexpr int GAP = 2;

template <class T>
T* as(items::Item* item, const char* javaClassName) {
	return item != nullptr && item->isInstanceOf(javaClassName)
	           ? static_cast<T*>(item)
	           : nullptr;
}

void addToWindow(const spd::Ref<ui::Window>& w) {
	if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

}  // namespace

// Java's anonymous ItemButton for the weapon/armor reward slots.
class WndSadGhost::RewardItemButton : public ui::InventorySlot {
public:
	RewardItemButton(WndSadGhost* owner, spd::Ref<items::Item> item)
	    : InventorySlot(std::move(item)), owner_(owner) {}

protected:
	void onClick() override;

private:
	WndSadGhost* owner_;
};

// Java's RewardWindow extends WndInfoItem (:132-159): the item info window
// with the confirm/cancel buttons underneath.
class WndSadGhost::RewardWindow : public WndInfoItem {
public:
	RewardWindow(WndSadGhost* owner, spd::Ref<items::Item> item)
	    : WndInfoItem(item), owner_(owner), item_(std::move(item)) {
		spd::Ref<ui::RedButton> btnConfirm = ui::RedButton::create(
		    messages::Messages::get(&WND_SAD_GHOST, "confirm").str());
		btnConfirm->setOnClick([this]() {
			WndSadGhost* owner = owner_;
			spd::Ref<items::Item> item = item_;
			hide();
			if (owner != nullptr) owner->selectReward(item);
		});
		btnConfirm->setRect(0.0f, static_cast<float>(height()) + 2.0f,
		                    static_cast<float>(width()) / 2.0f - 1.0f,
		                    16.0f);
		add(btnConfirm);

		spd::Ref<ui::RedButton> btnCancel = ui::RedButton::create(
		    messages::Messages::get(&WND_SAD_GHOST, "cancel").str());
		btnCancel->setOnClick([this]() { hide(); });
		btnCancel->setRect(btnConfirm->right() + 2.0f,
		                   static_cast<float>(height()) + 2.0f,
		                   btnConfirm->width(), 16.0f);
		add(btnCancel);

		resize(width(), static_cast<int>(btnCancel->bottom()));
	}

private:
	WndSadGhost* owner_;
	spd::Ref<items::Item> item_;
};

void WndSadGhost::RewardItemButton::onClick() {
	if (owner_ == nullptr || !item()) return;
	spd::Ref<ui::Window> reward = spd::makeRef<RewardWindow>(owner_, item());
	addToWindow(reward);
}

WndSadGhost::WndSadGhost(actors::mobs::npcs::Ghost& ghost, int type)
    : Window(), ghost_(&ghost) {
	std::string titleText;
	std::string messageText;
	spd::Ref<watabou::noosa::Image> titleIcon;

	switch (type) {
		case 1:
		default:
			titleIcon = spd::makeRef<actors::sprites::FetidRatSprite>();
			titleText =
			    messages::Messages::get(&WND_SAD_GHOST, "rat_title").str();
			messageText =
			    messages::Messages::get(&WND_SAD_GHOST, "rat").str() +
			    "\n\n" +
			    messages::Messages::get(&WND_SAD_GHOST, "give_item").str();
			break;
		case 2:
			titleIcon = spd::makeRef<actors::sprites::GnollTricksterSprite>();
			titleText =
			    messages::Messages::get(&WND_SAD_GHOST, "gnoll_title").str();
			messageText =
			    messages::Messages::get(&WND_SAD_GHOST, "gnoll").str() +
			    "\n\n" +
			    messages::Messages::get(&WND_SAD_GHOST, "give_item").str();
			break;
		case 3:
			titleIcon = spd::makeRef<actors::sprites::GreatCrabSprite>();
			titleText =
			    messages::Messages::get(&WND_SAD_GHOST, "crab_title").str();
			messageText =
			    messages::Messages::get(&WND_SAD_GHOST, "crab").str() +
			    "\n\n" +
			    messages::Messages::get(&WND_SAD_GHOST, "give_item").str();
			break;
	}

	spd::Ref<IconTitle> titlebar =
	    spd::makeRef<IconTitle>(titleIcon, titleText);
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
	add(titlebar);

	spd::Ref<watabou::noosa::BitmapText> message =
	    scenes::PixelScene::renderTextBlock(messageText, 6);
	message->maxWidth(WIDTH);
	message->x = 0.0f;
	message->y = titlebar->bottom() + static_cast<float>(GAP);
	add(message);

	spd::Ref<RewardItemButton> btnWeapon =
	    spd::makeRef<RewardItemButton>(this,
	                                   spd::Ref<items::Item>(
	                                       actors::mobs::npcs::Ghost::Quest::
	                                           weapon));
	btnWeapon->init();
	btnWeapon->setRect(
	    static_cast<float>(WIDTH - BTN_GAP) / 2.0f -
	        static_cast<float>(BTN_SIZE),
	    message->y + message->heightScaled() +
	        static_cast<float>(BTN_GAP),
	    static_cast<float>(BTN_SIZE), static_cast<float>(BTN_SIZE));
	add(btnWeapon);

	spd::Ref<RewardItemButton> btnArmor =
	    spd::makeRef<RewardItemButton>(this,
	                                   spd::Ref<items::Item>(
	                                       actors::mobs::npcs::Ghost::Quest::
	                                           armor));
	btnArmor->init();
	btnArmor->setRect(btnWeapon->right() + static_cast<float>(BTN_GAP),
	                  btnWeapon->top(), static_cast<float>(BTN_SIZE),
	                  static_cast<float>(BTN_SIZE));
	add(btnArmor);

	resize(WIDTH, static_cast<int>(btnArmor->bottom()) + BTN_GAP);
}

void WndSadGhost::selectReward(spd::Ref<items::Item> reward) {
	actors::mobs::npcs::Ghost* ghost = ghost_;
	hide();

	if (!reward) return;

	if (reward->isInstanceOf(
	        "com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	        "Weapon") &&
	    actors::mobs::npcs::Ghost::Quest::enchant) {
		as<items::weapon::Weapon>(reward.get(),
		                         "com.shatteredpixel.shatteredpixeldungeon."
		                         "items.weapon.Weapon")
		    ->enchant(actors::mobs::npcs::Ghost::Quest::enchant);
	} else if (reward->isInstanceOf(
	               "com.shatteredpixel.shatteredpixeldungeon.items.armor."
	               "Armor") &&
	           actors::mobs::npcs::Ghost::Quest::glyph) {
		as<items::armor::Armor>(reward.get(),
		                       "com.shatteredpixel.shatteredpixeldungeon."
		                       "items.armor.Armor")
		    ->inscribe(actors::mobs::npcs::Ghost::Quest::glyph);
	}

	reward->identify(false);
	if (Dungeon::hero && reward->doPickUp(Dungeon::hero.get())) {
		utils::GLog::i(messages::Messages::capitalize(
		    messages::Messages::get(&HERO_MESSAGES, "you_now_have",
		                            reward->name())));
	} else if (Dungeon::level) {
		// Heap.sprite.drop() is not representable (the sprite layer is
		// opaque); the item is still dropped into the level.
		Dungeon::level->drop(reward, ghost ? ghost->pos : Dungeon::hero
		                                              ? Dungeon::hero->pos
		                                              : 0);
	}

	if (ghost) {
		// Java: ghost.yell( Messages.get(this, "farewell") ); -- Mob::yell is
		// GLog.newLine() + GLog.n( "%s: \"%s\" ", titleCase(name()), str ),
		// inlined because yell() is not declared in the port.
		utils::GLog::newLine();
		utils::GLog::n(spd::String("%s: \"%s\" "),
		               messages::Messages::titleCase(ghost->name()),
		               messages::Messages::get(&WND_SAD_GHOST, "farewell"));
		ghost->die();
	}

	actors::mobs::npcs::Ghost::Quest::complete();
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
