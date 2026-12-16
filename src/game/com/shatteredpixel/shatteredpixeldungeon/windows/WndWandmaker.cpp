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
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/InventorySlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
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

// SEAM: Java's RewardWindow extends WndInfoItem (not ported); this keeps the
// item text and confirm/cancel behaviour on WndTitledMessage.
class WndWandmaker::RewardWindow : public WndTitledMessage {
public:
	RewardWindow(WndWandmaker* owner, spd::Ref<items::Item> item)
	    : WndTitledMessage(
	          messages::Messages::titleCase(item ? item->name()
	                                             : spd::String())
	              .str(),
	          item ? item->desc().str() : std::string()),
	      owner_(owner),
	      item_(std::move(item)) {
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
	if (owner_ == nullptr || !item()) return;
	spd::Ref<ui::Window> reward = spd::makeRef<RewardWindow>(owner_, item());
	addToWindow(reward);
}

WndWandmaker::WndWandmaker(actors::mobs::npcs::Wandmaker& wandmaker,
                           spd::Ref<items::Item> item)
    : Window(), wandmaker_(&wandmaker), questItem_(std::move(item)) {
	spd::Ref<TextTitleBar> titlebar = spd::makeRef<TextTitleBar>(
	    questItem_
	        ? messages::Messages::titleCase(questItem_->name()).str()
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
		// TODO: GLog is not ported:
		//   GLog.i(Messages.capitalize(Messages.get(Dungeon.hero,
		//       "you_now_have", reward.name())));
	} else if (Dungeon::level) {
		// Heap.sprite.drop() is not representable (opaque sprite layer).
		Dungeon::level->drop(reward, wandmaker
		                                  ? wandmaker->pos
		                                  : (hero ? hero->pos : 0));
	}

	if (wandmaker) {
		// TODO: wandmaker.yell(...) and wandmaker.sprite.die() are not
		// declared in the port.
		wandmaker->destroy();
	}

	actors::mobs::npcs::Wandmaker::Quest::complete();
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
