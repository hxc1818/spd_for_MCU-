// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.RightClickMenu.
// See RightClickMenu.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RightClickMenu.h"

#include <algorithm>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/InventoryPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemJournalButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/input/PointerEvent.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java's anonymous PointerArea in setup(). onSignal is not virtual in the
// port, so the hover-out behaviour lives in the virtual hover hook. The
// owning Ref in the menu keeps this alive until the menu is destroyed.
class RightClickMenu::MenuBlocker : public watabou::noosa::PointerArea {
public:
	MenuBlocker(RightClickMenu* owner, watabou::noosa::Visual* target)
	    : PointerArea(target), owner_(owner) {}

protected:
	void onHoverEnd(const spd::Ref<watabou::input::PointerEvent>&) override {
		if (owner_ == nullptr) return;
		RightClickMenu* owner = owner_;
		owner->destroy();
		owner->killAndErase();
	}

private:
	RightClickMenu* owner_;
};

// Java's anonymous ItemJournalButton in setup().
class RightClickMenu::JournalButton : public ItemJournalButton {
public:
	JournalButton(RightClickMenu* owner, spd::Ref<items::Item> itemArg)
	    : ItemJournalButton(std::move(itemArg), nullptr), owner_(owner) {}

protected:
	void onClick() override {
		// Java: RightClickMenu.this.destroy();
		//       GameScene.centerNextWndOnInvPane();
		//       super.onClick();
		// Reordered: destroy() drops the only owning reference to this
		// button, so the Java order would call a method on freed memory.
		ItemJournalButton::onClick();
		if (owner_ == nullptr) return;
		owner_->destroy();
		// Java: GameScene.centerNextWndOnInvPane();
		scenes::GameScene::centerNextWndOnInvPane();
		owner_->killAndErase();
	}

private:
	RightClickMenu* owner_;
};

// Java's anonymous RedButton in setup().
class RightClickMenu::ActionButton : public RedButton {
public:
	ActionButton(RightClickMenu* owner, const std::string& label, int index)
	    : RedButton(label, 6), owner_(owner), index_(index) {}

protected:
	void onClick() override {
		// Java: super.onClick();
		RedButton::onClick();

		if (owner_ == nullptr) return;

		if (owner_->hasChildOffset) {
			// Java: GameScene.nextWndOffset( owner_->childOffset );
			scenes::GameScene::nextWndOffset(owner_->childOffset);
		}
		if (owner_->item != nullptr) {
			owner_->item->execute(Dungeon::hero.get(),
			                      owner_->options_[static_cast<size_t>(index_)]);

			if (owner_->item->defaultAction().equals(
			        owner_->options_[static_cast<size_t>(index_)]) &&
			    owner_->item->usesTargeting) {
				InventoryPane::useTargeting();
			}
		}
		owner_->onSelect(index_);
		owner_->destroy();
		owner_->killAndErase();
	}

private:
	RightClickMenu* owner_;
	int index_;
};

// Java: public RightClickMenu( Item item ) (:59-67)
RightClickMenu::RightClickMenu(spd::Ref<items::Item> itemArg)
    : item(std::move(itemArg)) {
	spd::ArrayList<spd::String> actions = item->actions(Dungeon::hero.get());
	const spd::String defaultAction = item->defaultAction();
	if (actions.remove(defaultAction)) {
		actions.add(0, defaultAction);
	}
	// Java: String[] options = actions.toArray(new String[0]);
	std::vector<std::string> options;
	options.reserve(static_cast<size_t>(actions.size()));
	for (const spd::String& action : actions) {
		options.push_back(action.str());
	}

	setup(spd::makeRef<sprites::ItemSprite>(item.get()),
	      messages::Messages::titleCase(item->name()).str(), options);
}

// Java: public RightClickMenu( Image icon, String title, String... options )
// (:69-71)
RightClickMenu::RightClickMenu(spd::Ref<watabou::noosa::Image> iconArg,
                               const std::string& title,
                               const std::vector<std::string>& options) {
	setup(std::move(iconArg), title, options);
}

// Java: private void setup( Image icon, String title, String... options )
// (:73-149)
void RightClickMenu::setup(spd::Ref<watabou::noosa::Image> iconArg,
                           const std::string& title,
                           const std::vector<std::string>& options) {
	options_ = options;

	bg = Chrome::get(Chrome::Type::TOAST_TR_HEAVY);
	add(bg);

	icon = std::move(iconArg);
	add(icon);

	// Java: titleText = PixelScene.renderTextBlock(title, 6). The port's
	// PixelScene returns BitmapText, so the RenderedTextBlock is direct.
	titleText = spd::makeRef<RenderedTextBlock>(title, 6);
	titleText->maxWidth(50);
	titleText->hardlight(Window::TITLE_COLOR);
	add(titleText);

	separator = spd::makeRef<watabou::noosa::ColorBlock>(
	    1.0f, 1.0f, static_cast<int>(0xFF000000u));
	add(separator);

	blocker = spd::makeRef<MenuBlocker>(this, bg.get());
	add(blocker);

	// Java dereferences Dungeon.hero unguarded; outside a run the port
	// treats "no hero" as "not in the inventory" instead of crashing.
	if (item != nullptr && Dungeon::hero != nullptr &&
	    Dungeon::hero->belongings.contains(item.get())) {
		topRightButton = spd::makeRef<JournalButton>(this, item);
		// Java's constructor runs createChildren(); the port is two-phase.
		topRightButton->init();
		topRightButton->setSize(16.0f, 16.0f);
		add(topRightButton);
	}

	for (int i = 0; i < static_cast<int>(options.size()); i++) {
		auto button = spd::makeRef<ActionButton>(this, options[i], i);
		// Java's constructor runs createChildren(); the port is two-phase,
		// and text()/layout() below expect the label and background.
		button->init();
		if (item != nullptr) {
			if (item->defaultAction().equals(options[i])) {
				button->textColor(Window::TITLE_COLOR);
			}
			button->text(
			    item->actionName(options[i], Dungeon::hero.get()).str());
		}
		add(button);
		buttons.push_back(button);
	}
}

// Java: public void setChildWindowOffset( Point offset ) (:151-153)
void RightClickMenu::setChildWindowOffset(
    const watabou::utils::Point& offset) {
	childOffset.set(offset.x, offset.y);
	hasChildOffset = true;
}

// Java: public void onSelect( int index ) {} (:155)
void RightClickMenu::onSelect(int index) {
	(void)index;
}

std::string RightClickMenu::title() const {
	return titleText != nullptr ? titleText->text() : std::string();
}

const std::vector<std::string>& RightClickMenu::optionLabels() const {
	return options_;
}

// Java: @Override protected void layout() (:157-213)
void RightClickMenu::layout() {
	watabou::noosa::ui::Component::layout();

	float topHeight = std::max(icon->heightScaled(), titleText->height());
	if (topRightButton) {
		topHeight = std::max(topHeight, topRightButton->height());
	}

	height_ = 0.0f;
	height_ += static_cast<float>(bg->marginVer());
	height_ += topHeight;
	height_ += 2.0f;
	height_ += 13.0f * static_cast<float>(buttons.size());

	// Java uses bg.marginVer() for the width too -- a Java quirk, kept.
	width_ = icon->widthScaled() + 2.0f + titleText->width() +
	         static_cast<float>(bg->marginVer());
	if (topRightButton) {
		width_ += 2.0f + topRightButton->width();
	}
	for (const auto& button : buttons) {
		if (width_ < button->reqWidth() + static_cast<float>(bg->marginHor())) {
			width_ = button->reqWidth() +
			         static_cast<float>(bg->marginHor());
		}
	}

	watabou::noosa::Camera* cam = camera();
	if (cam != nullptr) {
		if (x_ + width_ > static_cast<float>(cam->width) + cam->scroll.x) {
			x_ -= (x_ + width_ -
			       (static_cast<float>(cam->width) + cam->scroll.x));
		}
		if (y_ + height_ > static_cast<float>(cam->height) + cam->scroll.y) {
			y_ -= (y_ + height_ -
			       (static_cast<float>(cam->height) + cam->scroll.y));
		}
	}

	bg->x = x_;
	bg->y = y_;

	icon->x = x_ + static_cast<float>(bg->marginLeft());
	icon->y = y_ + static_cast<float>(bg->marginTop()) +
	          (topHeight - icon->heightScaled()) / 2.0f;

	titleText->setPos(icon->x + icon->widthScaled() + 2.0f,
	                  y_ + static_cast<float>(bg->marginTop()) +
	                      (topHeight - titleText->height()) / 2.0f);

	if (topRightButton) {
		topRightButton->setPos(
		    titleText->right() + 2.0f,
		    y_ + static_cast<float>(bg->marginTop()) +
		        (topHeight - topRightButton->height()) / 2.0f);
	}

	separator->x = x_ + static_cast<float>(bg->marginLeft());
	separator->y = y_ + static_cast<float>(bg->marginTop()) + topHeight + 1.0f;
	separator->size(width_ - static_cast<float>(bg->marginHor()), 1.0f);

	float top = separator->y + 2.0f;
	for (const auto& button : buttons) {
		button->setRect(x_ + static_cast<float>(bg->marginLeft()), top,
		                width_ - static_cast<float>(bg->marginHor()), 12.0f);
		top = button->bottom() + 1.0f;
	}

	bg->size(width_, height_);
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
