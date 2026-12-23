// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.JournalScene (SPN v4.0.3),
// implementation. JournalScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/JournalScene.h"

#include <algorithm>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Journal.h"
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournal.h"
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
using ui::StyledButton;
using watabou::noosa::Camera;
using watabou::noosa::Image;
using watabou::noosa::NinePatch;

// Java: PixelScene.getCommonInsets() (not declared in the ported PixelScene).
// The HAL has no system bars, cutouts or safe insets, so every edge is 0.
watabou::utils::RectF commonInsets() {
	return watabou::utils::RectF(0, 0, 0, 0);
}

// Java: Messages.get(JournalScene.class, ...). Messages normalises the key to
// "<binary name minus package>.<key>", so the record only needs the binary
// name (and its superclass chain when a key lives there).
const messages::MessageClass JOURNAL_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.JournalScene", nullptr};

// windows::IconTitle (the real port of Java's title bar) is used below.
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

	// Java: Badges.loadGlobal(); Journal.loadGlobal(); A missing save file
	// initialises an empty profile, so this never aborts on first run.
	Badges::loadGlobal();
	journal::Journal::loadGlobal();
	// Java: Potion.clearColors(); Scroll.clearLabels(); Ring.clearGems();
	items::Potion::clearColors();
	items::Scroll::clearLabels();
	items::Ring::clearGems();
	//
	// Java then does `new TerrainFeaturesTilemap(new SparseArray<>(),
	// new SparseArray<>())` to re-initialise the feature texture after a
	// possible GL context loss. The port's feature atlas is a cached
	// Texture::get and the tilemap instance is owned by GameScene, so there is
	// no texture-loss path to re-initialise here (TerrainFeaturesTilemap IS
	// ported). Nothing below reads it.

	// Java: Music.INSTANCE.playTracks({THEME_1, THEME_2}, {1, 1}, false).
	const char* const tracks[] = {Assets::Music::THEME_1,
	                              Assets::Music::THEME_2};
	const float volumes[] = {1.0f, 1.0f};
	watabou::noosa::Music::instance().playTracks(tracks, volumes, 2, false);

	if (uiCamera) uiCamera->visible = false;

	int w = Camera::main->width;
	int h = Camera::main->height;

	const watabou::utils::RectF insets = commonInsets();

	auto bg = spd::makeRef<ui::TitleBackground>(w, h);
	// background added later

	w = static_cast<int>(static_cast<float>(w) - (insets.left + insets.right));
	h = static_cast<int>(static_cast<float>(h) - (insets.top + insets.bottom));

	const float top = 20;

	auto title = spd::makeRef<windows::IconTitle>(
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

	// Java constructs the selected WndJournal tab directly; the tab classes
	// are private to WndJournal.cpp, so the factory builds, init()s, adds,
	// lays out and refreshes it (see WndJournal::createSceneTab).
	windows::WndJournal::createSceneTab(
	    *this, lastIDX, panel->x + static_cast<float>(panel->marginLeft()),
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
	Badges::saveGlobal();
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
