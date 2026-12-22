// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndResurrect.
// See WndResurrect.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndResurrect.h"

#include <cmath>
#include <functional>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

spd::Ref<WndResurrect> WndResurrect::instance;

namespace {

const messages::MessageClass WND_RESURRECT = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndResurrect",
    nullptr};

int wrapWidth(const watabou::noosa::BitmapText& text, int screenWidth) {
	const float sx = text.scale.x > 0.0f ? text.scale.x : 1.0f;
	return static_cast<int>(
	    std::lround(static_cast<float>(screenWidth) / sx));
}

void showWindow(const spd::Ref<ui::Window>& w) {
	if (scenes::GameScene::scene != nullptr) {
		scenes::GameScene::show(w);
	} else if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

// Java's anonymous WndOptions subclass in btnContinue's onClick.
class ResurrectWarnOptions : public WndOptions {
public:
	ResurrectWarnOptions(spd::Ref<watabou::noosa::Image> icon,
	                     const std::string& title,
	                     const std::string& message,
	                     const std::vector<std::string>& options,
	                     std::function<void(int)> onSelect)
	    : WndOptions(icon, title, message, options),
	      onSelect_(std::move(onSelect)) {}

protected:
	void onSelect(int index) override {
		if (onSelect_) onSelect_(index);
	}

private:
	std::function<void(int)> onSelect_;
};

}  // namespace

// Java's anonymous ItemButton for the weapon/armor slots.
class WndResurrect::ResurrectItemButton : public ui::InventorySlot {
public:
	ResurrectItemButton(WndResurrect* owner, bool first)
	    : InventorySlot(nullptr), owner_(owner), first_(first) {}

protected:
	void onClick() override {
		if (owner_ == nullptr) return;
		owner_->btnPressed = first_ ? owner_->btnItem1 : owner_->btnItem2;
		// Java: GameScene.selectItem( itemSelector ).
		scenes::GameScene::selectItem(owner_->itemSelector);
	}

private:
	WndResurrect* owner_;
	bool first_;
};

// Java's anonymous WndBag.ItemSelector.
class WndResurrect::ItemSelectorImpl : public WndBag::ItemSelector {
public:
	explicit ItemSelectorImpl(WndResurrect* owner) : owner_(owner) {}

	std::string textPrompt() override {
		return messages::Messages::get(&WND_RESURRECT, "prompt").str();
	}

	bool itemSelectable(spd::Ref<items::Item> item) override {
		// Cannot select ankhs or bags.
		return !(item &&
		         (item->isInstanceOf(
		              "com.shatteredpixel.shatteredpixeldungeon.items.Ankh") ||
		          item->isInstanceOf(
		              "com.shatteredpixel.shatteredpixeldungeon.items.bags."
		              "Bag")));
	}

	void onSelect(spd::Ref<items::Item> item) override {
		if (!owner_ || !item || !owner_->btnPressed ||
		    owner_->btnPressed->parent == nullptr) {
			return;
		}
		owner_->btnPressed->item(item);

		if (owner_->btnItem1->item() == owner_->btnItem2->item()) {
			if (owner_->btnPressed == owner_->btnItem1) {
				owner_->btnItem2->clear();
			} else {
				owner_->btnItem1->clear();
			}
		}
	}

private:
	WndResurrect* owner_;
};

WndResurrect::WndResurrect(spd::Ref<items::Ankh> ankh) : Window() {
	// Java sets instance = this here. Window is not enable_shared_from_this,
	// so a raw constructor cannot build the owning reference; the creator
	// installs it immediately after makeRef (Hero::die).

	// Java: IconTitle title = new IconTitle(new ItemSprite(ankh.image(), null),
	//     Messages.titleCase(Messages.get(this, "title"))).
	spd::Ref<windows::IconTitle> title = spd::makeRef<windows::IconTitle>(
	    spd::makeRef<sprites::ItemSprite>(ankh ? ankh->image() : 0, nullptr),
	    messages::Messages::titleCase(
	        messages::Messages::get(&WND_RESURRECT, "title"))
	        .str());
	title->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
	add(title);

	spd::Ref<watabou::noosa::BitmapText> message =
	    scenes::PixelScene::renderTextBlock(
	        messages::Messages::get(&WND_RESURRECT, "message").str(), 6);
	message->maxWidth(wrapWidth(*message, WIDTH));
	message->x = 0.0f;
	message->y = title->bottom() + GAP;
	add(message);

	spd::Ref<actors::hero::Hero> hero = Dungeon::hero;

	btnItem1 = spd::makeRef<ResurrectItemButton>(this, true);
	btnItem1->init();
	btnItem1->item(hero ? spd::Ref<items::Item>(hero->belongings.weapon())
	                    : nullptr);
	btnItem1->setRect(
	    (static_cast<float>(WIDTH) - BTN_GAP) / 2.0f -
	        static_cast<float>(BTN_SIZE),
	    message->y + message->heightScaled() + BTN_GAP,
	    static_cast<float>(BTN_SIZE), static_cast<float>(BTN_SIZE));
	add(btnItem1);

	btnItem2 = spd::makeRef<ResurrectItemButton>(this, false);
	btnItem2->init();
	btnItem2->item(hero ? spd::Ref<items::Item>(hero->belongings.armor())
	                    : nullptr);
	btnItem2->setRect(btnItem1->right() + BTN_GAP, btnItem1->top(),
	                  static_cast<float>(BTN_SIZE),
	                  static_cast<float>(BTN_SIZE));
	add(btnItem2);

	itemSelector = spd::makeRef<ItemSelectorImpl>(this);

	btnContinue = ui::RedButton::create(
	    messages::Messages::get(&WND_RESURRECT, "confirm").str());
	btnContinue->setOnClick([this, ankh]() {
		if (!btnItem1->item() || !btnItem2->item()) {
			const std::vector<std::string> options{
			    messages::Messages::get(&WND_RESURRECT, "warn_yes").str(),
			    messages::Messages::get(&WND_RESURRECT, "warn_no").str()};
			// NOTE: Java's anonymous inner class keeps the outer window
			// alive through its reference; the callback below borrows it.
			// The warning window is modal and closes before this one.
			spd::Ref<WndOptions> warn =
			    spd::makeRef<ResurrectWarnOptions>(
			        ui::get(ui::Icons::WARNING),
			        messages::Messages::get(&WND_RESURRECT, "warn_title")
			            .str(),
			        messages::Messages::get(&WND_RESURRECT, "warn_body")
			            .str(),
			        options, [this, ankh](int index) {
				        if (index == 0) resurrect(ankh);
			        });
			showWindow(warn);
		} else {
			resurrect(ankh);
		}
	});
	btnContinue->setRect(0.0f, btnItem1->bottom() + BTN_GAP,
	                     static_cast<float>(WIDTH),
	                     static_cast<float>(BTN_HEIGHT));
	add(btnContinue);

	if (hero) {
		btnContinue->enable(hero->ready_);
	}

	resize(WIDTH, static_cast<int>(btnContinue->bottom()));
}

void WndResurrect::resurrect(spd::Ref<items::Ankh> ankh) {
	spd::Ref<actors::hero::Hero> hero = Dungeon::hero;
	spd::Ref<ui::InventorySlot> item1 = btnItem1;
	spd::Ref<ui::InventorySlot> item2 = btnItem2;

	hide();

	Statistics::ankhsUsed++;
	if (const spd::Class* ankhClass =
	        spd::findClass("com.shatteredpixel.shatteredpixeldungeon.items."
	                       "Ankh")) {
		journal::Catalog::countUse(ankhClass);
	}

	if (ankh && hero) {
		ankh->detach(&hero->belongings.backpack);
	}

	if (item1 && item1->item()) {
		item1->item()->keptThoughLostInvent = true;
	}
	if (item2 && item2->item()) {
		item2->item()->keptThoughLostInvent = true;
	}

	// Java: InterlevelScene.mode = InterlevelScene.Mode.RESURRECT;
	//       Game.switchScene( InterlevelScene.class );
	scenes::InterlevelScene::mode = scenes::InterlevelScene::Mode::RESURRECT;
	watabou::noosa::Game::switchScene(scenes::InterlevelScene::createScene);
}

void WndResurrect::destroy() {
	// Keep the window alive: clearing the pending-window reference may drop
	// the last owner (Window::hide's keepAlive rule).
	spd::Ref<WndResurrect> keepAlive = instance;
	ui::Window::destroy();
	instance = nullptr;
	(void)keepAlive;
}

void WndResurrect::onBackPressed() {
	// Do nothing.
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
