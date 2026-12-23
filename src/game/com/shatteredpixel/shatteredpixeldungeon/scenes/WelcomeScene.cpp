// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.WelcomeScene (SPN v4.0.3),
// implementation. WelcomeScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/WelcomeScene.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BannerSprites.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Fireball.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/ChangesScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TitleBackground.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndHardNotification.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndSettings.h"
#include "game/com/watabou/input/ControllerHandler.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/audio/Music.h"
#include "game/com/watabou/utils/FileUtils.h"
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
using ui::TitleBackground;
using watabou::noosa::Bitmap;
using watabou::noosa::Camera;
using watabou::noosa::ColorBlock;
using watabou::noosa::Game;
using watabou::noosa::Image;
using watabou::noosa::Texture;

// Java: private static final int LATEST_UPDATE = ShatteredPixelDungeon.v4_0_0;
constexpr int LATEST_UPDATE = ShatteredPixelDungeon::v4_0_0;

// Java: private static boolean triedCleaningTemp = false; (:62). File-local
// here because only this implementation touches it.
bool triedCleaningTemp = false;

// Java: Messages.get(WelcomeScene.class, ...) and Messages.get(this, ...).
// The key is normalised to "<binary name minus package>.<key>", so each record
// only needs the binary name and its superclass chain.
const messages::MessageClass GROUP = {"com.watabou.noosa.Group", nullptr};
const messages::MessageClass SCENE = {"com.watabou.noosa.Scene", &GROUP};
const messages::MessageClass PIXEL_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.PixelScene", &SCENE};
const messages::MessageClass WELCOME_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.WelcomeScene",
    &PIXEL_SCENE};
const messages::MessageClass TITLE_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.TitleScene",
    &PIXEL_SCENE};
const messages::MessageClass WINDOW = {
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", nullptr};
const messages::MessageClass WND_ERROR = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndError", &WINDOW};

// SEAM: ShatteredPixelDungeon.versionCode is a runtime platform value in
// Java; the port only carries the release constants.
int currentVersionCode() {
	return ShatteredPixelDungeon::v4_0_0;
}

// Java: FileUtils.cleanTempFiles(). FileUtils is ported; an unwritable or
// unconfigured root simply lists nothing and reports false.
bool cleanTempFiles() {
	return watabou::utils::FileUtils::cleanTempFiles();
}

// Java: ControllerHandler.isControllerConnected(). The handler is ported; the
// HAL has no controller backend on PC, so it reports connected only when one
// marks it active.
bool controllerConnected() {
	return watabou::input::ControllerHandler::isControllerConnected();
}

// Java: PixelScene.getCommonInsets() (not declared in the ported
// PixelScene.h). The HAL has no system bars, cutouts or safe insets.
watabou::utils::RectF commonInsets() {
	return watabou::utils::RectF(0, 0, 0, 0);
}

// Java: TextureCache.get( Assets.Interfaces.BANNERS ). The banner atlas is a
// staged PNG and the decoder is ported, so the real 512x256 sheet resolves
// through the HAL asset loader. A failed lookup is never cached (the UiAtlas
// rule); the neutral stand-in keeps the real atlas size while there is no
// loader (headless), so every BannerSprites rect stays Java-exact.
const spd::Ref<Texture>& bannersTexture() {
	static spd::Ref<Texture> resolved;
	static spd::Ref<Texture> fallback;
	if (resolved == nullptr) {
		resolved = Texture::get(Assets::Interfaces::BANNERS);
	}
	if (resolved != nullptr) return resolved;
	if (fallback == nullptr) {
		fallback =
		    spd::makeRef<Texture>(spd::makeRef<Bitmap>(512, 256, 0xFF808080u));
	}
	return fallback;
}

// Java's anonymous Image subclass for the pulsing title glow (:129-143).
class GlowSigns : public Image {
public:
	explicit GlowSigns(const Image& src) : Image(src) {}

	void update() override {
		Image::update();
		time += Game::elapsed;
		am = std::max(0.0f, static_cast<float>(std::sin(time)));
		if (time >= 1.5f * 3.14159265358979323846) time = 0;
	}

	void draw() override {
		// Java wraps this in Blending.setLightMode()/setNormalMode(); the
		// software renderer has no light blend mode (the same seam as
		// PixelScene::Fader), so this is the plain image draw.
		Image::draw();
	}

private:
	float time = 0;
};

// Java's anonymous WndHardNotification in the temp-clean branch (:71-82).
class TempCleanNotification : public windows::WndHardNotification {
public:
	TempCleanNotification(spd::Ref<Image> icon, const std::string& title,
	                      const std::string& message,
	                      const std::string& button, int time)
	    : WndHardNotification(std::move(icon), title, message, button, time) {}

	void hide() override {
		WndHardNotification::hide();
		triedCleaningTemp = true;
		Game::resetScene();
	}
};

// Java's anonymous WndHardNotification for the controller hint (:227-236).
class ControllerNotification : public windows::WndHardNotification {
public:
	ControllerNotification(spd::Ref<Image> icon, const std::string& title,
	                       const std::string& message,
	                       const std::string& button)
	    : WndHardNotification(std::move(icon), title, message, button, 0) {}

	void onBackPressed() override {
		// Do nothing, must press the okay button.
	}
};

}  // namespace

spd::Ref<watabou::noosa::Scene> WelcomeScene::createScene() {
	return spd::makeRef<WelcomeScene>();
}

void WelcomeScene::setHeroSelectSceneFactory(Game::SceneFactory factory) {
	heroSelectSceneFactory_ = factory;
}

Game::SceneFactory WelcomeScene::heroSelectSceneFactory() {
	return heroSelectSceneFactory_;
}

spd::Ref<watabou::noosa::Image> WelcomeScene::titleBanner() const {
	return title_;
}
spd::Ref<effects::Fireball> WelcomeScene::leftTorch() const {
	return leftTorch_;
}
spd::Ref<effects::Fireball> WelcomeScene::rightTorch() const {
	return rightTorch_;
}

// Java: public void create() (:64-242)
void WelcomeScene::create() {
	PixelScene::create();

	const int previousVersion = SPDSettings::version();

	if (!triedCleaningTemp && cleanTempFiles()) {
		add(spd::makeRef<TempCleanNotification>(
		    ui::get(Icons::WARNING),
		    messages::Messages::get(&WND_ERROR, "title").str(),
		    messages::Messages::get(&WELCOME_SCENE, "save_warning").str(),
		    messages::Messages::get(&WELCOME_SCENE, "continue").str(), 5));
		return;
	}

	if (currentVersionCode() == previousVersion && !SPDSettings::intro()) {
		ShatteredPixelDungeon::switchNoFade(TitleScene::createScene);
		return;
	}

	// Java: Music.INSTANCE.playTracks(
	//     new String[]{THEME_1, THEME_2}, new float[]{1, 1}, false).
	const char* const tracks[] = {Assets::Music::THEME_1,
	                              Assets::Music::THEME_2};
	const float chances[] = {1.0f, 1.0f};
	watabou::noosa::Music::instance().playTracks(tracks, chances, 2, false);

	if (uiCamera != nullptr) uiCamera->visible = false;

	int w = Camera::main->width;
	int h = Camera::main->height;
	const watabou::utils::RectF insets = commonInsets();

	auto BG = spd::makeRef<TitleBackground>(w, h);
	add(BG);

	// darkens the arches
	add(spd::makeRef<ColorBlock>(static_cast<float>(w), static_cast<float>(h),
	                             static_cast<int>(0x44000000u)));

	w = static_cast<int>(w - (insets.left + insets.right));
	h = static_cast<int>(h - (insets.top + insets.bottom));

	title_ = effects::BannerSprites::get(
	    landscape() ? effects::BannerSprites::Type::TITLE_LAND
	                : effects::BannerSprites::Type::TITLE_PORT,
	    bannersTexture());
	add(title_);

	// Java reads the raw `height` field here, not height().
	const float topRegion =
	    std::max(title_->height - 6.0f, static_cast<float>(h) * 0.45f);

	title_->x = insets.left + (w - title_->widthScaled()) / 2.0f;
	title_->y = insets.top + 2 + (topRegion - title_->heightScaled()) / 2.0f;

	align(title_.get());

	if (landscape()) {
		leftTorch_ = placeTorch(title_->x + 30, title_->y + 35);
		rightTorch_ =
		    placeTorch(title_->x + title_->widthScaled() - 30, title_->y + 35);
	} else {
		leftTorch_ = placeTorch(title_->x + 16, title_->y + 70);
		rightTorch_ =
		    placeTorch(title_->x + title_->widthScaled() - 16, title_->y + 70);
	}

	auto signs = spd::makeRef<GlowSigns>(*effects::BannerSprites::get(
	    landscape() ? effects::BannerSprites::Type::TITLE_GLOW_LAND
	                : effects::BannerSprites::Type::TITLE_GLOW_PORT,
	    bannersTexture()));
	signs->x = title_->x + (title_->widthScaled() - signs->widthScaled()) / 2.0f;
	signs->y = title_->y;
	add(signs);

	auto okay = StyledButton::create(
	    Chrome::Type::GREY_BUTTON_TR,
	    messages::Messages::get(&WELCOME_SCENE, "continue").str());
	okay->setOnClick([this, previousVersion]() {
		if (previousVersion == 0 || SPDSettings::intro()) {
			if (previousVersion > 0) {
				updateVersion(previousVersion);
			}

			SPDSettings::version(currentVersionCode());
			GamesInProgress::selectedClass = std::nullopt;
			GamesInProgress::curSlot = GamesInProgress::firstEmpty();
			if (GamesInProgress::curSlot == -1 ||
			    Rankings::INSTANCE.totalNumber > 0) {
				SPDSettings::intro(false);
				Game::switchScene(TitleScene::createScene);
			} else {
				const Game::SceneFactory next = heroSelectSceneFactory();
				Game::switchScene(next != nullptr ? next
				                                  : TitleScene::createScene);
			}
		} else {
			updateVersion(previousVersion);
			Game::switchScene(TitleScene::createScene);
		}
	});

	const float buttonY =
	    insets.top +
	    std::min(topRegion + (landscape() ? 60.0f : 120.0f),
	             static_cast<float>(h - 24));

	const float buttonAreaWidth =
	    landscape() ? PixelScene::MIN_WIDTH_L - 6 : PixelScene::MIN_WIDTH_P - 2;
	const float btnAreaLeft = insets.left + (w - buttonAreaWidth) / 2.0f;
	if (previousVersion != 0 && !SPDSettings::intro()) {
		auto changes = StyledButton::create(
		    Chrome::Type::GREY_BUTTON_TR,
		    messages::Messages::get(&TITLE_SCENE, "changes").str());
		changes->setOnClick([this, previousVersion]() {
			updateVersion(previousVersion);
			Game::switchScene(ChangesScene::createScene);
		});
		okay->setRect(btnAreaLeft, buttonY, (buttonAreaWidth / 2) - 1, 20);
		add(okay);

		changes->setRect(okay->right() + 1, buttonY, okay->width(), 20);
		changes->icon(ui::get(Icons::CHANGES));
		add(changes);
	} else {
		okay->text(messages::Messages::get(&TITLE_SCENE, "enter").str());
		okay->setRect(btnAreaLeft, buttonY, buttonAreaWidth, 20);
		okay->icon(ui::get(Icons::ENTER));
		add(okay);
	}

	auto text = spd::makeRef<RenderedTextBlock>(6);
	text->zoom(PixelScene::defaultZoom);
	std::string message;
	if (previousVersion == 0 || SPDSettings::intro()) {
		message = journal::Document::pageBody(journal::Document::INTROS, 0).str();
	} else if (previousVersion <= currentVersionCode()) {
		if (previousVersion < LATEST_UPDATE) {
			message = messages::Messages::get(&WELCOME_SCENE, "update_intro").str();
			message +=
			    "\n\n" + messages::Messages::get(&WELCOME_SCENE, "update_msg").str();
		} else {
			// TODO: change the messages here in accordance with the type of
			// patch.
			message = messages::Messages::get(&WELCOME_SCENE, "patch_intro").str();
			message += "\n";
			message +=
			    "\n" + messages::Messages::get(&WELCOME_SCENE, "patch_balance").str();
			message += "\n" +
			           messages::Messages::get(&WELCOME_SCENE, "patch_bugfixes")
			               .str();
			message +=
			    "\n" + messages::Messages::get(&WELCOME_SCENE, "patch_translations")
			               .str();
		}
	} else {
		message = messages::Messages::get(&WELCOME_SCENE, "what_msg").str();
	}

	text->text(message, std::min(w - 20, 300));
	const float titleBottom = title_->y + title_->heightScaled();
	const float textSpace = okay->top() - titleBottom - 4;
	text->setPos(insets.left + (w - text->width()) / 2.0f,
	             (titleBottom + 2) + (textSpace - text->height()) / 2);
	add(text);

	if (SPDSettings::intro() && controllerConnected()) {
		addToFront(spd::makeRef<ControllerNotification>(
		    ui::get(Icons::CONTROLLER),
		    messages::Messages::get(&WELCOME_SCENE, "controller_title").str(),
		    messages::Messages::get(&WELCOME_SCENE, "controller_body").str(),
		    messages::Messages::get(&WELCOME_SCENE, "controller_okay").str()));
	}

	if (messages::Messages::languageCode() == "ar") {
		// Java: addToFront(new WndSettings.WndArabicWarn()).
		addToFront(windows::WndSettings::arabicWarn());
	}
}

// Java: private void placeTorch( float x, float y ) (:244-251)
spd::Ref<effects::Fireball> WelcomeScene::placeTorch(float x, float y) {
	// Java: Fireball fb = new Fireball();
	// The constructor resolves effects/fireball-tall.png (landscape) or
	// -short.png (portrait) through Texture::get, or adopts the sheets a
	// previous Fireball::setTextures() injected (TitleScene does the same).
	auto fb = spd::makeRef<effects::Fireball>();
	// Java: fb.x = x - fb.width()/2f; fb.y = y - fb.height();
	fb->x = x - fb->width / 2.0f;
	fb->y = y - fb->height;

	// Java: align(fb); add(fb); -- no explicit camera, so the fireball joins
	// the scene on the main camera exactly like Java.
	align(fb.get());
	add(fb);
	return fb;
}

// Java: private void updateVersion( int previousVersion ) (:253-298)
void WelcomeScene::updateVersion(int previousVersion) {
	if (previousVersion < LATEST_UPDATE) {
		// Java: Badges.loadGlobal(); Journal.loadGlobal();
		//       Rankings.INSTANCE.load(); load/save each record and the
		//       latest daily; sort; save(); on failure delete the file.
		//       Badges.saveGlobal(true); Journal.saveGlobal(true);
		//
		// SEAM(Rankings): Rankings::load()/save() are ported, and so are
		// saveGameData/loadGameData -- except loadGameData's
		// Belongings.identify() tail (Belongings has no identify() in the
		// port). The migration rewrites every profile (Badges.saveGlobal(true)
		// / Journal.saveGlobal(true)), so running half of it could overwrite a
		// real save. It stays dormant; the representable state reset below is
		// kept.
		Dungeon::daily = false;
		Dungeon::dailyReplay = false;
	}

	SPDSettings::version(currentVersionCode());
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
