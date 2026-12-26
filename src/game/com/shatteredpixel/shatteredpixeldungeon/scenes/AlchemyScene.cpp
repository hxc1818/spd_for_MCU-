// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.AlchemyScene (SPN v4.0.3),
// implementation. AlchemyScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/AlchemyScene.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EnergyCrystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/LiquidMetal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Recipe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/AlchemistsToolkit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/TrinketCatalyst.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Journal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ExitButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RadialMenu.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StatusPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndEnergizeItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndKeyBindings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMessage.h"
#include "game/com/watabou/input/ControllerHandler.h"
#include "game/com/watabou/input/GameAction.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/ui/Component.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

using watabou::noosa::Image;
using watabou::noosa::NinePatch;
using watabou::noosa::ui::Component;
using ui::IconButton;
using ui::ItemSlot;
using ui::RenderedTextBlock;

// Java: PixelScene.getCommonInsets(). The HAL has no system bars, cutouts or
// safe insets on the desktop/embedded targets, so every edge is 0.
watabou::utils::RectF commonInsets() {
	return watabou::utils::RectF(0, 0, 0, 0);
}

// Port of the helper half of PixelScene.renderTextBlock( text, size ): the
// RenderedTextBlock widget with Java's default zoom. PixelScene's C++ overload
// returns BitmapText, which lacks maxWidth()/bottom()/text(String).
spd::Ref<RenderedTextBlock> renderText(const std::string& str, int pxSize) {
	auto result = spd::makeRef<RenderedTextBlock>(str, pxSize);
	result->setPos(0, 0);
	result->zoom(PixelScene::defaultZoom);
	return result;
}

// Java: Messages.get(AlchemyScene.class, ...). The binary name and the
// superclass chain are all Messages needs (-fno-rtti); PixelScene declares no
// message class, so the chain stops here.
const messages::MessageClass ALCHEMY_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.AlchemyScene", nullptr};

// Java: Messages.get(Toolbar.class, ...). Toolbar declares no messageClass()
// seam in the port, so the binary name descriptor is repeated here.
const messages::MessageClass TOOLBAR = {
    "com.shatteredpixel.shatteredpixeldungeon.ui.Toolbar", nullptr};

// Java: Belongings.getAllSimilar(Item) (Belongings.java:315-329), which the
// ported Belongings does not declare. Same iterator, same lost-inventory
// filter, same identity exclusion.
spd::ArrayList<spd::Ref<items::Item>> getAllSimilar(
    actors::hero::Belongings& inventory, items::Item* similar) {
	spd::ArrayList<spd::Ref<items::Item>> result;
	const bool lostInvent = inventory.lostInventory();
	auto it = inventory.iterator();
	while (it.hasNext()) {
		spd::Ref<items::Item> item = it.next();
		if (item.get() != similar && similar->isSimilar(*item)) {
			if (!lostInvent || item->keptThroughLostInventory()) {
				result.add(item);
			}
		}
	}
	return result;
}

// The energy label, repeated at three Java sites (:410-413, :683-686,
// :859-862).
std::string energyLabel(
    const spd::Ref<items::artifacts::AlchemistsToolkit>& toolkit) {
	std::string text = messages::Messages::get(&ALCHEMY_SCENE, "energy").str() +
	                   " " + std::to_string(Dungeon::energy);
	if (toolkit != nullptr) {
		text += "+" + std::to_string(toolkit->availableEnergy());
	}
	return text;
}

// Java's two anonymous IconTitle subclasses in showIdentify() (:890-922): the
// real windows.IconTitle plus the fade-out / fade-in-then-out update modes.
class FadingIconTitle : public windows::IconTitle {
public:
	explicit FadingIconTitle(spd::Ref<items::Item> item)
	    : windows::IconTitle(std::move(item)) {}
	void setFadeOut() { mode_ = Mode::OUT; }
	// The newName subclass (:901-922): fade in, then fade out together with
	// the background patch.
	void setFadeInOut(spd::Ref<NinePatch> bg) {
		mode_ = Mode::IN_OUT;
		bg_ = std::move(bg);
		fading_ = false;
	}

	void update() override {
		windows::IconTitle::update();
		switch (mode_) {
		case Mode::NONE:
			break;
		case Mode::OUT:
			alpha(alpha() - watabou::noosa::Game::elapsed);
			if (alpha() <= 0) killAndErase();
			break;
		case Mode::IN_OUT:
			if (!fading_) {
				alpha(alpha() + watabou::noosa::Game::elapsed);
				if (alpha() >= 1) fading_ = true;
			} else {
				alpha(alpha() - watabou::noosa::Game::elapsed);
				if (bg_ != nullptr) bg_->alpha(alpha());
				if (alpha() <= 0) {
					killAndErase();
					if (bg_ != nullptr) bg_->killAndErase();
				}
			}
			break;
		}
	}

private:
	enum class Mode { NONE, OUT, IN_OUT };

	Mode mode_ = Mode::NONE;
	bool fading_ = false;
	spd::Ref<NinePatch> bg_;
};

// Java's anonymous ExitButton subclass (:140-145): the real ui.ExitButton,
// switching to GameScene instead of TitleScene. Java's onClick does not call
// super.
class AlchemyExitButton : public ui::ExitButton {
protected:
	void onClick() override {
		watabou::noosa::Game::switchScene(GameScene::createScene);
	}
};

// Java's anonymous IconButton subclasses: the callback fields replace the
// overridden onClick()/keyAction()/hoverText().
class CallbackIconButton : public IconButton {
public:
	explicit CallbackIconButton(spd::Ref<Image> icon)
	    : IconButton(std::move(icon)) {}

	std::function<void()> onClickCallback;
	std::function<watabou::input::GameAction()> keyActionCallback;
	std::function<std::string()> hoverTextCallback;

protected:
	void onClick() override {
		IconButton::onClick();
		if (onClickCallback) onClickCallback();
	}
	watabou::input::GameAction keyAction() override {
		if (keyActionCallback) return keyActionCallback();
		return IconButton::keyAction();
	}
	std::string hoverText() override {
		if (hoverTextCallback) return hoverTextCallback();
		return IconButton::hoverText();
	}
};

// Java's anonymous RedButton in CombineButton.
class CallbackRedButton : public ui::RedButton {
public:
	explicit CallbackRedButton(const std::string& label)
	    : ui::RedButton(label) {}

	std::function<void()> onClickCallback;
	std::function<watabou::input::GameAction()> keyActionCallback;
	std::function<std::string()> hoverTextCallback;

protected:
	void onClick() override {
		ui::RedButton::onClick();
		if (onClickCallback) onClickCallback();
	}
	watabou::input::GameAction keyAction() override {
		if (keyActionCallback) return keyActionCallback();
		return ui::RedButton::keyAction();
	}
	std::string hoverText() override {
		if (hoverTextCallback) return hoverTextCallback();
		return ui::RedButton::hoverText();
	}
};

// Java's anonymous RadialMenu subclasses: the callback field replaces the
// overridden onSelect().
class CallbackRadialMenu : public ui::RadialMenu {
public:
	CallbackRadialMenu(const std::string& title, const std::string& desc,
	                   const std::vector<std::string>& texts,
	                   const std::vector<spd::Ref<Image>>& icons,
	                   std::function<void(int, bool)> callback)
	    : RadialMenu(title, desc, texts, icons),
	      callback_(std::move(callback)) {}

	void onSelect(int idx, bool alt) override {
		ui::RadialMenu::onSelect(idx, alt);
		if (callback_) callback_(idx, alt);
	}

private:
	std::function<void(int, bool)> callback_;
};

// Java's anonymous StyledButton (:470-510): keyAction JOURNAL and the guide
// title hover text, which the create() factory cannot express.
class GuideButton : public ui::StyledButton {
public:
	GuideButton()
	    : StyledButton(Chrome::Type::TOAST_TR,
	                   messages::Messages::get(&ALCHEMY_SCENE, "guide").str()) {
	}

	watabou::input::GameAction keyAction() override {
		return SPDAction::JOURNAL();
	}

	std::string hoverText() override {
		return messages::Messages::titleCase(
		           journal::Document::title(journal::Document::ALCHEMY_GUIDE))
		    .str();
	}
};

// Java's OutputSlot ItemSlot (:1157-1164): opens WndInfoItem on click.
class OutputItemSlot : public ItemSlot {
public:
	explicit OutputItemSlot(AlchemyScene& scene) : scene_(scene) {}

protected:
	void onClick() override {
		ItemSlot::onClick();
		if (visible && item_ != nullptr && !item_->trueName().empty()) {
			scene_.addToFront(spd::makeRef<windows::WndInfoItem>(item_));
		}
	}

private:
	AlchemyScene& scene_;
};

}  // namespace

// ---------------------------------------------------------------------------
// AlchemyScene::ItemSelectorImpl (Java's itemSelector field, :545-575).
// ---------------------------------------------------------------------------
class AlchemyScene::ItemSelectorImpl : public windows::WndBag::ItemSelector {
public:
	explicit ItemSelectorImpl(AlchemyScene& scene) : scene_(scene) {}

	std::string textPrompt() override {
		return messages::Messages::get(&ALCHEMY_SCENE, "select").str();
	}

	bool itemSelectable(spd::Ref<items::Item> item) override {
		return items::Recipe::usableInRecipe(*item);
	}

	void onSelect(spd::Ref<items::Item> item) override {
		scene_.selectItem(std::move(item));
	}

private:
	AlchemyScene& scene_;
};

// ---------------------------------------------------------------------------
// AlchemyScene::InvSelectorButton (Java's anonymous Button, :229-315).
// ---------------------------------------------------------------------------
class AlchemyScene::InvSelectorButton : public ui::Button {
public:
	explicit InvSelectorButton(AlchemyScene& scene) : scene_(scene) {}

protected:
	void onClick() override {
		ui::Button::onClick();
		if (Dungeon::hero == nullptr) return;

		// Java: ArrayList<Bag> bags = Dungeon.hero.belongings.getBags();
		const std::vector<items::bags::Bag*> bags =
		    Dungeon::hero->belongings.getBags();

		std::vector<std::string> names;
		std::vector<spd::Ref<Image>> images;
		for (items::bags::Bag* bag : bags) {
			names.push_back(messages::Messages::titleCase(bag->name()).str());
			images.push_back(spd::makeRef<sprites::ItemSprite>(
			    static_cast<items::Item*>(bag)));
		}

		std::string info;
		if (watabou::input::ControllerHandler::controllerActive) {
			info += watabou::input::KeyBindings::getKeyName(
			            watabou::input::KeyBindings::getFirstKeyForAction(
			                watabou::input::GameAction::leftClick(), true)) +
			        ": " +
			        messages::Messages::get(&TOOLBAR, "container_select").str() +
			        "\n";
			info += watabou::input::KeyBindings::getKeyName(
			            watabou::input::KeyBindings::getFirstKeyForAction(
			                watabou::input::GameAction::back(), true)) +
			        ": " +
			        messages::Messages::get(&TOOLBAR, "container_cancel").str();
		} else {
			info += messages::Messages::get(
			            windows::WndKeyBindings::staticMessageClass(),
			            SPDAction::LEFT_CLICK().name())
			            .str() +
			        ": " +
			        messages::Messages::get(&TOOLBAR, "container_select").str() +
			        "\n";
			info += watabou::input::KeyBindings::getKeyName(
			            watabou::input::KeyBindings::getFirstKeyForAction(
			                watabou::input::GameAction::back(), false)) +
			        ": " +
			        messages::Messages::get(&TOOLBAR, "container_cancel").str();
		}

		scene_.addToFront(spd::makeRef<CallbackRadialMenu>(
		    messages::Messages::get(&TOOLBAR, "container_prompt").str(), info,
		    names, images,
		    [this, bags](int idx, bool) { onBagSelected(bags, idx); }));
	}

	watabou::input::GameAction keyAction() override {
		return SPDAction::INVENTORY_SELECTOR();
	}

private:
	// Java's first RadialMenu.onSelect (:251-307).
	void onBagSelected(const std::vector<items::bags::Bag*>& bags, int idx) {
		if (idx < 0 || idx >= static_cast<int>(bags.size())) {
			// Java's ArrayList.get throws ArrayIndexOutOfBoundsException.
			spd::throwJavaException("ArrayIndexOutOfBoundsException",
			                        "AlchemyScene::InvSelectorButton bag=%d",
			                        idx);
		}
		items::bags::Bag* bag = bags[static_cast<size_t>(idx)];
		// Java: ArrayList<Item> items = (ArrayList<Item>) bag.items.clone();
		spd::ArrayList<spd::Ref<items::Item>> items = bag->items;

		for (const spd::Ref<items::Item>& i : bag->items) {
			if (Dungeon::hero != nullptr &&
			    Dungeon::hero->belongings.lostInventory() &&
			    !i->keptThroughLostInventory()) {
				items.remove(i);
			}
			if (!items::Recipe::usableInRecipe(*i)) items.remove(i);
		}

		if (items.isEmpty()) {
			scene_.addToFront(spd::makeRef<windows::WndMessage>(
			    messages::Messages::get(&ALCHEMY_SCENE, "no_items").str()));
			return;
		}

		std::vector<std::string> itemNames;
		std::vector<spd::Ref<Image>> itemIcons;
		for (const spd::Ref<items::Item>& i : items) {
			itemNames.push_back(
			    messages::Messages::titleCase(i->name()).str());
			itemIcons.push_back(spd::makeRef<sprites::ItemSprite>(i.get()));
		}

		std::string info;
		if (watabou::input::ControllerHandler::controllerActive) {
			info += watabou::input::KeyBindings::getKeyName(
			            watabou::input::KeyBindings::getFirstKeyForAction(
			                watabou::input::GameAction::leftClick(), true)) +
			        ": " + messages::Messages::get(&TOOLBAR, "item_select").str() +
			        "\n";
			info += watabou::input::KeyBindings::getKeyName(
			            watabou::input::KeyBindings::getFirstKeyForAction(
			                watabou::input::GameAction::back(), true)) +
			        ": " + messages::Messages::get(&TOOLBAR, "item_cancel").str();
		} else {
			info += messages::Messages::get(
			            windows::WndKeyBindings::staticMessageClass(),
			            SPDAction::LEFT_CLICK().name())
			            .str() +
			        ": " + messages::Messages::get(&TOOLBAR, "item_select").str() +
			        "\n";
			info += watabou::input::KeyBindings::getKeyName(
			            watabou::input::KeyBindings::getFirstKeyForAction(
			                watabou::input::GameAction::back(), false)) +
			        ": " + messages::Messages::get(&TOOLBAR, "item_cancel").str();
		}

		scene_.addToFront(spd::makeRef<CallbackRadialMenu>(
		    messages::Messages::get(&TOOLBAR, "item_prompt").str(), info,
		    itemNames, itemIcons,
		    [this, items](int idx2, bool) {
			    if (idx2 < 0 || idx2 >= static_cast<int>(items.size())) {
				    spd::throwJavaException(
				        "ArrayIndexOutOfBoundsException",
				        "AlchemyScene::InvSelectorButton item=%d", idx2);
			    }
			    scene_.selectItem(items.get(idx2));
		    }));
	}

	AlchemyScene& scene_;
};

// ---------------------------------------------------------------------------
// AlchemyScene::InputButton (Java :954-1059).
// ---------------------------------------------------------------------------
class AlchemyScene::InputButton : public Component {
public:
	explicit InputButton(AlchemyScene& scene) : scene_(scene) {}

	// Java: public Item item() / public void item( Item item ).
	spd::Ref<items::Item> item() const { return item_; }
	void item(spd::Ref<items::Item> value);
	// Port-only: the enclosing scene refreshes the slot label after a craft;
	// C++ has no outer-class access to a nested class's private members.
	void updateSlotText();

protected:
	void createChildren() override;
	void layout() override;

private:
	// Java's anonymous ItemSlot (:968-1031).
	class Slot;

	AlchemyScene& scene_;
	// Java: protected NinePatch bg; protected ItemSlot slot;
	spd::Ref<NinePatch> bg;
	spd::Ref<Slot> slot;
	// Java: private Item item = null;
	spd::Ref<items::Item> item_;
};

class AlchemyScene::InputButton::Slot : public ItemSlot {
public:
	explicit Slot(InputButton& owner) : owner_(owner) {}

protected:
	void onPointerDown() override {
		ItemSlot::onPointerDown();
		if (owner_.bg != nullptr) owner_.bg->brightness(1.2f);
		// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK ).
		watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK);
	}
	void onPointerUp() override {
		ItemSlot::onPointerUp();
		if (owner_.bg != nullptr) owner_.bg->resetColor();
	}
	void onClick() override {
		ItemSlot::onClick();
		spd::Ref<items::Item> it = owner_.item_;
		if (it != nullptr) {
			if (!it->collect()) {
				if (Dungeon::level != nullptr && Dungeon::hero != nullptr) {
					Dungeon::level->drop(it, Dungeon::hero->pos);
				}
			}
			owner_.item(nullptr);
			owner_.scene_.updateState();
		}
		owner_.scene_.openItemSelector();
	}
	bool onLongClick() override {
		if (owner_.item_ != nullptr) {
			owner_.scene_.addToFront(
			    spd::makeRef<windows::WndInfoItem>(owner_.item_));
			return true;
		}
		return false;
	}
	watabou::input::GameAction keyAction() override {
		// only the first empty button accepts key input
		for (const spd::Ref<InputButton>& i : inputs) {
			if (i != nullptr &&
			    (i->item_ == nullptr ||
			     i->item_->isInstanceOf(
			         "com.shatteredpixel.shatteredpixeldungeon.windows."
			         "WndBag$Placeholder"))) {
				if (i.get() == &owner_) {
					return SPDAction::INVENTORY();
				} else {
					return ItemSlot::keyAction();
				}
			}
		}
		return ItemSlot::keyAction();
	}
	std::string hoverText() override {
		if (owner_.item_ == nullptr) {
			return messages::Messages::get(&ALCHEMY_SCENE, "add").str();
		}
		return ItemSlot::hoverText();
	}
	watabou::input::GameAction secondaryTooltipAction() override {
		return SPDAction::INVENTORY_SELECTOR();
	}

private:
	InputButton& owner_;
};

void AlchemyScene::InputButton::createChildren() {
	Component::createChildren();

	bg = Chrome::get(Chrome::Type::RED_BUTTON);
	add(bg);

	slot = spd::makeRef<Slot>(*this);
	slot->init();
	slot->enable(true);
	add(slot);
}

void AlchemyScene::InputButton::layout() {
	Component::layout();

	if (bg != nullptr) {
		bg->x = x_;
		bg->y = y_;
		bg->size(width_, height_);
	}
	if (slot != nullptr) {
		slot->setRect(x_ + 2, y_ + 2, width_ - 4, height_ - 4);
	}
}

void AlchemyScene::InputButton::item(spd::Ref<items::Item> value) {
	if (value == nullptr) {
		item_ = nullptr;
		// Java: slot.item( new WndBag.Placeholder( SOMETHING ) ).
		if (slot != nullptr) {
			slot->item(spd::makeRef<windows::WndBag::Placeholder>(
			    sprites::ItemSpriteSheet::SOMETHING));
		}
	} else {
		item_ = value;
		if (slot != nullptr) slot->item(item_);
	}
}

void AlchemyScene::InputButton::updateSlotText() {
	if (slot != nullptr) slot->updateText();
}

// ---------------------------------------------------------------------------
// AlchemyScene::CombineButton (Java :1061-1144).
// ---------------------------------------------------------------------------
class AlchemyScene::CombineButton : public Component {
public:
	CombineButton(AlchemyScene& scene, int slot) : scene_(scene), slot(slot) {}

	// Java: public void enable( boolean enabled ) / enable( boolean, int cost )
	void enable(bool enabled);
	void enable(bool enabled, int cost);

protected:
	void createChildren() override;
	void layout() override;

private:
	AlchemyScene& scene_;
	// Java: protected int slot;
	int slot;
	// Java: protected RedButton button; protected RenderedTextBlock costText;
	spd::Ref<ui::RedButton> button;
	spd::Ref<RenderedTextBlock> costText;
};

void AlchemyScene::CombineButton::createChildren() {
	Component::createChildren();

	auto btn = spd::makeRef<CallbackRedButton>("");
	btn->onClickCallback = [this]() { scene_.combine(slot); };
	btn->keyActionCallback = [this]() {
		if (slot == 0 && combines[1] != nullptr && !combines[1]->active &&
		    combines[2] != nullptr && !combines[2]->active) {
			return SPDAction::TAG_LOOT();
		}
		return watabou::input::GameAction::none();
	};
	btn->hoverTextCallback = []() {
		return messages::Messages::get(&ALCHEMY_SCENE, "craft").str();
	};
	// Java: button.icon( Icons.get( Icons.ARROW ) ).
	// init() builds StyledButton's bg chrome; calling icon() before init()
	// places the arrow behind bg and hides it.
	btn->init();
	btn->icon(ui::get(ui::Icons::ARROW));
	button = btn;
	add(button);

	costText = renderText("", 6);
	add(costText);
}

void AlchemyScene::CombineButton::layout() {
	Component::layout();

	if (button != nullptr) button->setRect(x_, y_, width(), height());

	if (costText != nullptr) {
		costText->setPos(left() + (width() - costText->width()) / 2,
		                 top() - costText->height());
	}
}

void AlchemyScene::CombineButton::enable(bool enabled) {
	enable(enabled, 0);
}

void AlchemyScene::CombineButton::enable(bool enabled, int cost) {
	button->enable(enabled);
	if (enabled) {
		if (button->icon() != nullptr) button->icon()->tint(1, 1, 0, 1);
		button->alpha(1.0f);
		costText->hardlight(0x44CCFF);
	} else {
		if (button->icon() != nullptr) button->icon()->color(0, 0, 0);
		button->alpha(0.6f);
		costText->hardlight(0xFF0000);
	}

	if (cost == 0) {
		costText->visible = false;
	} else {
		costText->visible = true;
		costText->text(messages::Messages::get(&ALCHEMY_SCENE, "energy").str() +
		               " " + std::to_string(cost));
	}

	layout();
	active = enabled;
}

// ---------------------------------------------------------------------------
// AlchemyScene::OutputSlot (Java :1146-1184).
// ---------------------------------------------------------------------------
class AlchemyScene::OutputSlot : public Component {
public:
	explicit OutputSlot(AlchemyScene& scene) : scene_(scene) {}

	// Java: public void item( Item item )
	void item(spd::Ref<items::Item> item) {
		if (slot != nullptr) slot->item(std::move(item));
	}

protected:
	void createChildren() override {
		Component::createChildren();

		bg = Chrome::get(Chrome::Type::TOAST_TR);
		add(bg);

		slot = spd::makeRef<OutputItemSlot>(scene_);
		slot->init();
		slot->item(nullptr);
		add(slot);
	}

	void layout() override {
		Component::layout();

		if (bg != nullptr) {
			bg->x = x_;
			bg->y = y_;
			bg->size(width(), height());
		}
		if (slot != nullptr) {
			slot->setRect(x_ + 2, y_ + 2, width() - 4, height() - 4);
		}
	}

private:
	AlchemyScene& scene_;
	// Java: protected NinePatch bg; protected ItemSlot slot;
	spd::Ref<NinePatch> bg;
	spd::Ref<ItemSlot> slot;
};

// ---------------------------------------------------------------------------
// AlchemyScene::EnergyAddButton (Java :429-460).
// ---------------------------------------------------------------------------
class AlchemyScene::EnergyAddButton : public IconButton {
public:
	explicit EnergyAddButton(AlchemyScene& scene)
	    : IconButton(ui::get(ui::Icons::PLUS)), scene_(scene) {}

	void update() override {
		IconButton::update();
		if (scene_.energyAddBlinking) {
			time_ += watabou::noosa::Game::elapsed;
			icon_->brightness(
			    0.5f + std::fabs(static_cast<float>(
			               std::cos(ui::StatusPane::FLASH_RATE * time_))));
		} else {
			if (time_ > 0) icon_->resetColor();
			time_ = 0;
		}
	}

protected:
	void onClick() override {
		IconButton::onClick();
		// Java: WndEnergizeItem.openItemSelector();
		windows::WndEnergizeItem::openItemSelector();
	}

	watabou::input::GameAction keyAction() override {
		return SPDAction::TAG_ACTION();
	}

	std::string hoverText() override {
		return messages::Messages::get(&ALCHEMY_SCENE, "energize").str();
	}

private:
	AlchemyScene& scene_;
	float time_ = 0.0f;
};

// ---------------------------------------------------------------------------
// AlchemyScene
// ---------------------------------------------------------------------------

spd::Ref<watabou::noosa::Scene> AlchemyScene::createScene() {
	return spd::makeRef<AlchemyScene>();
}

// Java: public void create() (:118-532).
void AlchemyScene::create() {
	PixelScene::create();

	// Java instance initializer (:114-116).
	inGameScene = true;
	// The no-RTTI stand-in for `instanceof AlchemyScene` at other call sites.
	instance = this;

	// Java's field initializer (:545): the selector is shared by the bag
	// window and the radial menu's item insertion.
	itemSelector = spd::makeRef<ItemSelectorImpl>(*this);

	int w = watabou::noosa::Camera::main->width;
	int h = watabou::noosa::Camera::main->height;
	const watabou::utils::RectF insets = commonInsets();

	// Java: water = new SkinnedBlock( w, h, Dungeon.level.waterTex() );
	//       water.autoAdjust = true;
	// Level::waterTex() is the asset path string in the port; Texture::get
	// resolves it through the HAL loader (null when the level has no water or
	// the asset is missing, which draws nothing).
	spd::Ref<watabou::noosa::Texture> waterTex;
	if (Dungeon::level != nullptr && Dungeon::level->waterTex() != nullptr) {
		waterTex = watabou::noosa::Texture::get(Dungeon::level->waterTex());
	}
	water = spd::makeRef<watabou::noosa::SkinnedBlock>(
	    static_cast<float>(w), static_cast<float>(h), waterTex);
	water->autoAdjust = true;
	add(water);

	// Java: Image im = new Image( TextureCache.createGradient(0x66000000,
	//         0x88000000, 0xAA000000, 0xCC000000, 0xFF000000) );
	//       im.angle = 90; im.x = w; im.scale.x = h/5f; im.scale.y = w;
	// createGradient filters LINEAR (TextureCache:73), so the stretched and
	// rotated 5 x 1 ramp interpolates between the five stops like the GL
	// original; the port builds the same ramp as a Bitmap.
	auto gradientBmp = spd::makeRef<watabou::noosa::Bitmap>(5, 1);
	gradientBmp->set(0, 0, 0x66000000u);
	gradientBmp->set(1, 0, 0x88000000u);
	gradientBmp->set(2, 0, 0xAA000000u);
	gradientBmp->set(3, 0, 0xCC000000u);
	gradientBmp->set(4, 0, 0xFF000000u);
	auto gradientTex = spd::makeRef<watabou::noosa::Texture>(gradientBmp);
	gradientTex->filter(watabou::noosa::Texture::Filter::LINEAR);
	auto im = spd::makeRef<Image>(gradientTex);
	im->angle = 90;
	im->x = static_cast<float>(w);
	im->scale.x = static_cast<float>(h) / 5.0f;
	im->scale.y = static_cast<float>(w);
	add(im);

	w -= static_cast<int>(insets.left + insets.right);
	h -= static_cast<int>(insets.top + insets.bottom);

	// Java: ExitButton btnExit = new ExitButton(){ onClick -> GameScene }.
	// ExitButton's constructor already runs init().
	auto btnExit = spd::makeRef<AlchemyExitButton>();
	btnExit->setRect(insets.left + w - btnExit->width(), insets.top,
	                 btnExit->width(), btnExit->height());
	add(btnExit);

	bubbleEmitter = spd::makeRef<watabou::noosa::particles::Emitter>();
	add(bubbleEmitter);

	lowerBubbles = spd::makeRef<watabou::noosa::particles::Emitter>();
	add(lowerBubbles);

	auto title = spd::makeRef<windows::IconTitle>(
	    ui::get(ui::Icons::ALCHEMY),
	    messages::Messages::get(&ALCHEMY_SCENE, "title").str());
	title->setSize(200, 0);
	title->setPos(insets.left + (w - title->reqWidth()) / 2.0f,
	              insets.top + (20 - title->height()) / 2.0f);
	align(title.get());
	add(title);

	int pw = std::min(50 + w / 2, 150);
	int left = static_cast<int>(insets.left) + (w - pw) / 2;

	centerW = left + pw / 2;

	int pos = static_cast<int>(insets.top) + (h - 120) / 2;

	if (splitAlchGuide && w >= 300 && h >= MIN_HEIGHT_FULL) {
		pw = std::min(150, w / 2);
		left = (w / 2 - pw);
		centerW = left + pw / 2;

		auto guideBG = Chrome::get(Chrome::Type::TOAST);
		guideBG->size(
		    126 + guideBG->marginHor(),
		    std::min(static_cast<float>(watabou::noosa::Camera::main->height - 18),
		             191 + static_cast<float>(guideBG->marginVer())));
		guideBG->y =
		    std::max(17.0f, insets.top + (h - guideBG->height) / 2.0f);
		guideBG->x = insets.left + w - left - guideBG->width;
		add(guideBG);

		// Java: alchGuide = new WndJournal.AlchemyTab(); add(alchGuide);
		//       alchGuide.setRect( ... ).
		alchGuide = windows::WndJournal::createSceneTab(
		    *this, 3, guideBG->x + guideBG->marginLeft(),
		    guideBG->y + guideBG->marginTop(),
		    guideBG->width - guideBG->marginHor(),
		    guideBG->height - guideBG->marginVer());
	} else {
		splitAlchGuide = false;
	}

	auto desc = renderText(
	    messages::Messages::get(&ALCHEMY_SCENE, "text").str(), 6);
	desc->maxWidth(pw);
	desc->setPos(left + (pw - desc->width()) / 2, static_cast<float>(pos));
	add(desc);

	pos = static_cast<int>(pos + desc->height() + 6);

	auto inputBG = Chrome::get(Chrome::Type::TOAST_TR);
	inputBG->x = left + 6;
	inputBG->y = static_cast<float>(pos);
	inputBG->size(BTN_SIZE + 8, 3 * BTN_SIZE + 4 + 8);
	add(inputBG);

	pos += 4;

	for (int i = 0; i < static_cast<int>(inputs.size()); i++) {
		if (inputs[static_cast<size_t>(i)] == nullptr) {
			inputs[static_cast<size_t>(i)] =
			    spd::makeRef<InputButton>(*this);
		} else {
			// in case the scene was reset without calling destroy()
			spd::Ref<items::Item> item =
			    inputs[static_cast<size_t>(i)]->item();
			inputs[static_cast<size_t>(i)] =
			    spd::makeRef<InputButton>(*this);
			if (item != nullptr) {
				inputs[static_cast<size_t>(i)]->item(item);
			}
		}
		inputs[static_cast<size_t>(i)]->init();
		inputs[static_cast<size_t>(i)]->setRect(left + 10, static_cast<float>(pos),
		                                       BTN_SIZE, BTN_SIZE);
		add(inputs[static_cast<size_t>(i)]);
		pos += BTN_SIZE + 2;
	}

	auto invSelector = spd::makeRef<InvSelectorButton>(*this);
	invSelector->init();
	add(invSelector);

	auto cancelBtn = spd::makeRef<CallbackIconButton>(ui::get(ui::Icons::CLOSE));
	cancel = cancelBtn;
	cancelBtn->onClickCallback = [this]() {
		clearSlots();
		updateState();
	};
	cancelBtn->keyActionCallback = []() { return SPDAction::BACK(); };
	cancelBtn->hoverTextCallback = []() {
		return messages::Messages::get(&ALCHEMY_SCENE, "cancel").str();
	};
	cancelBtn->init();
	cancelBtn->setRect(left + 8, static_cast<float>(pos + 2), 16, 16);
	cancelBtn->enable(false);
	add(cancel);

	auto repeatBtn =
	    spd::makeRef<CallbackIconButton>(ui::get(ui::Icons::REPEAT));
	repeat = repeatBtn;
	repeatBtn->onClickCallback = [this]() {
		if (lastRecipe != nullptr && Dungeon::hero != nullptr) {
			populate(lastIngredients, Dungeon::hero->belongings);
		}
	};
	repeatBtn->keyActionCallback = []() { return SPDAction::TAG_RESUME(); };
	repeatBtn->hoverTextCallback = []() {
		return messages::Messages::get(&ALCHEMY_SCENE, "repeat").str();
	};
	repeatBtn->init();
	repeatBtn->setRect(left + 24, static_cast<float>(pos + 2), 16, 16);
	repeatBtn->enable(false);
	add(repeat);

	lastIngredients.clear();
	lastRecipe = nullptr;

	for (int i = 0; i < static_cast<int>(inputs.size()); i++) {
		auto combo = spd::makeRef<CombineButton>(*this, i);
		combo->init();
		combines[static_cast<size_t>(i)] = combo;
		combines[static_cast<size_t>(i)]->enable(false);

		auto output = spd::makeRef<OutputSlot>(*this);
		output->init();
		outputs[static_cast<size_t>(i)] = output;
		outputs[static_cast<size_t>(i)]->item(nullptr);

		if (i == 0) {
			// first ones are always visible
			combines[static_cast<size_t>(i)]->setRect(
			    left + (pw - 30) / 2.0f, inputs[1]->top() + 5, 30,
			    inputs[1]->height() - 10);
			outputs[static_cast<size_t>(i)]->setRect(
			    left + pw - BTN_SIZE - 10, inputs[1]->top(), BTN_SIZE,
			    BTN_SIZE);
		} else {
			combines[static_cast<size_t>(i)]->visible = false;
			outputs[static_cast<size_t>(i)]->visible = false;
		}

		add(combines[static_cast<size_t>(i)]);
		add(outputs[static_cast<size_t>(i)]);
	}

	smokeEmitter = spd::makeRef<watabou::noosa::particles::Emitter>();
	smokeEmitter->pos(outputs[0]->left() + (BTN_SIZE - 16) / 2.0f,
	                  outputs[0]->top() + (BTN_SIZE - 16) / 2.0f, 16, 16);
	smokeEmitter->autoKill = false;
	add(smokeEmitter);

	pos += 10;

	if (watabou::noosa::Camera::main->height >= 280) {
		// last elements get centered even with a split alch guide UI, as long
		// as there's enough height
		centerW = static_cast<int>(insets.left) + w / 2;
	}

	bubbleEmitter->pos(0, 0, static_cast<float>(2 * centerW),
	                   static_cast<float>(watabou::noosa::Camera::main->height));
	bubbleEmitter->autoKill = false;

	lowerBubbles->pos(0, static_cast<float>(pos), static_cast<float>(2 * centerW),
	                  static_cast<float>(std::max<int32_t>(0, h - pos)));
	lowerBubbles->autoKill = false;
	// Java: lowerBubbles.pour( Speck.factory( Speck.BUBBLE ), 0.1f )
	lowerBubbles->pour(effects::Speck::factory(effects::Speck::BUBBLE), 0.1f);

	energyLeft = renderText(energyLabel(toolkit), 9);
	energyLeft->setPos(centerW - energyLeft->width() / 2,
	                   insets.top + h - 8 - energyLeft->height());
	energyLeft->hardlight(0x44CCFF);
	add(energyLeft);

	energyIcon = spd::makeRef<sprites::ItemSprite>(
	    toolkit != nullptr ? sprites::ItemSpriteSheet::ARTIFACT_TOOLKIT
	                       : sprites::ItemSpriteSheet::ENERGY);
	energyIcon->x = energyLeft->left() - energyIcon->width;
	energyIcon->y =
	    energyLeft->top() - (energyIcon->height - energyLeft->height()) / 2;
	align(energyIcon.get());
	add(energyIcon);

	auto energyAddBtn = spd::makeRef<EnergyAddButton>(*this);
	energyAddBtn->init();
	energyAdd = energyAddBtn;
	energyAdd->setRect(energyLeft->right(),
	                   energyLeft->top() - (16 - energyLeft->height()) / 2, 16,
	                   16);
	align(energyAdd.get());
	add(energyAdd);

	sparkEmitter = spd::makeRef<watabou::noosa::particles::Emitter>();
	sparkEmitter->pos(energyLeft->left(), energyLeft->top(),
	                  energyLeft->width(), energyLeft->height());
	sparkEmitter->autoKill = false;
	add(sparkEmitter);

	auto btnGuide = spd::makeRef<GuideButton>();
	btnGuide->init();
	btnGuide->setOnClick([this]() {
		if (watabou::noosa::Camera::main->width >= 300 &&
		    watabou::noosa::Camera::main->height >= MIN_HEIGHT_FULL) {
			splitAlchGuide = !splitAlchGuide;
			ShatteredPixelDungeon::seamlessResetScene();
		} else {
			clearSlots();
			updateState();

			int ww;
			int hh;
			if (landscape()) {
				ww = windows::WndJournal::WIDTH_L;
				hh = windows::WndJournal::HEIGHT_L + 8;
			} else {
				ww = windows::WndJournal::WIDTH_P;
				hh = windows::WndJournal::HEIGHT_P + 10;
			}
			auto wnd = spd::makeRef<ui::Window>(ww, hh);
			windows::WndJournal::createSceneTab(
			    *wnd, 3, 0, 0, static_cast<float>(ww),
			    static_cast<float>(hh));
			addToFront(wnd);
		}
	});
	btnGuide->icon(spd::makeRef<sprites::ItemSprite>(
	    sprites::ItemSpriteSheet::ALCH_PAGE));
	btnGuide->setSize(btnGuide->reqWidth() + 4, 18);
	btnGuide->setPos(centerW - btnGuide->width() / 2.0f,
	                 energyAdd->top() - btnGuide->height() - 2);
	align(btnGuide.get());
	add(btnGuide);

	if (Dungeon::hero != nullptr) {
		const char* cataName =
		    items::trinkets::TrinketCatalyst::staticMessageClass()->name;
		spd::Ref<items::Item> cataItem =
		    Dungeon::hero->belongings.getItem(cataName);
		if (cataItem != nullptr && cataItem->isInstanceOf(cataName)) {
			// isInstanceOf guarantees the exact class here: the only subclass
			// of TrinketCatalyst in the Java tree is its own RandomTrinket,
			// which is an Item, not a TrinketCatalyst.
			auto cata = std::static_pointer_cast<items::trinkets::TrinketCatalyst>(
			    cataItem);
			if (cata->hasRolledTrinkets()) {
				addToFront(
				    spd::makeRef<items::trinkets::TrinketCatalyst::WndTrinket>(
				        cata));
			}
		}
	}

	fadeIn();

	saveNeeded = false;
	Dungeon::saveAll();
	Badges::saveGlobal();
	journal::Journal::saveGlobal();
}

// Java: public void update() (:534-538).
void AlchemyScene::update() {
	PixelScene::update();
	// Java: water.offset( 0, -5 * Game.elapsed ).
	water->offset(0, -5 * watabou::noosa::Game::elapsed);
}

// Java: protected void onBackPressed() (:540-543).
void AlchemyScene::onBackPressed() {
	watabou::noosa::Game::switchScene(GameScene::createScene);
}

// Java: private<T extends Item> ArrayList<T> filterInput(
//     Class<? extends T> itemClass ) (:577-586). The only caller passes
// Item.class.
spd::ArrayList<spd::Ref<items::Item>> AlchemyScene::filterInput() {
	spd::ArrayList<spd::Ref<items::Item>> filtered;
	for (const spd::Ref<InputButton>& input : inputs) {
		if (input == nullptr) continue;
		spd::Ref<items::Item> item = input->item();
		if (item != nullptr) filtered.add(item);
	}
	return filtered;
}

// Java's shared insertion body: itemSelector.onSelect (:558-574) and the
// RadialMenu item callback (:286-304).
void AlchemyScene::selectItem(spd::Ref<items::Item> item) {
	if (item == nullptr || inputs[0] == nullptr) return;
	if (Dungeon::hero == nullptr) return;

	for (const spd::Ref<InputButton>& input : inputs) {
		if (input != nullptr && input->item() == nullptr) {
			if (item->isInstanceOf(
			        items::LiquidMetal::staticMessageClass()->name) ||
			    item->isInstanceOf(
			        items::weapon::missiles::MissileWeapon::staticMessageClass()
			            ->name)) {
				input->item(
				    item->detachAll(&Dungeon::hero->belongings.backpack));
			} else {
				input->item(item->detach(&Dungeon::hero->belongings.backpack));
			}
			break;
		}
	}
	updateState();
}

// Java: private void updateState() (:588-656).
void AlchemyScene::updateState() {
	repeat->enable(false);

	spd::ArrayList<spd::Ref<items::Item>> ingredients = filterInput();
	spd::ArrayList<items::Recipe*> recipes =
	    items::Recipe::findRecipes(ingredients);

	// disables / hides unneeded buttons
	for (int i = recipes.size(); i < static_cast<int>(combines.size()); i++) {
		combines[static_cast<size_t>(i)]->enable(false);
		outputs[static_cast<size_t>(i)]->item(nullptr);

		if (i != 0) {
			combines[static_cast<size_t>(i)]->visible = false;
			outputs[static_cast<size_t>(i)]->visible = false;
		}
	}

	cancel->enable(!ingredients.isEmpty());

	if (recipes.isEmpty()) {
		combines[0]->setPos(combines[0]->left(), inputs[1]->top() + 5);
		outputs[0]->setPos(outputs[0]->left(), inputs[1]->top());
		energyAddBlinking = false;
		return;
	}

	// positions active buttons
	const float gap = recipes.size() == 2 ? 6 : 2;

	// Java indexes outputs/combines by recipe count and would throw
	// ArrayIndexOutOfBoundsException past the third; keep the exception
	// instead of reading past the std::array.
	if (recipes.size() > static_cast<int>(outputs.size())) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "AlchemyScene::updateState recipes=%d",
		                        recipes.size());
	}

	float height = inputs[2]->bottom() - inputs[0]->top();
	height -= recipes.size() * BTN_SIZE + (recipes.size() - 1) * gap;
	float top = inputs[0]->top() + height / 2;

	// positions and enables active buttons
	bool promptToAddEnergy = false;
	for (int i = 0; i < recipes.size(); i++) {
		items::Recipe* recipe = recipes.get(i);

		const int cost = recipe->cost(ingredients);

		outputs[static_cast<size_t>(i)]->visible = true;
		outputs[static_cast<size_t>(i)]->setRect(outputs[0]->left(), top,
		                                        BTN_SIZE, BTN_SIZE);
		outputs[static_cast<size_t>(i)]->item(
		    recipe->sampleOutput(ingredients));
		top += BTN_SIZE + gap;

		int availableEnergy = Dungeon::energy;
		if (toolkit != nullptr) {
			availableEnergy += toolkit->availableEnergy();
		}

		combines[static_cast<size_t>(i)]->visible = true;
		combines[static_cast<size_t>(i)]->setRect(
		    combines[0]->left(), outputs[static_cast<size_t>(i)]->top() + 5, 30,
		    20);
		combines[static_cast<size_t>(i)]->enable(cost <= availableEnergy, cost);

		if (cost > availableEnergy) {
			if (ingredients.size() == 1 && ingredients.get(0) != nullptr &&
			    ingredients.get(0)->isInstanceOf(
			        items::trinkets::TrinketCatalyst::staticMessageClass()
			            ->name)) {
				promptToAddEnergy = true;
			}
		}
	}

	energyAddBlinking = promptToAddEnergy;

	if (alchGuide != nullptr) {
		windows::WndJournal::updateAlchemyTab(*alchGuide);
	}
}

// Java: private void combine( int slot ) (:658-733).
void AlchemyScene::combine(int slot) {
	spd::ArrayList<spd::Ref<items::Item>> ingredients = filterInput();
	if (ingredients.isEmpty()) return;

	lastIngredients.clear();
	for (const spd::Ref<items::Item>& i : ingredients) {
		lastIngredients.add(i->duplicate());
	}

	spd::ArrayList<items::Recipe*> recipes =
	    items::Recipe::findRecipes(ingredients);
	if (recipes.size() <= slot) return;

	items::Recipe* recipe = recipes.get(slot);

	spd::Ref<items::Item> result;

	if (recipe != nullptr) {
		int cost = recipe->cost(ingredients);
		if (toolkit != nullptr) {
			cost = toolkit->consumeEnergy(cost);
		}
		// Java: Catalog.countUses( EnergyCrystal.class, cost ).
		if (const spd::Class* energyCrystal =
		        spd::findClass(items::EnergyCrystal::staticMessageClass()->name)) {
			journal::Catalog::countUses(energyCrystal, cost);
		}
		Dungeon::energy -= cost;

		energyLeft->text(energyLabel(toolkit));
		energyLeft->setPos(centerW - energyLeft->width() / 2,
		                   energyLeft->top());

		energyIcon->x = energyLeft->left() - energyIcon->width;
		align(energyIcon.get());

		energyAdd->setPos(energyLeft->right(), energyAdd->top());
		align(energyAdd.get());

		result = recipe->brew(ingredients);
	}

	if (result != nullptr) {
		craftItem(ingredients, result);
	}

	bool foundItems = true;
	for (const spd::Ref<items::Item>& i : lastIngredients) {
		spd::Ref<items::Item> found =
		    Dungeon::hero != nullptr
		        ? Dungeon::hero->belongings.getSimilar(i.get())
		        : nullptr;
		if (found == nullptr) {
			// atm no quantity check as items are always loaded individually
			foundItems = false;
		}
	}

	lastRecipe = recipe;
	repeat->enable(foundItems);

	cancel->enable(false);
	for (const spd::Ref<InputButton>& input : inputs) {
		if (input != nullptr && input->item() != nullptr) {
			cancel->enable(true);
			break;
		}
	}

	if (alchGuide != nullptr) {
		windows::WndJournal::updateAlchemyTab(*alchGuide);
	}
}

// Java: public void craftItem( ArrayList<Item> ingredients, Item result )
// (:735-774).
void AlchemyScene::craftItem(
    const spd::ArrayList<spd::Ref<items::Item>>& ingredients,
    spd::Ref<items::Item> result) {
	(void)ingredients;
	// Java: bubbleEmitter.start( Speck.factory( Speck.BUBBLE ), 0.01f, 100 );
	bubbleEmitter->start(effects::Speck::factory(effects::Speck::BUBBLE), 0.01f,
	                     100);
	// Java: smokeEmitter.burst( Speck.factory( Speck.WOOL ), 10 );
	smokeEmitter->burst(effects::Speck::factory(effects::Speck::WOOL), 10);
	// Java: Sample.INSTANCE.play( Assets.Sounds.PUFF ).
	watabou::noosa::Sample::instance().play(Assets::Sounds::PUFF);

	const int resultQuantity = result->quantity();
	if (!result->collect()) {
		if (Dungeon::level != nullptr && Dungeon::hero != nullptr) {
			Dungeon::level->drop(result, Dungeon::hero->pos);
		}
	}

	Statistics::itemsCrafted++;
	Badges::validateItemsCrafted();

	saveNeeded = false;
	Dungeon::saveAll();
	Badges::saveGlobal();
	journal::Journal::saveGlobal();

	for (const spd::Ref<InputButton>& input : inputs) {
		if (input != nullptr && input->item() != nullptr) {
			spd::Ref<items::Item> item = input->item();
			if (item->quantity() <= 0) {
				input->item(nullptr);
			} else {
				input->updateSlotText();
			}
		}
	}

	updateState();
	// we reset the quantity in case the result was merged into another stack
	// in the backpack
	result->quantity(resultQuantity);
	outputs[0]->item(result);
}

// Java: public void populate( ArrayList<Item> toFind, Belongings inventory )
// (:776-799).
void AlchemyScene::populate(
    const spd::ArrayList<spd::Ref<items::Item>>& toFind,
    actors::hero::Belongings& inventory) {
	clearSlots();

	int curslot = 0;
	for (const spd::Ref<items::Item>& finding : toFind) {
		int needed = finding->quantity();
		spd::ArrayList<spd::Ref<items::Item>> found =
		    getAllSimilar(inventory, finding.get());
		while (!found.isEmpty() && needed > 0) {
			spd::Ref<items::Item> detached;
			if (finding->isInstanceOf(
			        items::LiquidMetal::staticMessageClass()->name) ||
			    finding->isInstanceOf(
			        items::weapon::missiles::MissileWeapon::staticMessageClass()
			            ->name)) {
				detached = found.get(0)->detachAll(&inventory.backpack);
			} else {
				detached = found.get(0)->detach(&inventory.backpack);
			}
			// Java throws ArrayIndexOutOfBoundsException past the third slot.
			if (curslot >= static_cast<int>(inputs.size())) {
				spd::throwJavaException("ArrayIndexOutOfBoundsException",
				                        "AlchemyScene::populate curslot=%d",
				                        curslot);
			}
			inputs[static_cast<size_t>(curslot)]->item(detached);
			curslot++;
			needed -= detached->quantity();
			if (detached == found.get(0)) {
				found.remove(0);
			}
		}
	}
	updateState();
}

// Java: public void clearSlots() (:839-856).
void AlchemyScene::clearSlots() {
	for (const spd::Ref<InputButton>& input : inputs) {
		if (input != nullptr && input->item() != nullptr) {
			spd::Ref<items::Item> item = input->item();
			if (!item->collect()) {
				if (Dungeon::level != nullptr && Dungeon::hero != nullptr) {
					Dungeon::level->drop(item, Dungeon::hero->pos);
				}
			}
			input->item(nullptr);
		}
	}
	if (cancel != nullptr) cancel->enable(false);
	if (repeat != nullptr) repeat->enable(lastRecipe != nullptr);
	if (alchGuide != nullptr) {
		windows::WndJournal::updateAlchemyTab(*alchGuide);
	}
}

// Java: public void createEnergy() (:858-883).
void AlchemyScene::createEnergy() {
	energyLeft->text(energyLabel(toolkit));
	energyLeft->setPos(centerW - energyLeft->width() / 2, energyLeft->top());

	energyIcon->x = energyLeft->left() - energyIcon->width;
	align(energyIcon.get());

	energyAdd->setPos(energyLeft->right(), energyAdd->top());
	align(energyAdd.get());

	// Java: bubbleEmitter.start( Speck.factory( Speck.BUBBLE ), 0.01f, 100 );
	bubbleEmitter->start(effects::Speck::factory(effects::Speck::BUBBLE), 0.01f,
	                     100);
	// Java: sparkEmitter.burst( SparkParticle.FACTORY, 20 );
	sparkEmitter->burst(effects::particles::SparkParticle::FACTORY, 20);
	// Java: Sample.INSTANCE.play( Assets.Sounds.LIGHTNING ).
	watabou::noosa::Sample::instance().play(Assets::Sounds::LIGHTNING);

	// queue a save here, as items may be in the input windows and we don't
	// want to clear them, but if the game becomes paused we do this to
	// prevent exploits
	saveNeeded = true;
	updateState();
}

// Java: public void showIdentify( Item item ) (:885-952).
void AlchemyScene::showIdentify(spd::Ref<items::Item> item) {
	if (item == nullptr || item->isIdentified()) return;

	auto BG = Chrome::get(Chrome::Type::TOAST);

	auto oldName = spd::makeRef<FadingIconTitle>(item);
	oldName->setFadeOut();
	item->identify();
	auto newName = spd::makeRef<FadingIconTitle>(item);
	newName->alpha(-0.5f);
	newName->setFadeInOut(BG);

	oldName->setSize(200, oldName->height());
	newName->setSize(200, newName->height());

	const int w = static_cast<int>(
	    std::ceil(std::max(oldName->reqWidth(), newName->reqWidth()) + 5));

	oldName->setSize(static_cast<float>(w), oldName->height());
	oldName->setPos(centerW - oldName->width() / 2, energyAdd->top());
	align(oldName.get());

	// Java passes oldName.height() here for newName too (:937); kept.
	newName->setSize(static_cast<float>(w), oldName->height());
	newName->setPos(centerW - newName->width() / 2, energyAdd->top());
	align(newName.get());

	BG->x = oldName->left() - 2;
	BG->y = oldName->top() - 2;
	BG->size(oldName->width() + 4, oldName->height() + 4);

	add(BG);
	add(oldName);
	add(newName);
}

// Java: public void onPause() (:803-817).
void AlchemyScene::onPause() {
	if (saveNeeded) {
		saveNeeded = false;
		clearSlots();
		updateState();
		Dungeon::saveAll();
		Badges::saveGlobal();
		journal::Journal::saveGlobal();
	}
	PixelScene::onPause();
}

// Java: public void destroy() (:819-837).
void AlchemyScene::destroy() {
	clearSlots();
	for (spd::Ref<InputButton>& input : inputs) {
		input = nullptr;
	}

	saveNeeded = false;
	Dungeon::saveAll();
	Badges::saveGlobal();
	journal::Journal::saveGlobal();

	instance = nullptr;
	PixelScene::destroy();
}

// Java: AlchemyScene.this.addToFront(WndBag.getBag(itemSelector)).
void AlchemyScene::openItemSelector() {
	addToFront(windows::WndBag::getBag(itemSelector));
}

// Java: public static void assignToolkit( AlchemistsToolkit toolkit )
// (:1188-1190).
void AlchemyScene::assignToolkit(
    spd::Ref<items::artifacts::AlchemistsToolkit> toolkitArg) {
	toolkit = std::move(toolkitArg);
}

// Java: public static void clearToolkit() (:1192-1194).
void AlchemyScene::clearToolkit() {
	toolkit = nullptr;
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
