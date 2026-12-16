// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.scenes.TitleScene
// (SPN v4.0.3), implementation. TitleScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Journal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/ChangesScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/HeroSelectScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/JournalScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/NewsScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/RankingsScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/StartScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/SupporterScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/ColorBlock.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

// Centres one BitmapText line inside a Window's interior coordinate space and
// attaches it. Window::camera() is the private window camera the chrome is
// positioned in, so x/y are interior pixels (0..width/0..height).
void addWindowLine(ui::Window* wnd, const std::string& str, int pxSize,
                   int color, float y) {
	if (wnd == nullptr) return;

	auto line = spd::makeRef<watabou::noosa::BitmapText>(str);
	line->setPixelSize(pxSize);
	line->measure();
	line->hardlight(color);
	line->x = (static_cast<float>(wnd->width()) - line->widthScaled()) / 2.0f;
	line->y = y;
	wnd->add(line);
}

}  // namespace

spd::Ref<watabou::noosa::Scene> TitleScene::createScene() {
	return spd::makeRef<TitleScene>();
}

void TitleScene::setPlaySceneFactory(
    watabou::noosa::Game::SceneFactory factory) {
	playSceneFactory_ = factory;
}

watabou::noosa::Game::SceneFactory TitleScene::playSceneFactory() {
	return playSceneFactory_;
}

spd::Ref<ui::RedButton> TitleScene::playButton() const {
	return playButton_;
}

spd::Ref<ui::StyledButton> TitleScene::aboutButton() const {
	return aboutButton_;
}

spd::Ref<watabou::noosa::BitmapText> TitleScene::titleText() const {
	return titleText_;
}

// Java (:85-305). The parts that depend on unported assets and settings
// (banners, torches, music, badges, news/update services) are replaced by the
// shell layout described in TitleScene.h.
void TitleScene::create() {
	PixelScene::create();
	inGameScene = false;

	watabou::noosa::Camera* ui = uiCamera.get();
	const float screenW =
	    ui != nullptr ? static_cast<float>(ui->width)
	                  : static_cast<float>(watabou::noosa::Game::width);
	const float screenH =
	    ui != nullptr ? static_cast<float>(ui->height)
	                  : static_cast<float>(watabou::noosa::Game::height);

	// Dark dungeon backdrop filling the whole UI camera.
	background_ = spd::makeRef<watabou::noosa::ColorBlock>(
	    screenW, screenH, static_cast<int>(0xFF1A1C2Cu));
	background_->camera_ = ui;
	add(background_);

	// Title and subtitle, centred on the UI camera.
	titleText_ =
	    spd::makeRef<watabou::noosa::BitmapText>("SHATTERED PIXEL DUNGEON");
	titleText_->setPixelSize(12);
	titleText_->measure();
	titleText_->hardlight(0xFFFF44);
	titleText_->camera_ = ui;
	titleText_->x = (screenW - titleText_->widthScaled()) / 2.0f;
	titleText_->y = 52.0f;
	align(titleText_.get());
	add(titleText_);

	subtitleText_ =
	    spd::makeRef<watabou::noosa::BitmapText>("C++17 PLAYABLE SHELL");
	subtitleText_->setPixelSize(7);
	subtitleText_->measure();
	subtitleText_->hardlight(0xCCCCCC);
	subtitleText_->camera_ = ui;
	subtitleText_->x = (screenW - subtitleText_->widthScaled()) / 2.0f;
	subtitleText_->y = 72.0f;
	align(subtitleText_.get());
	add(subtitleText_);

	const float buttonW = 96.0f;
	const float buttonH = 20.0f;
	const float buttonX = (screenW - buttonW) / 2.0f;

	// PLAY. camera_ is set before setRect() so Button::layout() and the
	// PointerArea it owns both resolve to uiCamera, the same camera the
	// widget is drawn with.
	playButton_ = ui::RedButton::create("PLAY", 9);
	playButton_->camera_ = ui;
	playButton_->setRect(buttonX, 140.0f, buttonW, buttonH);
	playButton_->setOnClick([this]() { onPlay(); });
	add(playButton_);

	// ABOUT. Same camera contract as PLAY.
	aboutButton_ = ui::StyledButton::create(
	    Chrome::Type::GREY_BUTTON_TR, "ABOUT", 9);
	aboutButton_->camera_ = ui;
	aboutButton_->setRect(buttonX, 172.0f, buttonW, buttonH);
	aboutButton_->setOnClick([this]() { onAbout(); });
	add(aboutButton_);

	// Navigation row for the real menu scenes (Java's support/rankings/
	// journal/news/changes/settings buttons). PLAY stays pinned to the
	// playSceneFactory seam; these are separate controls so the shell keeps
	// its existing PLAY contract.
	const float navY = screenH - 30.0f;
	const float navW = 62.0f;
	const float navH = 18.0f;
	float navX = 8.0f;
	auto addNav = [&](const char* label,
	                  watabou::noosa::Game::SceneFactory factory) {
		auto btn = ui::StyledButton::create(Chrome::Type::GREY_BUTTON_TR,
		                                   label, 7);
		btn->camera_ = ui;
		btn->setRect(navX, navY, navW, navH);
		btn->setOnClick([factory]() { PixelScene::switchNoFade(factory); });
		add(btn);
		navX += navW + 4.0f;
	};
	addNav("START", &StartScene::createScene);
	addNav("HERO", &HeroSelectScene::createScene);
	addNav("CHANGES", &ChangesScene::createScene);
	addNav("JOURNAL", &JournalScene::createScene);
	addNav("RANKINGS", &RankingsScene::createScene);

	auto newsButton = ui::StyledButton::create(Chrome::Type::GREY_BUTTON_TR,
	                                          "NEWS", 7);
	newsButton->camera_ = ui;
	newsButton->setRect(navX, navY, navW, navH);
	newsButton->setOnClick(
	    []() { PixelScene::switchNoFade(&NewsScene::createScene); });
	add(newsButton);
	navX += navW + 4.0f;

	auto supportButton = ui::StyledButton::create(
	    Chrome::Type::GREY_BUTTON_TR, "SUPPORT", 7);
	supportButton->camera_ = ui;
	supportButton->setRect(navX, navY, navW, navH);
	supportButton->setOnClick(
	    []() { PixelScene::switchNoFade(&SupporterScene::createScene); });
	add(supportButton);

	// Java: Badges.loadGlobal(); Journal is loaded as well so every shell
	// entry scene sees both profiles initialised (a missing file is empty).
	Badges::loadGlobal();
	journal::Journal::loadGlobal();

	fadeIn();
}

void TitleScene::destroy() {
	playButton_ = nullptr;
	aboutButton_ = nullptr;
	titleText_ = nullptr;
	subtitleText_ = nullptr;
	background_ = nullptr;

	PixelScene::destroy();
}

void TitleScene::onPlay() {
	if (playSceneFactory_ != nullptr) {
		watabou::noosa::Game::switchScene(playSceneFactory_);
		return;
	}

	// Never a silent no-op: without a wired scene the shell says so.
	showMessage("SHATTERED PIXEL DUNGEON", "NO GAME SCENE WIRED",
	            ui::Window::TITLE_COLOR, ui::Window::WHITE);
}

void TitleScene::onAbout() {
	showMessage("SHATTERED PIXEL DUNGEON", "4.0.3 C++17 PORT",
	            ui::Window::TITLE_COLOR, ui::Window::WHITE);
}

void TitleScene::showMessage(const std::string& heading,
                             const std::string& body, int headingColor,
                             int bodyColor) {
	auto wnd = spd::makeRef<ui::Window>(160, 64);
	addWindowLine(wnd.get(), heading, 7, headingColor, 12.0f);
	addWindowLine(wnd.get(), body, 7, bodyColor, 34.0f);
	addToFront(wnd);
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
