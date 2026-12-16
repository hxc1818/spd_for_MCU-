// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndQuickBag.
// See WndQuickBag.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndQuickBag.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/InventorySlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUseItem.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

items::bags::Bag* WndQuickBag::bag_ = nullptr;

namespace {

const messages::MessageClass WND_QUICK_BAG = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndQuickBag", nullptr};

// Java: Game.scene().addToFront(...). The scene owns the window.
void showWindow(const spd::Ref<ui::Window>& w) {
	if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

}  // namespace

class WndQuickBag::QuickBagSlot : public ui::InventorySlot {
public:
	QuickBagSlot(WndQuickBag* owner, spd::Ref<items::Item> item)
	    : InventorySlot(item), owner_(owner), item_(std::move(item)) {}

protected:
	void onClick() override {
		spd::Ref<actors::hero::Hero> hero = Dungeon::hero;
		if (!hero || !hero->isAlive() ||
		    !hero->belongings.contains(item_.get())) {
			// Java: Game.scene().addToFront(new WndUseItem(WndQuickBag.this,
			//                                             item)).
			showWindow(spd::makeRef<WndUseItem>(owner_, item_));
			return;
		}

		owner_->hide();
		item_->execute(hero.get());
		if (item_->usesTargeting && WndQuickBag::bag_ != nullptr) {
			const int idx = Dungeon::quickslot.getSlot(
			    spd::Ref<items::Item>(spd::Ref<items::Item>(),
			                          WndQuickBag::bag_));
			if (idx != -1) {
				ui::QuickSlotButton::useTargeting(idx);
				WndQuickBag::bag_->quickUseItem = item_;
			}
		}
	}

	bool onLongClick() override {
		// Java: Game.scene().addToFront(new WndUseItem(WndQuickBag.this,
		//                                             item)).
		showWindow(spd::makeRef<WndUseItem>(owner_, item_));
		return true;
	}

	std::string hoverText() override {
		return std::string();  // Java returns null: no tooltips here
	}

private:
	WndQuickBag* owner_;
	spd::Ref<items::Item> item_;
};

WndQuickBag::WndQuickBag(items::bags::Bag* bag)
    : ui::Window(0, 0, Chrome::get(Chrome::Type::TOAST_TR)) {
	if (WndBag::INSTANCE != nullptr) {
		WndBag::INSTANCE->hide();
	}
	WndBag::INSTANCE = this;

	bag_ = bag;

	float width = 0.0f;
	float height = 0.0f;
	const int maxWidth =
	    scenes::PixelScene::landscape() ? 240 : 135;
	int left = 0;
	int top = 10;

	std::vector<spd::Ref<items::Item>> items;

	spd::Ref<actors::hero::Hero> hero = Dungeon::hero;
	if (!hero) {
		// Java assumes a live hero; headless there is nothing to list.
	} else if (bag == nullptr) {
		for (actors::hero::Belongings::ItemIterator it = hero->belongings
		                                              .iterator();
		     it.hasNext();) {
			spd::Ref<items::Item> i = it.next();
			if (!i) continue;
			if (i->defaultAction().empty()) continue;
			if (i->isInstanceOf(
			        "com.shatteredpixel.shatteredpixeldungeon.items.bags."
			        "Bag")) {
				continue;
			}
			if (i->isInstanceOf(
			        "com.shatteredpixel.shatteredpixeldungeon.items."
			        "artifacts.Artifact") &&
			    !i->isEquipped(hero.get()) &&
			    (!i->isInstanceOf(
			         "com.shatteredpixel.shatteredpixeldungeon.items."
			         "artifacts.CloakOfShadows") ||
			     !hero->hasTalent(actors::hero::Talent::LIGHT_CLOAK)) &&
			    (!i->isInstanceOf(
			         "com.shatteredpixel.shatteredpixeldungeon.items."
			         "artifacts.HolyTome") ||
			     !hero->hasTalent(actors::hero::Talent::LIGHT_READING))) {
				continue;
			}
			items.push_back(i);
		}
	} else {
		for (items::bags::Bag::ItemIterator it = bag->iterator();
		     it.hasNext();) {
			spd::Ref<items::Item> i = it.next();
			if (!i) continue;
			if (i->defaultAction().empty()) continue;
			if (i->isInstanceOf(
			        "com.shatteredpixel.shatteredpixeldungeon.items.bags."
			        "Bag")) {
				continue;
			}
			if (i->isInstanceOf(
			        "com.shatteredpixel.shatteredpixeldungeon.items."
			        "artifacts.Artifact") &&
			    !i->isEquipped(hero.get())) {
				continue;
			}
			items.push_back(i);
		}
	}

	std::stable_sort(items.begin(), items.end(),
	                 [](const spd::Ref<items::Item>& a,
	                    const spd::Ref<items::Item>& b) {
		                 return quickBagComparator(*a, *b) < 0;
	                 });

	int btnWidth = 16;
	int btnHeight = 20;

	// Height of the toolbar and status pane, plus a little extra.
	const int targetHeight =
	    (scenes::PixelScene::uiCamera
	         ? scenes::PixelScene::uiCamera->height
	         : (watabou::noosa::Game::height)) -
	    100;
	const int perRow = (maxWidth + 1) / (btnWidth + 1);
	const int rows = perRow > 0
	                     ? static_cast<int>(std::ceil(
	                           static_cast<float>(items.size()) /
	                           static_cast<float>(perRow)))
	                     : 0;
	int expectedHeight = rows * btnHeight + (rows - 1);
	while (expectedHeight > targetHeight && btnHeight > 16) {
		btnHeight--;
		expectedHeight -= rows;
	}

	for (const spd::Ref<items::Item>& i : items) {
		spd::Ref<QuickBagSlot> slot = spd::makeRef<QuickBagSlot>(this, i);
		slot->init();
		slot->showExtraInfo(false);
		slot->setRect(static_cast<float>(left), static_cast<float>(top),
		              static_cast<float>(btnWidth),
		              static_cast<float>(btnHeight));
		add(slot);

		if (width < slot->right()) width = slot->right();
		if (height < slot->bottom()) height = slot->bottom();

		left += btnWidth + 1;

		if (left + btnWidth > maxWidth) {
			left = 0;
			top += btnHeight + 1;
		}
	}

	spd::Ref<watabou::noosa::BitmapText> txtTitle =
	    scenes::PixelScene::renderTextBlock(
	        messages::Messages::titleCase(
	            messages::Messages::get(&WND_QUICK_BAG, "title"))
	            .str(),
	        8);
	txtTitle->hardlight(TITLE_COLOR);
	if (txtTitle->widthScaled() > width) width = txtTitle->widthScaled();

	txtTitle->x = (width - txtTitle->widthScaled()) / 2.0f;
	txtTitle->y = (10.0f - txtTitle->heightScaled()) / 2.0f - 1.0f;
	scenes::PixelScene::align(txtTitle.get());
	add(txtTitle);

	resize(static_cast<int>(width), static_cast<int>(height));

	const int bottom = scenes::PixelScene::uiCamera
	                       ? scenes::PixelScene::uiCamera->height
	                       : watabou::noosa::Game::height;

	// Offset to be above the toolbar.
	offset(0, static_cast<int>(static_cast<float>(bottom) / 2.0f - 30.0f -
	                           height / 2.0f));
}

int WndQuickBag::quickBagComparator(items::Item& lhs,
                                    items::Item& rhs) {
	spd::Ref<actors::hero::Hero> hero = Dungeon::hero;
	const bool lhsEquipped = hero && lhs.isEquipped(hero.get());
	const bool rhsEquipped = hero && rhs.isEquipped(hero.get());

	if (lhsEquipped && !rhsEquipped) {
		return -1;
	} else if (!lhsEquipped && rhsEquipped) {
		return 1;
	}
	return items::Generator::order(lhs) - items::Generator::order(rhs);
}

void WndQuickBag::hide() {
	ui::Window::hide();
	if (WndBag::INSTANCE == this) {
		WndBag::INSTANCE = nullptr;
	}
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
