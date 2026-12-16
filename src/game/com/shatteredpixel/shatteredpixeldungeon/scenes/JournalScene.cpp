// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.JournalScene (SPN v4.0.3),
// implementation. JournalScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/JournalScene.h"

#include <algorithm>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TitleBackground.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/noosa/Audio.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

using ui::Icons;
using ui::RenderedTextBlock;
using ui::StyledButton;
using watabou::noosa::Camera;
using watabou::noosa::Image;
using watabou::noosa::NinePatch;
using watabou::noosa::ui::Component;

// Java: PixelScene.getCommonInsets() (not declared in the ported PixelScene).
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

// Java: Messages.get(JournalScene.class, ...). Messages normalises the key to
// "<binary name minus package>.<key>", so the record only needs the binary
// name (and its superclass chain when a key lives there).
const messages::MessageClass JOURNAL_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.JournalScene", nullptr};

// Java: Messages.get(WndJournal.BadgesTab.class, ...) and friends. The tabs
// themselves are not ported; the titles come from the same baked bundles.
const messages::MessageClass WND_JOURNAL_BADGES = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndJournal$BadgesTab",
    nullptr};
const messages::MessageClass WND_JOURNAL_CATALOG = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndJournal$CatalogTab",
    nullptr};
const messages::MessageClass WND_JOURNAL_GUIDE = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndJournal$GuideTab",
    nullptr};
const messages::MessageClass WND_JOURNAL_ALCHEMY = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndJournal$AlchemyTab",
    nullptr};

// Local stand-in for WndJournal's tabs: the Java tab title plus a placeholder
// line. The real tabs are scroll panes of badges/catalog/guide/alchemy content,
// which needs WndJournal (not ported).
class JournalTabPlaceholder : public Component {
public:
	JournalTabPlaceholder(const messages::MessageClass* cls,
	                      const char* titleKey, const char* javaName) {
		title_ = renderText(messages::Messages::get(cls, titleKey).str(), 9);
		title_->hardlight(ui::Window::TITLE_COLOR);
		add(title_);

		note_ = renderText(std::string(javaName) + " is not ported yet.", 6);
		note_->hardlight(0xCCCCCC);
		add(note_);
	}

protected:
	void layout() override {
		if (!title_ || !note_) return;
		title_->maxWidth(static_cast<int>(width_));
		title_->setPos(x_, y_);
		note_->maxWidth(static_cast<int>(width_));
		note_->setPos(x_, title_->bottom() + 4.0f);
	}

private:
	spd::Ref<RenderedTextBlock> title_;
	spd::Ref<RenderedTextBlock> note_;
};

// Local stand-in for windows.IconTitle (not ported): an icon followed by a
// label, with the reqWidth() the scene's centring needs. The health bar is
// omitted because nothing in this scene sets one.
class IconTitle : public Component {
public:
	IconTitle(spd::Ref<Image> icon, const std::string& label)
	    : icon_(std::move(icon)) {
		label_ = renderText(label, 9);
		label_->hardlight(ui::Window::TITLE_COLOR);
		label_->setHightlighting(false);
		add(icon_);
		add(label_);
	}

	// Java IconTitle.reqWidth(): the natural width, not the assigned size.
	float reqWidth() const {
		return (icon_ ? icon_->widthScaled() : 0.0f) + label_->width() + GAP;
	}

protected:
	void layout() override {
		if (icon_) {
			icon_->x = x_ + std::max(0.0f, 8.0f - icon_->widthScaled() / 2.0f);
			icon_->y = y_ + std::max(0.0f, 8.0f - icon_->heightScaled() / 2.0f);
			PixelScene::align(icon_.get());
		}

		const int imWidth =
		    static_cast<int>(std::max(icon_ ? icon_->widthScaled() : 0.0f, 16.0f));
		const int imHeight =
		    static_cast<int>(std::max(icon_ ? icon_->heightScaled() : 0.0f, 16.0f));

		label_->maxWidth(static_cast<int>(width_ - static_cast<float>(imWidth + GAP)));
		label_->setPos(x_ + static_cast<float>(imWidth) + GAP,
		               imHeight > label_->height()
		                   ? y_ + (static_cast<float>(imHeight) - label_->height()) / 2.0f
		                   : y_);
		PixelScene::align(label_.get());

		height_ = std::max(static_cast<float>(imHeight), label_->height());
	}

private:
	static constexpr float GAP = 2.0f;

	spd::Ref<Image> icon_;
	spd::Ref<RenderedTextBlock> label_;
};

// Local stand-in for ui.ExitButton (not ported). Java's width is 40 on
// landscape touch screens and 20 otherwise; every port target is desktop, so
// the 20x20 branch is the only one.
class ExitButton : public ui::IconButton {
public:
	ExitButton() : IconButton(ui::get(Icons::EXIT)) {
		init();
		setSize(20.0f, 20.0f);
	}

protected:
	void onClick() override {
		ShatteredPixelDungeon::switchNoFade(TitleScene::createScene);
	}

	watabou::input::GameAction keyAction() override {
		return watabou::input::GameAction::back();
	}
};

}  // namespace

// Java: private static int lastIDX = 0;
int JournalScene::lastIDX = 0;

spd::Ref<watabou::noosa::Scene> JournalScene::createScene() {
	return spd::makeRef<JournalScene>();
}

// Java: public void create()
void JournalScene::create() {
	PixelScene::create();

	Dungeon::hero = nullptr;

	// SEAM(Badges, Journal): Java loads the global profiles here. Their C++
	// loadGlobal() reaches the unported file layer (a loud stub), so the host
	// restores the profile before entering the scene instead.
	//
	// SEAM(Potion, Scroll, Ring): clearColors()/clearLabels()/clearGems() are
	// not declared in the headless item bases; the ItemStatusHandler that owns
	// them is the documented identification seam.
	//
	// SEAM(TerrainFeaturesTilemap): not ported, so the texture re-init is
	// omitted. Nothing below reads it.

	// Java: Music.INSTANCE.playTracks({THEME_1, THEME_2}, {1, 1}, false).
	// The port only has Music::play(path); the second track and the loop flag
	// are dropped.
	watabou::noosa::Music::instance().play(Assets::Music::THEME_1);

	if (uiCamera) uiCamera->visible = false;

	int w = Camera::main->width;
	int h = Camera::main->height;

	const watabou::utils::RectF insets = commonInsets();

	auto bg = spd::makeRef<ui::TitleBackground>(w, h);
	// background added later

	w = static_cast<int>(static_cast<float>(w) - (insets.left + insets.right));
	h = static_cast<int>(static_cast<float>(h) - (insets.top + insets.bottom));

	const float top = 20;

	auto title = spd::makeRef<IconTitle>(
	    ui::get(Icons::JOURNAL),
	    messages::Messages::get(&JOURNAL_SCENE, "title").str());
	title->setSize(200, 0);
	title->setPos(insets.left +
	                  (static_cast<float>(w) - title->reqWidth()) / 2.0f,
	              insets.top + (top - title->height()) / 2.0f);
	align(title.get());
	add(title);

	auto panel = Chrome::get(Chrome::Type::TOAST);

	const int pw = (landscape() ? WIDTH_L : WIDTH_P) + panel->marginHor();
	const int ph = h - 50 + panel->marginVer();

	panel->size(static_cast<float>(pw), static_cast<float>(ph));
	panel->x = insets.left + (static_cast<float>(w) - static_cast<float>(pw)) / 2.0f;
	panel->y = insets.top + top;
	add(panel);

	// SEAM(WndJournal): each Java tab is a WndJournal.*Tab. The local
	// placeholder keeps the tab identity and its Messages title.
	spd::Ref<Component> tab;
	switch (lastIDX) {
	case 1:
		tab = spd::makeRef<JournalTabPlaceholder>(
		    &WND_JOURNAL_CATALOG, "title", "WndJournal.CatalogTab");
		break;
	case 2:
		tab = spd::makeRef<JournalTabPlaceholder>(
		    &WND_JOURNAL_GUIDE, "title", "WndJournal.GuideTab");
		break;
	case 3:
		tab = spd::makeRef<JournalTabPlaceholder>(
		    &WND_JOURNAL_ALCHEMY, "title", "WndJournal.AlchemyTab");
		break;
	case 0:
	default:
		tab = spd::makeRef<JournalTabPlaceholder>(
		    &WND_JOURNAL_BADGES, "title", "WndJournal.BadgesTab");
		break;
	}
	add(tab);
	tab->setRect(panel->x + static_cast<float>(panel->marginLeft()),
	             panel->y + static_cast<float>(panel->marginTop()),
	             panel->width - static_cast<float>(panel->marginHor()),
	             panel->height - static_cast<float>(panel->marginVer()));

	// Java's four anonymous StyledButtons differ only in index, icon and
	// hoverText(); the callback carries the shared body.
	auto makeTabButton = [](int idx, spd::Ref<Image> icon) {
		auto button = StyledButton::create(Chrome::Type::GREY_BUTTON_TR, "");
		button->icon(std::move(icon));
		button->setOnClick([idx]() {
			if (JournalScene::lastIDX != idx) {
				JournalScene::lastIDX = idx;
			}
			ShatteredPixelDungeon::seamlessResetScene();
		});
		return button;
	};

	auto btnBadges = makeTabButton(0, ui::get(Icons::BADGES));
	btnBadges->setRect(panel->x, panel->y + static_cast<float>(ph) - 3.0f,
	                   static_cast<float>(pw) / 4.0f + 1.5f,
	                   lastIDX == 0 ? 25.0f : 20.0f);
	align(btnBadges.get());
	if (lastIDX != 0) btnBadges->icon()->brightness(0.6f);
	addToBack(btnBadges);

	auto btnCatalog = makeTabButton(1, ui::get(Icons::CATALOG));
	btnCatalog->setRect(btnBadges->right() - 2.0f, btnBadges->top(),
	                    static_cast<float>(pw) / 4.0f + 1.5f,
	                    lastIDX == 1 ? 25.0f : 20.0f);
	align(btnCatalog.get());
	if (lastIDX != 1) btnCatalog->icon()->brightness(0.6f);
	addToBack(btnCatalog);

	auto btnGuide = makeTabButton(
	    2, spd::makeRef<sprites::ItemSprite>(sprites::ItemSpriteSheet::MASTERY));
	btnGuide->setRect(btnCatalog->right() - 2.0f, btnBadges->top(),
	                  static_cast<float>(pw) / 4.0f + 1.5f,
	                  lastIDX == 2 ? 25.0f : 20.0f);
	align(btnGuide.get());
	if (lastIDX != 2) btnGuide->icon()->brightness(0.6f);
	addToBack(btnGuide);

	auto btnAlchemy = makeTabButton(3, ui::get(Icons::ALCHEMY));
	btnAlchemy->setRect(btnGuide->right() - 2.0f, btnBadges->top(),
	                    static_cast<float>(pw) / 4.0f + 1.5f,
	                    lastIDX == 3 ? 25.0f : 20.0f);
	align(btnAlchemy.get());
	if (lastIDX != 3) btnAlchemy->icon()->brightness(0.6f);
	addToBack(btnAlchemy);

	addToBack(bg);

	auto btnExit = spd::makeRef<ExitButton>();
	btnExit->setPos(insets.left + static_cast<float>(w) - btnExit->width(),
	                insets.top);
	add(btnExit);

	fadeIn();
}

// Java: public void destroy() -- saves the badges profile first.
void JournalScene::destroy() {
	// SEAM(Badges): Java calls Badges.saveGlobal() here; the file write is a
	// loud stub in this build, so the host persists the profile instead.
	PixelScene::destroy();
}

// Java: protected void onBackPressed()
void JournalScene::onBackPressed() {
	ShatteredPixelDungeon::switchNoFade(TitleScene::createScene);
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
