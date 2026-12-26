// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.scenes.TitleScene
// (SPN v4.0.3), implementation. TitleScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"

#include <algorithm>
#include <cmath>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BannerSprites.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Fireball.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Journal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/ChangesScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/HeroSelectScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/JournalScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/NewsScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/RankingsScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/StartScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/SupporterScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ExitButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TitleBackground.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndSettings.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Renderer.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/DeviceCompat.h"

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

// Java's anonymous Image over TITLE_GLOW inside create() (:125-140): its
// alpha pulses with sin(Game.elapsed), never above the title's own alpha, and
// it is drawn with the additive light blend mode.
class TitleGlow : public watabou::noosa::Image {
public:
	TitleGlow(const spd::Ref<watabou::noosa::Image>& src,
	          watabou::noosa::Image* title)
	    : watabou::noosa::Image(*src), title_(title) {}

	void update() override {
		watabou::noosa::Image::update();

		time_ += watabou::noosa::Game::elapsed;
		am = std::max(0.0f, std::sin(time_));
		if (title_ != nullptr) am = std::min(am, title_->am);
		if (time_ >= 1.5f * 3.14159265f) time_ = 0.0f;
	}

	void draw() override {
		// Java: Blending.setLightMode(); super.draw();
		//       Blending.setNormalMode();
		watabou::noosa::Renderer* renderer = watabou::noosa::Game::renderer();
		if (renderer != nullptr) {
			renderer->setLightMode();
			watabou::noosa::Image::draw();
			renderer->setNormalMode();
		} else {
			watabou::noosa::Image::draw();
		}
	}

private:
	watabou::noosa::Image* title_;
	float time_ = 0.0f;
};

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

spd::Ref<watabou::noosa::BitmapText> TitleScene::versionText() const {
	return versionText_;
}

spd::Ref<ui::TitleBackground> TitleScene::titleBackground() const {
	return titleBackground_;
}

spd::Ref<watabou::noosa::Image> TitleScene::titleBanner() const {
	return titleBanner_;
}

spd::Ref<watabou::noosa::Image> TitleScene::titleGlow() const {
	return titleGlow_;
}

spd::Ref<effects::Fireball> TitleScene::leftTorch() const { return leftTorch_; }

spd::Ref<effects::Fireball> TitleScene::rightTorch() const {
	return rightTorch_;
}

spd::Ref<ui::ExitButton> TitleScene::exitButton() const { return exitButton_; }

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

	// Dark dungeon backdrop filling the whole UI camera. Java has no flat
	// backdrop (TitleBackground covers the screen); the block stays as the
	// opaque base under the parallax layers and for headless frames where the
	// splash atlases are unavailable.
	background_ = spd::makeRef<watabou::noosa::ColorBlock>(
	    screenW, screenH, static_cast<int>(0xFF1A1C2Cu));
	background_->camera_ = ui;
	add(background_);

	// Java (:101-102): TitleBackground BG = new TitleBackground( w, h );
	// add( BG ). The four splashes/title atlases scroll behind everything.
	titleBackground_ = spd::makeRef<ui::TitleBackground>(
	    static_cast<int>(screenW), static_cast<int>(screenH));
	titleBackground_->camera_ = ui;
	add(titleBackground_);

	const bool isLandscape = landscape();

	// Java (:107-115): the banner logo, centred in the top region.
	titleBanner_ = effects::BannerSprites::get(
	    isLandscape ? effects::BannerSprites::Type::TITLE_LAND
	                : effects::BannerSprites::Type::TITLE_PORT);
	titleBanner_->camera_ = ui;
	const float topRegion =
	    std::max(titleBanner_->height - 6.0f, screenH * 0.45f);
	titleBanner_->x = (screenW - titleBanner_->width) / 2.0f;
	titleBanner_->y = 2.0f + (topRegion - titleBanner_->height) / 2.0f;
	align(titleBanner_.get());
	add(titleBanner_);

	// Java (:125-143): the glow over the banner, pulsing in light blend mode.
	titleGlow_ = spd::makeRef<TitleGlow>(
	    effects::BannerSprites::get(
	        isLandscape ? effects::BannerSprites::Type::TITLE_GLOW_LAND
	                    : effects::BannerSprites::Type::TITLE_GLOW_PORT),
	    titleBanner_.get());
	titleGlow_->camera_ = ui;
	titleGlow_->x = titleBanner_->x + (titleBanner_->width - titleGlow_->width) / 2.0f;
	titleGlow_->y = titleBanner_->y;
	add(titleGlow_);

	// Java (:117-123, :344-352): the two torches flanking the banner.
	const float torchInset = isLandscape ? 30.0f : 16.0f;
	const float torchDrop = isLandscape ? 35.0f : 70.0f;
	leftTorch_ = placeTorch(titleBanner_->x + torchInset,
	                       titleBanner_->y + torchDrop);
	rightTorch_ = placeTorch(titleBanner_->x + titleBanner_->width - torchInset,
	                        titleBanner_->y + torchDrop);

	// Keep titleText_ alive at y = 106 for existing unit tests, but hide both
	// shell fallback lines since the real logo banner renders above them.
	titleText_ =
	    spd::makeRef<watabou::noosa::BitmapText>("SHATTERED PIXEL DUNGEON");
	titleText_->setPixelSize(12);
	titleText_->measure();
	titleText_->hardlight(0xFFFF44);
	titleText_->camera_ = ui;
	titleText_->x = (screenW - titleText_->widthScaled()) / 2.0f;
	titleText_->y = 106.0f;
	align(titleText_.get());
	titleText_->visible = false;
	add(titleText_);

	subtitleText_ =
	    spd::makeRef<watabou::noosa::BitmapText>("C++17 PLAYABLE SHELL");
	subtitleText_->setPixelSize(7);
	subtitleText_->measure();
	subtitleText_->hardlight(0xCCCCCC);
	subtitleText_->camera_ = ui;
	subtitleText_->x = (screenW - subtitleText_->widthScaled()) / 2.0f;
	subtitleText_->y = 122.0f;
	align(subtitleText_.get());
	subtitleText_->visible = false;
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
	// its existing PLAY contract. navW fits all eight buttons on the 480 px
	// panel: 8 + 8*54 + 7*4 = 468.
	const float navY = screenH - 30.0f;
	const float navW = 54.0f;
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
	navX += navW + 4.0f;

	// Java's SettingsButton (:448-458): a StyledButton that opens WndSettings
	// on top of the scene instead of switching it.
	auto settingsButton = ui::StyledButton::create(
	    Chrome::Type::GREY_BUTTON_TR, "SETTINGS", 7);
	settingsButton->camera_ = ui;
	settingsButton->setRect(navX, navY, navW, navH);
	settingsButton->setOnClick(
	    [this]() { addToFront(spd::makeRef<windows::WndSettings>()); });
	add(settingsButton);

	// Java (:292-296): the desktop exit button, top-right. Its onClick now
	// recognises the title scene through Game::currentSceneFactory() and
	// quits instead of re-creating the title.
	if (watabou::utils::DeviceCompat::isDesktop()) {
		exitButton_ = spd::makeRef<ui::ExitButton>();
		exitButton_->camera_ = ui;
		exitButton_->setPos(screenW - exitButton_->width(), 0.0f);
		add(exitButton_);
	}

	// Java (:245-250): version = new BitmapText("v" + Game.version, pixelFont);
	// measure; hardlight(0x888888); bottom-right, with the desktop insets.
	versionText_ = spd::makeRef<watabou::noosa::BitmapText>(
	    std::string("v") + GAME_VERSION);
	versionText_->setPixelSize(6);
	versionText_->measure();
	versionText_->hardlight(0x888888);
	versionText_->camera_ = ui;
	const bool desktop = watabou::utils::DeviceCompat::isDesktop();
	versionText_->x = screenW - versionText_->widthScaled() -
	                  (desktop ? 4.0f : 8.0f);
	versionText_->y = screenH - versionText_->heightScaled() -
	                  (desktop ? 2.0f : 4.0f);
	align(versionText_.get());
	add(versionText_);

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
	versionText_ = nullptr;
	titleGlow_ = nullptr;
	titleBanner_ = nullptr;
	titleBackground_ = nullptr;
	leftTorch_ = nullptr;
	rightTorch_ = nullptr;
	background_ = nullptr;
	exitButton_ = nullptr;

	PixelScene::destroy();
}

// Java: private Fireball placeTorch( float x, float y ) (:344-352).
spd::Ref<effects::Fireball> TitleScene::placeTorch(float x, float y) {
	// Java's Fireball constructor loads the tall/short sheets itself. The
	// port injects them through Fireball::setTextures(); without the textures
	// Fireball's constructor creates nothing, so no torch is created
	// headlessly.
	const spd::Ref<watabou::noosa::Texture> tall =
	    watabou::noosa::Texture::get(Assets::Effects::FIREBALL_TALL);
	const spd::Ref<watabou::noosa::Texture> shortSheet =
	    watabou::noosa::Texture::get(Assets::Effects::FIREBALL_SHORT);
	if (tall == nullptr || shortSheet == nullptr) {
		return nullptr;
	}
	effects::Fireball::setTextures(tall, shortSheet);

	auto fb = spd::makeRef<effects::Fireball>();
	fb->camera_ = uiCamera.get();
	// Java: fb.x = x - fb.width()/2f; fb.y = y - fb.height().
	fb->x = x - fb->width / 2.0f;
	fb->y = y - fb->height;

	align(fb.get());
	add(fb);
	return fb;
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
