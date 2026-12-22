// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndWandmaker.
// See WndWandmaker.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndWandmaker.h"

#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Wandmaker.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/CorpseDust.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/Embers.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Rotberry.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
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

const messages::MessageClass WND_WANDMAKER = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndWandmaker",
    nullptr};
// Java reuses WndSadGhost's confirm/cancel strings here.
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

void addToWindow(const spd::Ref<ui::Window>& w) {
	if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

}  // namespace

// Java's anonymous ItemButton for the two wand choices.
class WndWandmaker::RewardItemButton : public ui::InventorySlot {
public:
	RewardItemButton(WndWandmaker* owner, spd::Ref<items::Item> item)
	    : InventorySlot(std::move(item)), owner_(owner) {}

protected:
	void onClick() override;

private:
	WndWandmaker* owner_;
};

// Java's RewardWindow extends WndInfoItem (:133-157): the item info window
// with the confirm/cancel buttons underneath.
class WndWandmaker::RewardWindow : public WndInfoItem {
public:
	RewardWindow(WndWandmaker* owner, spd::Ref<items::Item> item)
	    : WndInfoItem(item), owner_(owner), item_(std::move(item)) {
		spd::Ref<ui::RedButton> btnConfirm = ui::RedButton::create(
		    messages::Messages::get(&WND_SAD_GHOST, "confirm").str());
		btnConfirm->setOnClick([this]() {
			WndWandmaker* owner = owner_;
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
	WndWandmaker* owner_;
	spd::Ref<items::Item> item_;
};

void WndWandmaker::RewardItemButton::onClick() {
	if (owner_ == nullptr) return;
	// Java (:73-84, :93-99): both wand buttons only open the reward window
	// while the quest item is still carried and the wand exists.
	if (Dungeon::hero &&
	    Dungeon::hero->belongings.contains(owner_->questItem_.get()) &&
	    item()) {
		spd::Ref<ui::Window> reward =
		    spd::makeRef<RewardWindow>(owner_, item());
		addToWindow(reward);
	} else {
		// Java's unqualified hide() is WndWandmaker.this.hide().
		owner_->hide();
	}
}

WndWandmaker::WndWandmaker(actors::mobs::npcs::Wandmaker& wandmaker,
                           spd::Ref<items::Item> item)
    : Window(), wandmaker_(&wandmaker), questItem_(std::move(item)) {
	spd::Ref<windows::IconTitle> titlebar = spd::makeRef<windows::IconTitle>(
	    spd::makeRef<sprites::ItemSprite>(
	        questItem_ ? questItem_->image() : 0, nullptr),
	    questItem_ ? messages::Messages::titleCase(questItem_->name()).str()
	               : std::string());
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
	add(titlebar);

	std::string msg;
	if (questItem_ &&
	    questItem_->isInstanceOf(
	        "com.shatteredpixel.shatteredpixeldungeon.items.quest."
	        "CorpseDust")) {
		msg = messages::Messages::get(&WND_WANDMAKER, "dust").str();
	} else if (questItem_ &&
	           questItem_->isInstanceOf(
	               "com.shatteredpixel.shatteredpixeldungeon.items.quest."
	               "Embers")) {
		msg = messages::Messages::get(&WND_WANDMAKER, "ember").str();
	} else if (questItem_ &&
	           questItem_->isInstanceOf(
	               "com.shatteredpixel.shatteredpixeldungeon.plants."
	               "Rotberry$Seed")) {
		msg = messages::Messages::get(&WND_WANDMAKER, "berry").str();
	}

	spd::Ref<watabou::noosa::BitmapText> message =
	    scenes::PixelScene::renderTextBlock(msg, 6);
	message->maxWidth(WIDTH);
	message->x = 0.0f;
	message->y = titlebar->bottom() + static_cast<float>(GAP);
	add(message);

	spd::Ref<RewardItemButton> btnWand1 = spd::makeRef<RewardItemButton>(
	    this,
	    spd::Ref<items::Item>(actors::mobs::npcs::Wandmaker::Quest::wand1));
	btnWand1->init();
	btnWand1->setRect(
	    static_cast<float>(WIDTH - BTN_GAP) / 2.0f -
	        static_cast<float>(BTN_SIZE),
	    message->y + message->heightScaled() +
	        static_cast<float>(BTN_GAP),
	    static_cast<float>(BTN_SIZE), static_cast<float>(BTN_SIZE));
	add(btnWand1);

	spd::Ref<RewardItemButton> btnWand2 = spd::makeRef<RewardItemButton>(
	    this,
	    spd::Ref<items::Item>(actors::mobs::npcs::Wandmaker::Quest::wand2));
	btnWand2->init();
	btnWand2->setRect(btnWand1->right() + static_cast<float>(BTN_GAP),
	                  btnWand1->top(), static_cast<float>(BTN_SIZE),
	                  static_cast<float>(BTN_SIZE));
	add(btnWand2);

	resize(WIDTH, static_cast<int>(btnWand2->bottom()));
}

void WndWandmaker::selectReward(spd::Ref<items::Item> reward) {
	actors::mobs::npcs::Wandmaker* wandmaker = wandmaker_;
	spd::Ref<items::Item> questItem = questItem_;
	spd::Ref<actors::hero::Hero> hero = Dungeon::hero;

	if (!reward) return;

	hide();

	if (questItem && hero) {
		questItem->detach(&hero->belongings.backpack);
	}

	reward->identify(false);
	if (hero && reward->doPickUp(hero.get())) {
		utils::GLog::i(messages::Messages::capitalize(
		    messages::Messages::get(&HERO_MESSAGES, "you_now_have",
		                            reward->name())));
	} else if (Dungeon::level) {
		// Heap.sprite.drop() is not representable (opaque sprite layer).
		Dungeon::level->drop(reward, wandmaker
		                                  ? wandmaker->pos
		                                  : (hero ? hero->pos : 0));
	}

	if (wandmaker) {
		// Java: wandmaker.yell( Messages.get(this, "farewell",
		//   Messages.titleCase(Dungeon.hero.name())) ); -- Mob::yell is
		// GLog.newLine() + GLog.n( "%s: \"%s\" ", titleCase(name()), str ),
		// inlined because yell() is not declared in the port.
		utils::GLog::newLine();
		utils::GLog::n(spd::String("%s: \"%s\" "),
		               messages::Messages::titleCase(wandmaker->name()),
		               messages::Messages::get(
		                   &WND_WANDMAKER, "farewell",
		                   messages::Messages::titleCase(hero ? hero->name()
		                                                      : spd::String())));
		// Mob declares a sprite() method that hides Char's sprite field.
		actors::sprites::CharSprite* sprite =
		    static_cast<actors::Char*>(wandmaker)->sprite;
		wandmaker->destroy();
		// Java (:128): wandmaker.sprite.die(). Headless has no sprite.
		if (sprite != nullptr) sprite->die();
	}

	actors::mobs::npcs::Wandmaker::Quest::complete();
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
