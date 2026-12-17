// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Toolbar.
// See Toolbar.h for the port notes and the seam list.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Toolbar.h"

#include <cmath>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CurrencyIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndKeyBindings.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/PointerArea.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Texture;

// Java: TextureCache.get( Assets.Interfaces.TOOLBAR ). The real sheet loads
// through BitmapCache when the HAL asset loader is installed; the placeholder
// keeps the real texture's 256x32 extent (every frame Toolbar.java asks for is
// inside x=208, y=26) for headless runs.
const spd::Ref<Texture>& toolbarTexture() {
	static spd::Ref<Texture> texture =
	    Texture::get(Assets::Interfaces::TOOLBAR);
	if (texture != nullptr) return texture;
	static spd::Ref<Texture> fallback = spd::makeRef<Texture>(
	    spd::makeRef<Bitmap>(256, 32, 0xFF808080u));
	return fallback;
}

// Icons.get is a free function in this namespace, and an unqualified call
// inside a Group subclass would find Group::get instead.
spd::Ref<Image> makeIcon(Icons type) { return get(type); }

std::string keyBindingLabel(const char* key) {
	return messages::Messages::titleCase(
	           messages::Messages::get(
	               windows::WndKeyBindings::staticMessageClass(), key))
	    .str();
}

// Java: Mode.valueOf( SPDSettings.toolbarMode() ) inside the try/catch.
bool modeFromString(const std::string& value, Toolbar::Mode& mode) {
	if (value == "SPLIT") {
		mode = Toolbar::Mode::SPLIT;
		return true;
	}
	if (value == "GROUP") {
		mode = Toolbar::Mode::GROUP;
		return true;
	}
	if (value == "CENTER") {
		mode = Toolbar::Mode::CENTER;
		return true;
	}
	return false;
}

}  // namespace

// ---------------------------------------------------------------------------
// Java: private static class Tool extends Button (:739-813)
// ---------------------------------------------------------------------------
class Toolbar::Tool : public Button {
public:
	Tool(int x, int y, int width, int height);

	// Java: public void frame( int x, int y, int width, int height )
	void frame(int x, int y, int width, int height);

	// Java: public void icon( int x, int y, int width, int height )
	void icon(int x, int y, int width, int height);

	// Java: public void alpha( float value )
	virtual void alpha(float value);
	// Java: public void enable( boolean value )
	virtual void enable(bool value);

protected:
	void createChildren() override;
	void layout() override;

	void onPointerDown() override;
	void onPointerUp() override;

private:
	// Java: private static final int BGCOLOR = 0x7B8073;
	static constexpr int BGCOLOR = 0x7B8073;

	// Java: private Image base; private Image icon;
	spd::Ref<Image> base;
	// Java has a field `icon` AND a method `icon(...)`; the field is renamed.
	spd::Ref<Image> icon_;

	// The constructor cannot reach `base` (createChildren has not run yet),
	// so the initial frame is stored and applied there.
	int frameX = 0;
	int frameY = 0;
	int frameW = 0;
	int frameH = 0;
};

Toolbar::Tool::Tool(int x, int y, int width, int height) : Button() {
	frameX = x;
	frameY = y;
	frameW = width;
	frameH = height;
	width_ = static_cast<float>(width);
	height_ = static_cast<float>(height);
}

void Toolbar::Tool::frame(int x, int y, int width, int height) {
	if (base != nullptr) base->frame(x, y, width, height);

	width_ = static_cast<float>(width);
	height_ = static_cast<float>(height);
}

void Toolbar::Tool::icon(int x, int y, int width, int height) {
	if (icon_ == nullptr) icon_ = spd::makeRef<Image>(toolbarTexture());
	add(icon_);
	icon_->frame(x, y, width, height);
}

void Toolbar::Tool::createChildren() {
	Button::createChildren();

	if (base != nullptr) return;

	base = spd::makeRef<Image>(toolbarTexture());
	// Java adds base first, before the icons that updateVisuals()/icon()
	// create later. addToBack keeps that order even when a subclass added
	// its icons during its constructor.
	addToBack(base);

	if (hotArea != nullptr) {
		hotArea->blockLevel = watabou::noosa::PointerArea::ALWAYS_BLOCK;
	}

	frame(frameX, frameY, frameW, frameH);
}

void Toolbar::Tool::layout() {
	Button::layout();

	if (base != nullptr) {
		base->x = x_;
		base->y = y_;
	}

	if (icon_ != nullptr) {
		icon_->x = x_ + (width() - icon_->widthScaled()) / 2.0f;
		icon_->y = y_ + (height() - icon_->heightScaled()) / 2.0f;
	}
}

void Toolbar::Tool::onPointerDown() {
	if (base != nullptr) base->brightness(1.4f);
}

void Toolbar::Tool::onPointerUp() {
	if (base == nullptr) return;
	if (active) {
		base->resetColor();
	} else {
		base->tint(BGCOLOR, 0.7f);
	}
}

void Toolbar::Tool::alpha(float value) {
	if (base != nullptr) base->alpha(value);
	if (icon_ != nullptr) icon_->alpha(value);
}

void Toolbar::Tool::enable(bool value) {
	if (value != active) {
		if (icon_ != nullptr) icon_->alpha(value ? 1.0f : 0.4f);
		active = value;
	}
}

// ---------------------------------------------------------------------------
// Java: private static class QuickslotTool extends Tool (:815-852)
// ---------------------------------------------------------------------------
class Toolbar::QuickslotTool : public Toolbar::Tool {
public:
	QuickslotTool(int x, int y, int width, int height, int slotNum);

	// Java: public void border( int left, int right )
	void border(int left, int right);

	void alpha(float value) override;
	void enable(bool value) override;

protected:
	void layout() override;

private:
	// Java: private QuickSlotButton slot; -- ported and wired in layout():
	// setRect()/slotMargins()/alpha()/enable() all forward to it.
	spd::Ref<QuickSlotButton> slot;

	// Java: private int borderLeft = 2; private int borderRight = 2;
	int borderLeft = 2;
	int borderRight = 2;
};

Toolbar::QuickslotTool::QuickslotTool(int x, int y, int width, int height,
                                     int slotNum)
    : Tool(x, y, width, height) {
	slot = spd::makeRef<QuickSlotButton>(slotNum);
	add(slot);
}

void Toolbar::QuickslotTool::border(int left, int right) {
	borderLeft = left;
	borderRight = right;
	layout();
}

void Toolbar::QuickslotTool::layout() {
	Tool::layout();
	if (slot == nullptr) return;
	slot->setRect(x_, y_, width(), height());
	slot->slotMargins(borderLeft, 2, borderRight, 2);
}

void Toolbar::QuickslotTool::alpha(float value) {
	Tool::alpha(value);
	if (slot == nullptr) return;
	slot->alpha(value);
}

void Toolbar::QuickslotTool::enable(bool value) {
	Tool::enable(value && visible);
	if (slot == nullptr) return;
	slot->enable(value && visible);
}

// ---------------------------------------------------------------------------
// Java: public static class SlotSwapTool extends Tool (:857-968)
// ---------------------------------------------------------------------------
class Toolbar::SlotSwapTool : public Toolbar::Tool {
public:
	SlotSwapTool(int x, int y, int width, int height);

	void destroy() override;

	// Java: public void updateVisuals()
	void updateVisuals();

	void alpha(float value) override;
	void enable(bool value) override;

protected:
	void onClick() override;
	void layout() override;

private:
	// Java: private Image[] icons = new Image[4];
	std::array<spd::Ref<Image>, 4> icons;
	// Java: private Item[] items = new Item[4];
	std::array<spd::Ref<items::Item>, 4> items;
};

Toolbar::SlotSwapTool::SlotSwapTool(int x, int y, int width, int height)
    : Tool(x, y, width, height) {
	Toolbar::SWAP_INSTANCE = this;
	updateVisuals();
}

void Toolbar::SlotSwapTool::destroy() {
	Button::destroy();
	if (Toolbar::SWAP_INSTANCE == this) Toolbar::SWAP_INSTANCE = nullptr;
}

// Port-only: exposes SWAP_INSTANCE.updateVisuals() to QuickSlotButton (the
// nested type is incomplete in Toolbar.h).
void Toolbar::updateSwapVisuals() {
	if (SWAP_INSTANCE != nullptr) SWAP_INSTANCE->updateVisuals();
}

void Toolbar::SlotSwapTool::onClick() {
	Button::onClick();
	Toolbar::swappedQuickslots = !Toolbar::swappedQuickslots;
	Toolbar::updateLayout();
	updateVisuals();
}

void Toolbar::SlotSwapTool::updateVisuals() {
	if (icons[0] == nullptr) {
		icons[0] = makeIcon(Icons::CHANGES);
		icons[0]->scale.set(scenes::PixelScene::align(0.45f));
		add(icons[0]);
	}

	int slot;
	int slotDir;
	if (SPDSettings::flipToolbar()) {
		slot = Toolbar::swappedQuickslots ? 0 : 3;
		slotDir = +1;
	} else {
		slot = Toolbar::swappedQuickslots ? 2 : 5;
		slotDir = -1;
	}

	for (int i = 1; i < 4; i++) {
		if (items[i] == Dungeon::quickslot.getItem(slot)) {
			slot += slotDir;
			continue;
		} else {
			items[i] = Dungeon::quickslot.getItem(slot);
		}
		if (icons[i] != nullptr) {
			icons[i]->killAndErase();
			icons[i] = nullptr;
		}
		if (items[i] != nullptr) {
			icons[i] = spd::makeRef<sprites::ItemSprite>(items[i].get());
			icons[i]->scale.set(scenes::PixelScene::align(0.45f));
			if (Dungeon::quickslot.isPlaceholder(slot)) icons[i]->alpha(0.29f);
			add(icons[i]);
		}
		slot += slotDir;
	}

	icons[0]->x = x_ + 2 + (8 - icons[0]->widthScaled()) / 2;
	icons[0]->y = y_ + 2 + (9 - icons[0]->heightScaled()) / 2;
	scenes::PixelScene::align(icons[0].get());

	if (icons[1] != nullptr) {
		icons[1]->x = x_ + 11 + (8 - icons[1]->widthScaled()) / 2;
		icons[1]->y = y_ + 2 + (9 - icons[1]->heightScaled()) / 2;
		scenes::PixelScene::align(icons[1].get());
	}

	if (icons[2] != nullptr) {
		icons[2]->x = x_ + 2 + (8 - icons[2]->widthScaled()) / 2;
		icons[2]->y = y_ + 12 + (9 - icons[2]->heightScaled()) / 2;
		scenes::PixelScene::align(icons[2].get());
	}

	if (icons[3] != nullptr) {
		icons[3]->x = x_ + 11 + (8 - icons[3]->widthScaled()) / 2;
		icons[3]->y = y_ + 12 + (9 - icons[3]->heightScaled()) / 2;
		scenes::PixelScene::align(icons[3].get());
	}
}

void Toolbar::SlotSwapTool::layout() {
	Tool::layout();
	updateVisuals();
}

void Toolbar::SlotSwapTool::alpha(float value) {
	Tool::alpha(value);
	for (auto& image : icons) {
		if (image != nullptr) image->alpha(value);
	}
}

void Toolbar::SlotSwapTool::enable(bool value) {
	Tool::enable(value);
	for (auto& icon : icons) {
		if (icon != nullptr && icon->alpha() >= 0.3f) {
			icon->alpha(value ? 1.0f : 0.3f);
		}
	}
}

// ---------------------------------------------------------------------------
// Java: public static class PickedUpItem extends ItemSprite (:970-1030).
// The class body is in Toolbar.h (MenuPane constructs it); the methods are here.
// ---------------------------------------------------------------------------
Toolbar::PickedUpItem::PickedUpItem() : ItemSprite() {
	originToCenter();

	active = false;
	visible = false;
}

void Toolbar::PickedUpItem::reset(items::Item* item, int cell, float endX,
                                  float endY) {
	view(item);

	active = true;
	visible = true;

	// Port guard: Java would NPE without a camera; there is no exception
	// handler in this port, so bail out instead of dereferencing null.
	if (watabou::noosa::Camera::main == nullptr || camera() == nullptr) {
		return;
	}

	watabou::utils::PointF tile =
	    tiles::DungeonTilemap::raisedTileCenterToWorld(cell);
	watabou::utils::Point screen =
	    watabou::noosa::Camera::main->cameraToScreen(tile.x, tile.y);
	watabou::utils::PointF start =
	    camera()->screenToCamera(screen.x, screen.y);

	x = startX = start.x - widthScaled() / 2;
	// Java uses width() for the vertical centring too; kept literally.
	y = startY = start.y - widthScaled() / 2;

	this->endX = endX - widthScaled() / 2;
	this->endY = endY - widthScaled() / 2;
	left = DURATION;

	scale.set(startScale =
	               watabou::noosa::Camera::main->zoom / camera()->zoom);
}

void Toolbar::PickedUpItem::update() {
	ItemSprite::update();

	if ((left -= watabou::noosa::Game::elapsed) <= 0) {
		visible = false;
		active = false;
		if (emitter != nullptr) emitter->on = false;
	} else {
		float p = left / DURATION;
		scale.set(startScale *
		           static_cast<float>(std::sqrt(static_cast<double>(p))));

		x = startX * p + endX * (1 - p);
		y = startY * p + endY * (1 - p);
	}
}

// ---------------------------------------------------------------------------
// The anonymous subclasses from createChildren(), named for C++.
// ---------------------------------------------------------------------------

// Java: the anonymous Tool for the wait button (:198-229).
class Toolbar::WaitTool : public Toolbar::Tool {
public:
	WaitTool(Toolbar* owner, int x, int y, int width, int height)
	    : Tool(x, y, width, height), owner_(owner) {}

protected:
	void onClick() override {
		// TODO(GameScene::cancel): Java also requires !GameScene.cancel().
		if (Dungeon::hero != nullptr && Dungeon::hero->ready_) {
			owner_->examining = false;
			Dungeon::hero->rest(false);
		}
	}

	bool onLongClick() override {
		// TODO(GameScene::cancel): Java also requires !GameScene.cancel().
		if (Dungeon::hero != nullptr && Dungeon::hero->ready_) {
			owner_->examining = false;
			Dungeon::hero->rest(true);
		}
		return true;
	}

	watabou::input::GameAction keyAction() override {
		return SPDAction::WAIT();
	}

	watabou::input::GameAction secondaryTooltipAction() override {
		return SPDAction::WAIT_OR_PICKUP();
	}

	std::string hoverText() override { return keyBindingLabel("wait"); }

private:
	Toolbar* owner_;
};

// Java: the anonymous Tool for the search button (:287-316).
class Toolbar::SearchTool : public Toolbar::Tool {
public:
	SearchTool(int x, int y, int width, int height) : Tool(x, y, width, height) {}

protected:
	void onClick() override {
		// TODO(GameScene::selectCell / examineCell): scenes.CellSelector is
		// ported (with its Listener interface), but GameScene has no
		// selectCell()/examineCell() entry point to install the static
		// `informer` listener. Dungeon.hero.search(true) below is the
		// long-click half.
	}

	bool onLongClick() override {
		Dungeon::hero->search(true);
		return true;
	}

	watabou::input::GameAction keyAction() override {
		return SPDAction::EXAMINE();
	}

	std::string hoverText() override { return keyBindingLabel("examine"); }
};

// Java: the anonymous Tool for the inventory button (:319-390).
class Toolbar::InventoryTool : public Toolbar::Tool {
public:
	InventoryTool(int x, int y, int width, int height)
	    : Tool(x, y, width, height) {}

protected:
	void onClick() override {
		if (SPDSettings::interfaceSize() == 2) {
			// Java: GameScene.toggleInvPane(); the InventoryPane exists but
			// GameScene has no toggleInvPane() entry point yet.
			return;
		}
		// Java guards this with `if (!GameScene.cancel())`. cancel() is not
		// ported; showingWindow() is the ported half of that guard, so an
		// already-open window is never stacked over. (Java's cancel() would
		// close it and return true instead.)
		if (scenes::GameScene::showingWindow()) return;
		if (Dungeon::hero != nullptr && Dungeon::hero->isAlive()) {
			scenes::GameScene::show(spd::makeRef<windows::WndBag>(
			    &Dungeon::hero->belongings.backpack));
		}
	}

	watabou::input::GameAction keyAction() override {
		return SPDAction::INVENTORY();
	}

	watabou::input::GameAction secondaryTooltipAction() override {
		return SPDAction::INVENTORY_SELECTOR();
	}

	std::string hoverText() override { return keyBindingLabel("inventory"); }

	void createChildren() override {
		Tool::createChildren();

		if (arrow != nullptr) return;

		arrow = makeIcon(Icons::COMPASS);
		arrow->originToCenter();
		arrow->visible = SPDSettings::interfaceSize() == 2;
		arrow->tint(0x3D2E18, 1.0f);
		add(arrow);

		ind = CurrencyIndicator::create();
		add(ind);
	}

	void layout() override {
		Tool::layout();

		if (ind != nullptr) {
			ind->fill(*this);
			bringToFront(ind.get());
		}

		if (arrow != nullptr) {
			arrow->x = left() + (width() - arrow->widthScaled()) / 2;
			arrow->y = bottom() - arrow->height - 1;
			arrow->angle =
			    (camera() != nullptr && bottom() == camera()->height) ? 0 : 180;
			scenes::PixelScene::align(arrow.get());
		}
	}

	void enable(bool value) override {
		if (arrow != nullptr && value != active) {
			arrow->alpha(value ? 1.0f : 0.4f);
		}
		Tool::enable(value);
	}

private:
	spd::Ref<Image> arrow;
	spd::Ref<CurrencyIndicator> ind;
};

// Java: the anonymous Button for the rest keybind (:232-247).
class Toolbar::RestButton : public Button {
public:
	explicit RestButton(Toolbar* owner) : Button(), owner_(owner) {}

protected:
	void onClick() override {
		// TODO(GameScene::cancel): Java also requires !GameScene.cancel().
		if (Dungeon::hero != nullptr && Dungeon::hero->ready_) {
			owner_->examining = false;
			Dungeon::hero->rest(true);
		}
	}

	watabou::input::GameAction keyAction() override {
		if (owner_->btnWait->active) return SPDAction::REST();
		return watabou::input::GameAction::none();
	}

private:
	Toolbar* owner_;
};

// ---------------------------------------------------------------------------
// Toolbar
// ---------------------------------------------------------------------------

spd::Ref<Toolbar> Toolbar::create() {
	auto toolbar = spd::makeRef<Toolbar>();
	toolbar->init();
	return toolbar;
}

Toolbar::~Toolbar() {
	if (instance == this) instance = nullptr;
}

void Toolbar::destroy() {
	watabou::noosa::ui::Component::destroy();
	if (instance == this) instance = nullptr;
}

void Toolbar::createChildren() {
	watabou::noosa::ui::Component::createChildren();

	if (btnInventory != nullptr) return;

	btnSwap = spd::makeRef<SlotSwapTool>(128, 0, 21, 23);
	btnSwap->init();
	add(btnSwap);

	for (int i = 0; i < QuickSlot::SIZE; i++) {
		btnQuick[i] = spd::makeRef<QuickslotTool>(64, 0, 22, 24, i);
		btnQuick[i]->init();
		add(btnQuick[i]);
	}

	// TODO(QuickSlotButton selector): QuickSlotButton and RadialMenu are
	// ported, but Java's hidden Button for the quickslot selector keybind
	// (:107-196) drives QuickSlotButton's private select() and needs
	// GameScene/WndBag integration that is not exposed; not ported.

	btnWait = spd::makeRef<WaitTool>(this, 24, 0, 20, 26);
	btnWait->init();
	add(btnWait);
	btnWait->icon(176, 0, 16, 16);

	auto restButton = spd::makeRef<RestButton>(this);
	restButton->init();
	add(restButton);

	// TODO(Hero::handle): Java's hidden Button for the wait/pickup keybind
	// (:250-285) calls Hero.handle(cell), which the Hero port documents as
	// omitted (Hero.h). Hero::canSelfTrample() is ported, but the handler that
	// consumes it is not.

	btnSearch = spd::makeRef<SearchTool>(44, 0, 20, 26);
	btnSearch->init();
	add(btnSearch);
	btnSearch->icon(192, 0, 16, 16);

	btnInventory = spd::makeRef<InventoryTool>(0, 0, 24, 26);
	btnInventory->init();
	add(btnInventory);
	btnInventory->icon(160, 0, 16, 16);

	// TODO(inventory/bag selector buttons): Java's hidden inventory-selector
	// Button (:394-482) and five hidden bag buttons (:485-519) are not ported.
	// WndBag, WndQuickBag, WndUseItem, WndMessage, RadialMenu and InventoryPane
	// all exist now, but the buttons also need GameScene.cancel()/selectItem()
	// and the anonymous ItemSelector classes, which GameScene does not expose.

	pickedUp = spd::makeRef<PickedUpItem>();
	add(pickedUp);

	// Java constructor tail, after Component's createChildren():
	instance = this;
	height_ = btnInventory->height();
}

void Toolbar::layout() {
	float right = width_;

	int quickslotsToShow = 4;
	if (scenes::PixelScene::uiCamera->width > 152) quickslotsToShow++;
	if (scenes::PixelScene::uiCamera->width > 170) quickslotsToShow++;

	int startingSlot;
	if (SPDSettings::quickSwapper() && quickslotsToShow < 6) {
		quickslotsToShow = 3;
		startingSlot = swappedQuickslots ? 3 : 0;
		btnSwap->visible = true;
		btnSwap->active = lastEnabled;
		QuickSlotButton::lastVisible = 6;
	} else {
		startingSlot = 0;
		btnSwap->visible = false;
		btnSwap->active = false;
		btnSwap->setPos(
		    0, static_cast<float>(scenes::PixelScene::uiCamera->height));
		QuickSlotButton::lastVisible = quickslotsToShow;
	}
	int endingSlot = startingSlot + quickslotsToShow - 1;

	for (int i = 0; i < QuickSlot::SIZE; i++) {
		btnQuick[i]->visible = i >= startingSlot && i <= endingSlot;
		btnQuick[i]->enable(btnQuick[i]->visible && lastEnabled);
		if (i < startingSlot || i > endingSlot) {
			btnQuick[i]->setPos(
			    btnQuick[i]->left(),
			    static_cast<float>(scenes::PixelScene::uiCamera->height));
		}
	}

	if (SPDSettings::interfaceSize() > 0) {
		btnInventory->setPos(right - btnInventory->width(), y_);
		btnWait->setPos(btnInventory->left() - btnWait->width(), y_);
		btnSearch->setPos(btnWait->left() - btnSearch->width(), y_);

		right = btnSearch->left();
		for (int i = endingSlot; i >= startingSlot; i--) {
			if (i == endingSlot) {
				btnQuick[i]->border(0, 2);
				btnQuick[i]->frame(106, 0, 19, 24);
			} else if (i == 0) {
				btnQuick[i]->border(2, 1);
				btnQuick[i]->frame(86, 0, 20, 24);
			} else {
				btnQuick[i]->border(0, 1);
				btnQuick[i]->frame(88, 0, 18, 24);
			}
			btnQuick[i]->setPos(right - btnQuick[i]->width(), y_ + 2);
			right = btnQuick[i]->left();
		}

		// swap button never appears on larger interface sizes
		return;
	}

	for (int i = startingSlot; i <= endingSlot; i++) {
		if ((i == startingSlot && !SPDSettings::flipToolbar()) ||
		    (i == endingSlot && SPDSettings::flipToolbar())) {
			btnQuick[i]->border(0, 2);
			btnQuick[i]->frame(106, 0, 19, 24);
		} else if ((i == startingSlot && SPDSettings::flipToolbar()) ||
		           (i == endingSlot && !SPDSettings::flipToolbar())) {
			btnQuick[i]->border(2, 1);
			btnQuick[i]->frame(86, 0, 20, 24);
		} else {
			btnQuick[i]->border(0, 1);
			btnQuick[i]->frame(88, 0, 18, 24);
		}
	}

	float shift = 0;
	float toolbarWidth = 0;
	Mode mode = Mode::SPLIT;
	if (!modeFromString(SPDSettings::toolbarMode(), mode)) {
		// Java: Game.reportException(new IllegalArgumentException(...)).
		// Game has no reportException in the port; ShatteredPixelDungeon's
		// diagnostic sink is the equivalent and logs the same message.
		const std::string invalidMode =
		    "Invalid toolbar mode: " + SPDSettings::toolbarMode();
		ShatteredPixelDungeon::reportException(invalidMode.c_str());
		mode = scenes::PixelScene::landscape() ? Mode::GROUP : Mode::SPLIT;
	}
	switch (mode) {
		case Mode::SPLIT:
			btnWait->setPos(x_, y_);
			btnSearch->setPos(btnWait->right(), y_);

			btnInventory->setPos(right - btnInventory->width(), y_);

			// Java declares an unused `float left = 0;` here; omitted.

			btnQuick[startingSlot]->setPos(
			    btnInventory->left() - btnQuick[startingSlot]->width(),
			    y_ + 2);
			for (int i = startingSlot + 1; i <= endingSlot; i++) {
				btnQuick[i]->setPos(
				    btnQuick[i - 1]->left() - btnQuick[i]->width(), y_ + 2);
				shift = btnSearch->right() - btnQuick[i]->left();
			}

			if (btnSwap->visible) {
				btnSwap->setPos(
				    btnQuick[endingSlot]->left() - (btnSwap->width() - 2),
				    y_ + 3);
				shift = btnSearch->right() - btnSwap->left();
			}

			break;

		// center = group but.. well.. centered, so all we need to do is
		// pre-emptively set the right side further in.
		case Mode::CENTER:
			toolbarWidth = btnWait->width() + btnSearch->width() +
			               btnInventory->width();
			for (const auto& slot : btnQuick) {
				if (slot->visible) toolbarWidth += slot->width();
			}
			if (btnSwap->visible) toolbarWidth += btnSwap->width() - 2;
			right = (width_ + toolbarWidth) / 2;
			[[fallthrough]];

		case Mode::GROUP:
			btnWait->setPos(right - btnWait->width(), y_);
			btnSearch->setPos(btnWait->left() - btnSearch->width(), y_);
			btnInventory->setPos(btnSearch->left() - btnInventory->width(),
			                     y_);

			btnQuick[startingSlot]->setPos(
			    btnInventory->left() - btnQuick[startingSlot]->width(),
			    y_ + 2);
			for (int i = startingSlot + 1; i <= endingSlot; i++) {
				btnQuick[i]->setPos(
				    btnQuick[i - 1]->left() - btnQuick[i]->width(), y_ + 2);
				shift = -btnQuick[i]->left();
			}

			if (btnSwap->visible) {
				btnSwap->setPos(
				    btnQuick[endingSlot]->left() - (btnSwap->width() - 2),
				    y_ + 3);
				shift = -btnSwap->left();
			}

			break;
	}

	if (shift > 0) {
		shift /= 2;  // we want to center
		for (int i = startingSlot; i <= endingSlot; i++) {
			btnQuick[i]->setPos(btnQuick[i]->left() + shift,
			                    btnQuick[i]->top());
		}
		if (btnSwap->visible) {
			btnSwap->setPos(btnSwap->left() + shift, btnSwap->top());
		}
	}

	right = width_;

	if (SPDSettings::flipToolbar()) {
		btnWait->setPos(right - btnWait->right(), y_);
		btnSearch->setPos(right - btnSearch->right(), y_);
		btnInventory->setPos(right - btnInventory->right(), y_);

		for (int i = startingSlot; i <= endingSlot; i++) {
			btnQuick[i]->setPos(right - btnQuick[i]->right(), y_ + 2);
		}

		if (btnSwap->visible) {
			btnSwap->setPos(right - btnSwap->right(), y_ + 3);
		}
	}
}

void Toolbar::updateLayout() {
	if (instance != nullptr) instance->layout();
}

void Toolbar::update() {
	watabou::noosa::ui::Component::update();

	// Port guard: Java dereferences Dungeon.hero unconditionally.
	if (Dungeon::hero == nullptr) return;

	const bool enabled = Dungeon::hero->ready_ && Dungeon::hero->isAlive();
	if (lastEnabled != enabled) {
		lastEnabled = enabled;

		// Java iterates members and filters `instanceof Tool`; RTTI is off
		// on the RP2350 build, so the typed Tool refs are enabled directly.
		btnWait->enable(lastEnabled);
		btnSearch->enable(lastEnabled);
		btnInventory->enable(lastEnabled);
		for (auto& tool : btnQuick) tool->enable(lastEnabled);
		btnSwap->enable(lastEnabled);
	}

	if (!Dungeon::hero->isAlive()) {
		btnInventory->enable(true);
	}
}

void Toolbar::alpha(float value) {
	btnWait->alpha(value);
	btnSearch->alpha(value);
	btnInventory->alpha(value);
	for (auto& tool : btnQuick) tool->alpha(value);
	btnSwap->alpha(value);
}

void Toolbar::pickup(items::Item* item, int cell) {
	pickedUp->reset(item, cell, btnInventory->centerX(),
	                btnInventory->centerY());
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
