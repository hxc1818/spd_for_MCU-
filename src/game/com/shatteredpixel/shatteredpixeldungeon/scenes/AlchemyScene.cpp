// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.AlchemyScene (SPN v4.0.3),
// implementation. AlchemyScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/AlchemyScene.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/LiquidMetal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Recipe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/AlchemistsToolkit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/TrinketCatalyst.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMessage.h"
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

// Java: PixelScene.MIN_HEIGHT_FULL (not declared in the ported PixelScene.h).
constexpr float MIN_HEIGHT_FULL = 200.0f;

// Java: PixelScene.getCommonInsets() (not declared in the ported PixelScene.h).
// The HAL has no system bars, cutouts or safe insets, so every edge is 0.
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

// Java: WndJournal's layout constants used by the guide window (:487-491).
constexpr int WND_JOURNAL_WIDTH_P = 126;
constexpr int WND_JOURNAL_HEIGHT_P = 180;
constexpr int WND_JOURNAL_WIDTH_L = 216;
constexpr int WND_JOURNAL_HEIGHT_L = 130;

// Java: StatusPane.FLASH_RATE = (float)(Math.PI*1.5f) -- StatusPane is not
// ported, so the constant is kept verbatim here.
constexpr float FLASH_RATE = static_cast<float>(3.141592653589793 * 1.5);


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

// Local stand-in for windows.IconTitle (not ported): an icon followed by a
// wrapping label, with the icon/label/alpha surface AlchemyScene uses. The
// fade behaviour reproduces the two anonymous subclasses in showIdentify().
class IconTitle : public Component {
public:
	IconTitle(spd::Ref<Image> icon, const std::string& label) {
		imIcon_ = icon != nullptr ? std::move(icon) : spd::makeRef<Image>();
		tfLabel_ = spd::makeRef<RenderedTextBlock>(9);
		tfLabel_->zoom(PixelScene::defaultZoom);
		tfLabel_->hardlight(ui::Window::TITLE_COLOR);
		tfLabel_->setHightlighting(false);
		add(imIcon_);
		add(tfLabel_);
		tfLabel_->text(label);
		layout();
	}

	// Java IconTitle.reqWidth(): imIcon.width() + tfLabel.width() + GAP.
	float reqWidth() const {
		return imIcon_->widthScaled() + tfLabel_->width() + GAP;
	}

	// Java IconTitle.alpha()/alpha(float).
	float alpha() const { return imIcon_->alpha(); }
	void alpha(float value) {
		tfLabel_->alpha(value);
		imIcon_->alpha(value);
	}

	// The oldName anonymous subclass (:890-899): fade out, then erase.
	void setFadeOut() { fade_ = Fade::OUT; }
	// The newName anonymous subclass (:901-922): fade in, then fade out
	// together with the background patch.
	void setFadeInOut(spd::Ref<NinePatch> bg) {
		fade_ = Fade::IN_OUT;
		fadeBg_ = std::move(bg);
		fadingIn_ = true;
	}

	void update() override {
		Component::update();
		switch (fade_) {
		case Fade::NONE:
			break;
		case Fade::OUT:
			alpha(alpha() - watabou::noosa::Game::elapsed);
			if (alpha() <= 0) killAndErase();
			break;
		case Fade::IN_OUT:
			if (fadingIn_) {
				alpha(alpha() + watabou::noosa::Game::elapsed);
				if (alpha() >= 1) fadingIn_ = false;
			} else {
				alpha(alpha() - watabou::noosa::Game::elapsed);
				if (fadeBg_ != nullptr) fadeBg_->alpha(alpha());
				if (alpha() <= 0) {
					killAndErase();
					if (fadeBg_ != nullptr) fadeBg_->killAndErase();
				}
			}
			break;
		}
	}

protected:
	void layout() override {
		imIcon_->x = x_ + std::max(0.0f, 8.0f - imIcon_->widthScaled() / 2);
		imIcon_->y = y_ + std::max(0.0f, 8.0f - imIcon_->heightScaled() / 2);
		PixelScene::align(imIcon_.get());

		const int imWidth =
		    static_cast<int>(std::max(imIcon_->widthScaled(), 16.0f));
		const int imHeight =
		    static_cast<int>(std::max(imIcon_->heightScaled(), 16.0f));

		tfLabel_->maxWidth(static_cast<int>(width_ - (imWidth + GAP)));
		tfLabel_->setPos(x_ + imWidth + GAP,
		                 imHeight > tfLabel_->height()
		                     ? y_ + (imHeight - tfLabel_->height()) / 2
		                     : y_);
		PixelScene::align(tfLabel_.get());

		height_ = std::max(static_cast<float>(imHeight), tfLabel_->height());
	}

private:
	enum class Fade { NONE, OUT, IN_OUT };

	static constexpr float GAP = 2.0f;

	spd::Ref<Image> imIcon_;
	spd::Ref<RenderedTextBlock> tfLabel_;
	Fade fade_ = Fade::NONE;
	bool fadingIn_ = false;
	spd::Ref<NinePatch> fadeBg_;
};

// Local stand-in for ui.ExitButton (not ported): the same icon button in the
// same corner. AlchemyScene's Java anonymous subclass switches to GameScene
// instead of TitleScene.
class ExitButton : public IconButton {
public:
	ExitButton() : IconButton(ui::get(ui::Icons::EXIT)) {
		// Java ExitButton ctor: width = landscape && !desktop ? 40 : 20;
		// height = 20. The HAL is a desktop target. Component's fields are
		// width_/height_ (the width()/height() methods keep Java's names).
		width_ = 20.0f;
		height_ = 20.0f;
	}

protected:
	void onClick() override {
		IconButton::onClick();
		watabou::noosa::Game::switchScene(GameScene::createScene);
	}
};

// Java's anonymous IconButton subclasses: the callback fields replace the
// overridden onClick()/keyAction().
class CallbackIconButton : public IconButton {
public:
	explicit CallbackIconButton(spd::Ref<Image> icon)
	    : IconButton(std::move(icon)) {}

	std::function<void()> onClickCallback;
	std::function<watabou::input::GameAction()> keyActionCallback;

protected:
	void onClick() override {
		IconButton::onClick();
		if (onClickCallback) onClickCallback();
	}
	watabou::input::GameAction keyAction() override {
		if (keyActionCallback) return keyActionCallback();
		return IconButton::keyAction();
	}
};

// Java's anonymous RedButton in CombineButton.
class CallbackRedButton : public ui::RedButton {
public:
	explicit CallbackRedButton(const std::string& label)
	    : ui::RedButton(label) {}

	std::function<void()> onClickCallback;
	std::function<watabou::input::GameAction()> keyActionCallback;

protected:
	void onClick() override {
		ui::RedButton::onClick();
		if (onClickCallback) onClickCallback();
	}
	watabou::input::GameAction keyAction() override {
		if (keyActionCallback) return keyActionCallback();
		return ui::RedButton::keyAction();
	}
};

// OutputSlot's ItemSlot: Java opens WndInfoItem on click (:1157-1164), which is
// not ported, so the branch logs instead.
class OutputItemSlot : public ItemSlot {
public:
	OutputItemSlot() = default;

protected:
	void onClick() override {
		ItemSlot::onClick();
		if (visible && item_ != nullptr && !item_->trueName().empty()) {
			spd::javaLog("AlchemyScene: WndInfoItem is not ported");
		}
	}
};

// Java's anonymous Button inventory selector (:229-315). RadialMenu is not
// ported; the item-filtering data side is kept for the backpack.
class InvSelectorButton : public ui::Button {
public:
	InvSelectorButton() = default;

protected:
	void onClick() override {
		ui::Button::onClick();
		if (Dungeon::hero == nullptr) return;

		// Java builds a RadialMenu of bags (Belongings.getBags, also
		// unported) and then a RadialMenu of the bag's items. Only the
		// backpack can be named here.
		actors::hero::Belongings& inv = Dungeon::hero->belongings;
		const spd::ArrayList<spd::Ref<items::Item>> bagItems =
		    inv.backpack.items;

		spd::ArrayList<spd::Ref<items::Item>> items = bagItems;
		for (const spd::Ref<items::Item>& i : bagItems) {
			if (inv.lostInventory() && !i->keptThroughLostInventory()) {
				items.remove(i);
			}
			if (!items::Recipe::usableInRecipe(*i)) items.remove(i);
		}

		if (items.isEmpty()) {
			watabou::noosa::Game::scene()->addToFront(
			    spd::makeRef<windows::WndMessage>(
			        messages::Messages::get(&ALCHEMY_SCENE, "no_items").str()));
			return;
		}

		// RadialMenu / WndBag / WndKeyBindings / Toolbar are not ported.
		spd::javaLog(
		    "AlchemyScene: RadialMenu is not ported; %d items selectable",
		    items.size());
	}

	watabou::input::GameAction keyAction() override {
		return SPDAction::INVENTORY_SELECTOR();
	}
};

}  // namespace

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
		// Java shows WndInfoItem and returns true (:993-1000); the window is
		// not ported, so nothing happens.
		if (owner_.item_ != nullptr) {
			spd::javaLog("AlchemyScene: WndInfoItem is not ported");
		}
		return false;
	}
	watabou::input::GameAction keyAction() override {
		// only the first empty button accepts key input
		for (const spd::Ref<InputButton>& i : inputs) {
			if (i != nullptr && i->item_ == nullptr) {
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
		// Java: slot.item( new WndBag.Placeholder( SOMETHING ) ). The
		// placeholder is part of the unported bag UI; an empty slot shows
		// nothing instead.
		if (slot != nullptr) slot->item(nullptr);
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
	btn->init();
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
	// Java: public void item( Item item )
	void item(spd::Ref<items::Item> item) {
		if (slot != nullptr) slot->item(std::move(item));
	}

protected:
	void createChildren() override {
		Component::createChildren();

		bg = Chrome::get(Chrome::Type::TOAST_TR);
		add(bg);

		slot = spd::makeRef<OutputItemSlot>();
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
	// Java: protected NinePatch bg; protected ItemSlot slot;
	spd::Ref<NinePatch> bg;
	spd::Ref<ItemSlot> slot;
};

// ---------------------------------------------------------------------------
// AlchemyScene::EnergyAddButton (Java :429-460).
// ---------------------------------------------------------------------------
class AlchemyScene::EnergyAddButton : public IconButton {
public:
	explicit EnergyAddButton(AlchemyScene& scene) : scene_(scene) {}

	void update() override {
		IconButton::update();
		if (scene_.energyAddBlinking) {
			time_ += watabou::noosa::Game::elapsed;
			icon_->brightness(
			    0.5f + std::fabs(static_cast<float>(std::cos(FLASH_RATE * time_))));
		} else {
			if (time_ > 0) icon_->resetColor();
			time_ = 0;
		}
	}

protected:
	void onClick() override {
		IconButton::onClick();
		// Java: WndEnergizeItem.openItemSelector() -- the window is not ported.
		spd::javaLog("AlchemyScene: WndEnergizeItem is not ported");
	}

	watabou::input::GameAction keyAction() override {
		return SPDAction::TAG_ACTION();
	}

private:
	AlchemyScene& scene_;
	float time_ = 0.0f;
};

// ---------------------------------------------------------------------------
// AlchemyScene::AlchemyGuideTab -- local stand-in for WndJournal.AlchemyTab
// (not ported). Keeps setRect()/updateList() and shows the guide title.
// ---------------------------------------------------------------------------
class AlchemyScene::AlchemyGuideTab : public Component {
public:
	AlchemyGuideTab() = default;

	// Java: public void updateList() -- the page list belongs to WndJournal.
	void updateList() {
		if (title_ == nullptr) return;
		title_->text(
		    journal::Document::title(journal::Document::ALCHEMY_GUIDE).str());
		layout();
	}

protected:
	void createChildren() override {
		Component::createChildren();
		title_ = spd::makeRef<RenderedTextBlock>(9);
		title_->zoom(PixelScene::defaultZoom);
		add(title_);
	}

	void layout() override {
		if (title_ == nullptr) return;
		title_->maxWidth(static_cast<int>(width_));
		title_->setPos(x_, y_);
	}

private:
	spd::Ref<RenderedTextBlock> title_;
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

	int w = watabou::noosa::Camera::main->width;
	int h = watabou::noosa::Camera::main->height;
	const watabou::utils::RectF insets = commonInsets();

	// Java: water = new SkinnedBlock( w, h, Dungeon.level.waterTex() );
	// SkinnedBlock is not ported; a ColorBlock keeps the backdrop role.
	water = spd::makeRef<watabou::noosa::ColorBlock>(
	    static_cast<float>(w), static_cast<float>(h),
	    static_cast<int>(0xFF1E4A6Eu));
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
	auto btnExit = spd::makeRef<ExitButton>();
	btnExit->init();
	btnExit->setRect(insets.left + w - btnExit->width(), insets.top,
	                 btnExit->width(), btnExit->height());
	add(btnExit);

	bubbleEmitter = spd::makeRef<watabou::noosa::particles::Emitter>();
	add(bubbleEmitter);

	lowerBubbles = spd::makeRef<watabou::noosa::particles::Emitter>();
	add(lowerBubbles);

	auto title = spd::makeRef<IconTitle>(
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

		alchGuide = spd::makeRef<AlchemyGuideTab>();
		alchGuide->init();
		add(alchGuide);
		alchGuide->setRect(guideBG->x + guideBG->marginLeft(),
		                   guideBG->y + guideBG->marginTop(),
		                   guideBG->width - guideBG->marginHor(),
		                   guideBG->height - guideBG->marginVer());
		alchGuide->updateList();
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

	auto invSelector = spd::makeRef<InvSelectorButton>();
	invSelector->init();
	add(invSelector);

	auto cancelBtn = spd::makeRef<CallbackIconButton>(ui::get(ui::Icons::CLOSE));
	cancel = cancelBtn;
	cancelBtn->onClickCallback = [this]() {
		clearSlots();
		updateState();
	};
	cancelBtn->keyActionCallback = []() { return SPDAction::BACK(); };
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

		auto output = spd::makeRef<OutputSlot>();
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
	                  static_cast<float>(std::max(0, h - pos)));
	lowerBubbles->autoKill = false;
	// Java: lowerBubbles.pour( Speck.factory( Speck.BUBBLE ), 0.1f ) -- Speck
	// is not ported, so no particle factory is installed.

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

	auto btnGuide = ui::StyledButton::create(
	    Chrome::Type::TOAST_TR,
	    messages::Messages::get(&ALCHEMY_SCENE, "guide").str());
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
				ww = WND_JOURNAL_WIDTH_L;
				hh = WND_JOURNAL_HEIGHT_L + 8;
			} else {
				ww = WND_JOURNAL_WIDTH_P;
				hh = WND_JOURNAL_HEIGHT_P + 10;
			}
			auto wnd = spd::makeRef<ui::Window>(ww, hh);
			auto tab = spd::makeRef<AlchemyGuideTab>();
			tab->init();
			wnd->add(tab);
			tab->setRect(0, 0, static_cast<float>(ww), static_cast<float>(hh));
			addToFront(wnd);
		}
	});
	// Java: keyAction() = SPDAction.JOURNAL -- StyledButton has no keyAction
	// hook in the port's create() factory, so the keyboard shortcut is a seam.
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
				// Java: addToFront( new TrinketCatalyst.WndTrinket( cata ) );
				// WndTrinket is not ported.
				spd::javaLog(
				    "AlchemyScene: TrinketCatalyst.WndTrinket is not ported");
			}
		}
	}

	fadeIn();

	saveNeeded = false;
	// Java: Dungeon.saveAll(); Badges.saveGlobal(); Journal.saveGlobal();
	// All three are loud stubs in this build, so the block is documented
	// rather than run.
}

// Java: public void update() (:534-538).
void AlchemyScene::update() {
	PixelScene::update();
	// Java: water.offset( 0, -5 * Game.elapsed ). SkinnedBlock is not ported;
	// the scroll is tracked for the placeholder.
	waterScroll -= 5 * watabou::noosa::Game::elapsed;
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
			// Java also tests `recipe instanceof TrinketCatalyst.Recipe`.
			// That nested recipe class is not ported, so no recipe in this
			// build can match and the prompt stays off.
		}
	}

	energyAddBlinking = promptToAddEnergy;

	if (alchGuide != nullptr) {
		alchGuide->updateList();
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
		// Java: Catalog.countUses( EnergyCrystal.class, cost ). EnergyCrystal
		// is not registered in this build (the generated registry lists it as
		// unported), so findClass returns null and Catalog would refuse it.
		if (const spd::Class* energyCrystal = spd::findClass(
		        "com.shatteredpixel.shatteredpixeldungeon.items.EnergyCrystal")) {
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
		alchGuide->updateList();
	}
}

// Java: public void craftItem( ArrayList<Item> ingredients, Item result )
// (:735-774).
void AlchemyScene::craftItem(
    const spd::ArrayList<spd::Ref<items::Item>>& ingredients,
    spd::Ref<items::Item> result) {
	(void)ingredients;
	// Java: bubbleEmitter.start( Speck.factory( Speck.BUBBLE ), 0.01f, 100 );
	// smokeEmitter.burst( Speck.factory( Speck.WOOL ), 10 ); -- Speck is not
	// ported, so the emitters stay inert.
	//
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
	// Java: Dungeon.saveAll(); Badges.saveGlobal(); Journal.saveGlobal();
	// All three are loud stubs in this build, so the block is documented
	// rather than run.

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
		alchGuide->updateList();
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

	// Java: bubbleEmitter.start( Speck.BUBBLE ); sparkEmitter.burst(
	// SparkParticle.FACTORY, 20 ); Sample.INSTANCE.play( LIGHTNING ) --
	// particles are not ported, the sound is.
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

	auto oldName = spd::makeRef<IconTitle>(
	    spd::makeRef<sprites::ItemSprite>(item.get()),
	    messages::Messages::titleCase(item->title()).str());
	oldName->setFadeOut();
	item->identify();
	auto newName = spd::makeRef<IconTitle>(
	    spd::makeRef<sprites::ItemSprite>(item.get()),
	    messages::Messages::titleCase(item->title()).str());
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
		// Java saves the game, badges and journal here; all three are loud
		// stubs in this build.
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
	// Java saves the game, badges and journal here; all three are loud stubs
	// in this build.

	PixelScene::destroy();
}

// Java's bag selector open (WndBag.getBag( itemSelector )); the bag window and
// its ItemSelector are not ported.
void AlchemyScene::openItemSelector() {
	spd::javaLog("AlchemyScene: WndBag is not ported");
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
