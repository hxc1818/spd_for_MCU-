// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.InterlevelScene (SPN v4.0.3),
// implementation. InterlevelScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/ShadowBox.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/LostBackpack.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/SkeletonKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Chasm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/StartScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/GameLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TitleBackground.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/UiAtlas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndError.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/tweeners/Tweener.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/DeviceCompat.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

using watabou::noosa::Bitmap;
using watabou::noosa::Camera;
using watabou::noosa::Game;
using watabou::noosa::Image;
using watabou::noosa::Texture;

// The Java binary names the Buff registry keys on. Each class's own
// javaClassName() is implemented with a private constant in its .cpp, so the
// name is repeated here for Buff::affect / Char::buff lookups.
constexpr const char* CHASM_FALLING_NAME =
    "com.shatteredpixel.shatteredpixeldungeon.levels.features.Chasm$Falling";
constexpr const char* SKELETON_KEY_TRACKER_NAME =
    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.SkeletonKey$"
    "KeyReplacementTracker";

// Java's Class records for Messages.get: the scene, its PixelScene superclass,
// and the nested Mode enum (the key prefix is the binary name).
const messages::MessageClass PIXEL_SCENE_MESSAGE_CLASS = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.PixelScene", nullptr};
const messages::MessageClass INTERLEVEL_SCENE_MESSAGE_CLASS = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.InterlevelScene",
    &PIXEL_SCENE_MESSAGE_CLASS};
const messages::MessageClass MODE_MESSAGE_CLASS = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.InterlevelScene$Mode",
    nullptr};

// Java: Mode.name(). The Messages key is this name, lower-cased by Messages.
const char* modeName(InterlevelScene::Mode m) {
	switch (m) {
		case InterlevelScene::Mode::DESCEND:
			return "DESCEND";
		case InterlevelScene::Mode::ASCEND:
			return "ASCEND";
		case InterlevelScene::Mode::CONTINUE:
			return "CONTINUE";
		case InterlevelScene::Mode::RESURRECT:
			return "RESURRECT";
		case InterlevelScene::Mode::RETURN:
			return "RETURN";
		case InterlevelScene::Mode::FALL:
			return "FALL";
		case InterlevelScene::Mode::RESET:
			return "RESET";
		case InterlevelScene::Mode::NONE:
		default:
			return "NONE";
	}
}

// Java's narrowing conversion (int)floatValue saturates: NaN -> 0, out-of-range
// clamps to MIN/MAX (JLS 5.1.3). A plain C++ cast is undefined for those inputs,
// and this scene divides by fadeTime, which is 0 in debug builds.
int javaFtoi(float f) {
	if (f != f) return 0;  // NaN
	if (f >= 2147483647.0f) return INT32_MAX;
	if (f <= -2147483648.0f) return INT32_MIN;
	return static_cast<int>(f);
}

// Java's loading Thread catches IOException and shows a WndError window. The
// port has no exceptions: the save/load stack records the message in
// Dungeon::saveLoadError and these helpers turn it into InterlevelScene's
// error text (see Dungeon.h).
std::string saveLoadErrorText(const char* fallback) {
	return Dungeon::saveLoadError.empty()
	           ? std::string(fallback)
	           : Dungeon::saveLoadError.str();
}

// True when the last save/load call failed (Java would have thrown).
bool transitionFailed() {
	return !Dungeon::saveLoadError.empty();
}

// Java: TextureCache.get( loadingAsset ). The staged splash files are PNG
// bytes under the Java .jpg names (tools/stage_assets.py) and the PNG decoder
// is ported, so Texture::get resolves the real 800x450 splash through the HAL
// asset loader. A failed lookup is never cached (the UiAtlas rule); the
// neutral stand-in keeps the real splash size while there is no loader
// (headless), so the layout maths runs on Java's dimensions either way.
const spd::Ref<Texture>& splashTexture(const std::string& asset) {
	static std::map<std::string, spd::Ref<Texture>> resolved;
	static std::map<std::string, spd::Ref<Texture>> standIns;

	spd::Ref<Texture>& slot = resolved[asset];
	if (slot == nullptr) {
		slot = Texture::get(asset);
	}
	if (slot != nullptr) return slot;

	spd::Ref<Texture>& standIn = standIns[asset];
	if (standIn == nullptr) {
		standIn = spd::makeRef<Texture>(
		    spd::makeRef<Bitmap>(800, 450, 0xFF202830u));
	}
	return standIn;
}

// Java: TextureCache.createGradient( colors... ). The port has no GL gradient
// sampler, so the exact ARGB stops become a 1 x N texture -- the
// TitleBackground convention -- filtered LINEAR like createGradient
// (TextureCache.java:73) so stretching interpolates between the stops.
spd::Ref<Texture> gradientTexture(std::initializer_list<uint32_t> colors) {
	auto bmp = spd::makeRef<Bitmap>(1, static_cast<int>(colors.size()));
	int y = 0;
	for (uint32_t c : colors) {
		bmp->set(0, y++, c);
	}
	spd::Ref<Texture> tex = spd::makeRef<Texture>(bmp);
	tex->filter(Texture::Filter::LINEAR);
	return tex;
}

// Java: new ShadowBox() reads Assets.Interfaces.SHADOW. UiAtlas retries the
// real interfaces/shadow.png on every call and keeps the documented neutral
// stand-in meanwhile, so installing the asset loader late upgrades the story
// shadow instead of pinning whatever the first lookup returned.
const spd::Ref<Texture>& shadowTexture() {
	return ui::uiAtlas(Assets::Interfaces::SHADOW);
}

// Java: PixelScene.renderTextBlock( text, size ). PixelScene's C++ overload
// returns BitmapText, which lacks text()/maxWidth()/alpha(); this builds the
// RenderedTextBlock widget the scene needs (the ChangesScene helper).
spd::Ref<ui::RenderedTextBlock> renderText(const std::string& str, int pxSize) {
	auto result = spd::makeRef<ui::RenderedTextBlock>(str, pxSize);
	result->setPos(0, 0);
	result->zoom(PixelScene::defaultZoom);
	return result;
}

// Java: GameLog.wipe().
void gameLogWipe() {
	ui::GameLog::wipe();
}

// Java's anonymous Tweener subclasses (:314-325, :350-385) fade several
// widgets at once. C++ has no anonymous subclasses, so one Tweener takes the
// per-frame body and the optional completion as callbacks.
class UiFadeTweener : public watabou::noosa::tweeners::Tweener {
public:
	UiFadeTweener(watabou::noosa::Gizmo* target, float interval,
	              std::function<void(float)> updateValues,
	              std::function<void()> onCompleteCb = nullptr)
	    : Tweener(target, interval),
	      updateValues_(std::move(updateValues)),
	      onComplete_(std::move(onCompleteCb)) {}

protected:
	void updateValues(float progress) override { updateValues_(progress); }

	void onComplete() override {
		Tweener::onComplete();
		if (onComplete_ != nullptr) {
			onComplete_();
		}
	}

private:
	std::function<void(float)> updateValues_;
	std::function<void()> onComplete_;
};

// Java: the anonymous WndError subclass (:570-575). WndError is the ported
// window; this subclass adds Java's back behaviour: hide the window, then
// return to the start screen.
class ErrorWindow : public windows::WndError {
public:
	explicit ErrorWindow(const std::string& message) : WndError(message) {}

	void onBackPressed() override {
		WndError::onBackPressed();
		watabou::noosa::Game::switchScene(
		    scenes::StartScene::createScene);
	}
};

}  // namespace

// Java: the anonymous KeyEvent listener (:306-336).
class InterlevelScene::ContinueKeyListener
    : public watabou::input::KeyEvent::Listener {
public:
	ContinueKeyListener(InterlevelScene* scene, int region)
	    : scene_(scene), region_(region) {}

	bool onSignal(
	    const spd::Ref<watabou::input::KeyEvent>& keyEvent) override {
		return scene_->onContinueKey(keyEvent, region_);
	}

private:
	InterlevelScene* scene_;
	int region_;
};

// Java: the anonymous IconButton subclass (:341-395).
class InterlevelScene::HideStoryButton : public ui::IconButton {
public:
	HideStoryButton(InterlevelScene* scene,
	                const spd::Ref<watabou::noosa::Image>& img)
	    : IconButton(img), scene_(scene) {}

	int region = 0;

protected:
	void onClick() override { scene_->onHideStoryClick(region); }

	void onPointerDown() override {
		// Java: only forward the press while the icon is showing.
		if (icon_ != nullptr && icon_->visible) {
			IconButton::onPointerDown();
		}
	}

private:
	InterlevelScene* scene_;
};

spd::Ref<watabou::noosa::Scene> InterlevelScene::createScene() {
	return spd::makeRef<InterlevelScene>();
}

// Java: public void create() (:120-462).
void InterlevelScene::create() {
	PixelScene::create();
	inGameScene = true;

	std::string loadingAsset;
	int loadingDepth = 0;
	fadeTime = NORM_FADE;

	int64_t seed = Dungeon::seed;
	switch (mode) {
		default:
			loadingDepth = Dungeon::depth;
			break;
		case Mode::CONTINUE: {
			// Java calls check() twice; the second call hits the cache and
			// returns the same Info, so one call is the same object.
			spd::Ref<GamesInProgress::Info> info =
			    GamesInProgress::check(GamesInProgress::curSlot);
			if (info == nullptr) {
				spd::throwJavaException(
				    "NullPointerException",
				    "InterlevelScene: no game in progress info for slot %d "
				    "(Java NPE'd at GamesInProgress.check)",
				    GamesInProgress::curSlot);
			}
			loadingDepth = info->depth;
			seed = info->seed;
			break;
		}
		case Mode::DESCEND:
			if (Dungeon::hero == nullptr) {
				loadingDepth = 1;
				fadeTime = SLOW_FADE;
			} else {
				if (curTransition != nullptr) {
					loadingDepth = curTransition->destDepth;
				} else {
					loadingDepth = Dungeon::depth;
				}
				if (Statistics::deepestFloor >= loadingDepth) {
					fadeTime = FAST_FADE;
				} else if (loadingDepth == 6 || loadingDepth == 11 ||
				           loadingDepth == 16 || loadingDepth == 21 ||
				           loadingDepth == 26) {
					fadeTime = SLOW_FADE;
				}
			}
			break;
		case Mode::FALL:
			// not accurate, but you can't ever fall into a new region
			loadingDepth = Dungeon::depth;
			break;
		case Mode::ASCEND:
			fadeTime = FAST_FADE;
			if (curTransition != nullptr) {
				loadingDepth = curTransition->destDepth;
			} else {
				loadingDepth = Dungeon::depth;
			}
			break;
		case Mode::RETURN:
			loadingDepth = returnDepth;
			break;
	}

	// flush the texture cache whenever moving between regions, helps reduce
	// memory load. TextureCache is not ported; TitleBackground keeps static
	// layer state and is the part that can be reset.
	const int region = javaFtoi(std::ceil(static_cast<float>(loadingDepth) / 5.0f));
	if (region != lastRegion) {
		ui::TitleBackground::reset();
		lastRegion = region;
	}

	int loadingCenter = 400;

	// for portrait users, each run the splashes change what details they focus
	// on
	watabou::utils::Random::pushGenerator(seed + lastRegion);
	switch (lastRegion) {
		case 1:
			loadingAsset = Assets::Splashes::SEWERS;
			switch (watabou::utils::Random::Int(2)) {
				case 0:
					loadingCenter = 180;  // focus on rats and left side
					break;
				case 1:
					loadingCenter = 485;  // focus on center pipe and door
					break;
			}
			break;
		case 2:
			loadingAsset = Assets::Splashes::PRISON;
			switch (watabou::utils::Random::Int(3)) {
				case 0:
					loadingCenter = 190;  // focus on left skeleton
					break;
				case 1:
					loadingCenter = 402;  // focus on center arch
					break;
			}
			break;
		case 3:
			loadingAsset = Assets::Splashes::CAVES;
			switch (watabou::utils::Random::Int(3)) {
				case 0:
					loadingCenter = 340;  // focus on center gnoll groups
					break;
				case 1:
					loadingCenter = 625;  // focus on right gnoll
					break;
			}
			break;
		case 4:
			loadingAsset = Assets::Splashes::CITY;
			switch (watabou::utils::Random::Int(3)) {
				case 0:
					loadingCenter = 275;  // focus on left bookcases
					break;
				case 1:
					loadingCenter = 485;  // focus on center pathway
					break;
			}
			break;
		case 5:
		default:
			loadingAsset = Assets::Splashes::HALLS;
			switch (watabou::utils::Random::Int(3)) {
				case 0:
					loadingCenter = 145;  // focus on left arches
					break;
				case 1:
					loadingCenter = 400;  // focus on ripper demon
					break;
			}
			break;
	}
	watabou::utils::Random::popGenerator();

	if (watabou::utils::DeviceCompat::isDebug()) {
		fadeTime = 0.0f;
	}

	// Java: Game.platform.getSafeInsets(PlatformSupport.INSET_BLK)
	// .scale(1f/defaultZoom). The HAL has no system bars, cutouts or safe
	// insets, so every edge is 0 (the ChangesScene stand-in, set() instead of
	// copy-assignment because RectF has a user-declared copy constructor).
	insets_.set(0, 0, 0, 0);

	const int w =
	    static_cast<int>(Camera::main->width - insets_.left - insets_.right);
	const int h =
	    static_cast<int>(Camera::main->height - insets_.top - insets_.bottom);

	background = spd::makeRef<Image>(splashTexture(loadingAsset));
	background->scale.set(static_cast<float>(Camera::main->height) /
	                      background->height);

	if (static_cast<float>(Camera::main->width) >=
	    background->widthScaled()) {
		background->x =
		    (static_cast<float>(Camera::main->width) -
		     background->widthScaled()) /
		    2.0f;
	} else {
		background->x =
		    static_cast<float>(Camera::main->width) / 2.0f -
		    static_cast<float>(loadingCenter) * background->scale.x;
		background->x = watabou::utils::GameMath::gate(
		    static_cast<float>(Camera::main->width) -
		        background->widthScaled(),
		    background->x, 0.0f);
	}
	background->y =
	    (static_cast<float>(Camera::main->height) -
	     background->heightScaled()) /
	    2.0f;
	PixelScene::align(background.get());
	add(background);

	spd::Ref<Image> fadeLeft = spd::makeRef<Image>(
	    gradientTexture({0xFF000000u, 0xFF000000u, 0x00000000u}));
	fadeLeft->x = background->x - 2;
	fadeLeft->scale.set(3.0f, background->heightScaled());
	fadeLeft->visible = background->x > 0;
	add(fadeLeft);

	spd::Ref<Image> fadeRight = spd::makeRef<Image>(*fadeLeft);
	fadeRight->x = background->x + background->widthScaled() + 2;
	fadeRight->y = background->y + background->heightScaled();
	fadeRight->angle = 180;
	fadeRight->visible = fadeLeft->visible;
	add(fadeRight);

	// Java's anonymous Image subclass (:253-262): the right-edge gradient
	// overlay. Its per-frame update() is folded into this scene's update(),
	// which reads the same phase/timeLeft values at the same point in the
	// frame (after the children update, before the phase switch).
	fadeOverlay_ = spd::makeRef<Image>(gradientTexture({0x00000000u,
	                                                   0x00000000u,
	                                                   0x00000000u,
	                                                   0x00000000u,
	                                                   0x00000000u,
	                                                   0xFF000000u}));
	fadeOverlay_->angle = 90;
	fadeOverlay_->x = insets_.left + static_cast<float>(w);
	fadeOverlay_->scale.x = static_cast<float>(h) / 5.0f;
	fadeOverlay_->scale.y = static_cast<float>(w);
	add(fadeOverlay_);

	const std::string text =
	    messages::Messages::get(&MODE_MESSAGE_CLASS, modeName(mode)).str();

	loadingText_ = renderText(text, 9);
	loadingText_->setPos(insets_.left + static_cast<float>(w) -
	                         loadingText_->width() - 12,
	                     insets_.top + static_cast<float>(h) -
	                         loadingText_->height() - 6);
	align(loadingText_.get());
	add(loadingText_);

	if (mode == Mode::DESCEND && lastRegion <= 5 &&
	    !watabou::utils::DeviceCompat::isDebug()) {
		if (Dungeon::hero == nullptr ||
		    (loadingDepth > Statistics::deepestFloor &&
		     loadingDepth % 5 == 1)) {
			storyMessage_ = renderText(
			    journal::Document::pageBody(journal::Document::INTROS,
			                                region)
			        .str(),
			    6);
			storyMessage_->maxWidth(PixelScene::landscape() ? 180 : 125);
			storyMessage_->setPos(
			    insets_.left + (static_cast<float>(w) -
			                    storyMessage_->width()) /
			                       2.0f,
			    insets_.top + (static_cast<float>(h) -
			                   storyMessage_->height()) /
			                      2.0f);

			storyBG_ = spd::makeRef<effects::ShadowBox>(shadowTexture());
			storyBG_->boxRect(storyMessage_->left() - 10,
			                  storyMessage_->top() - 10,
			                  storyMessage_->width() + 20,
			                  storyMessage_->height() + 20);
			storyBG_->alpha(0.8f);
			add(storyBG_);
			add(storyMessage_);

			// Java's anonymous StyledButton subclass (:291-300).
			btnContinue_ = ui::StyledButton::create(
			    Chrome::Type::TOAST_TR,
			    messages::Messages::get(&INTERLEVEL_SCENE_MESSAGE_CLASS,
			                            "continue")
			        .str(),
			    9);
			btnContinue_->setOnClick([this, region]() {
				phase_ = Phase::FADE_OUT;
				timeLeft_ = fadeTime;
				btnContinue_->enable(false);
				journal::Document::readPage(journal::Document::INTROS,
				                            region);
			});
			btnContinue_->icon(ui::get(ui::Icons::STAIRS));
			btnContinue_->setSize(btnContinue_->reqWidth() + 10, 22);
			btnContinue_->visible = false;
			btnContinue_->enable(false);

			auto listener = spd::makeRef<ContinueKeyListener>(this, region);
			keyListener_ = listener;
			watabou::input::KeyEvent::addKeyListener(listener);

			btnContinue_->setPos(
			    insets_.left + (static_cast<float>(w) -
			                    btnContinue_->width()) /
			                       2.0f,
			    storyMessage_->bottom() + 10);
			add(btnContinue_);

			auto hideBtn = spd::makeRef<HideStoryButton>(
			    this, ui::get(ui::Icons::CHEVRON));
			hideBtn->region = region;
			btnHideStory_ = hideBtn;
			btnHideStory_->icon()->originToCenter();
			btnHideStory_->icon()->angle = 180.0f;
			btnHideStory_->setRect(btnContinue_->right() + 2,
			                       btnContinue_->top(), 20, 21);
			align(btnHideStory_.get());
			btnHideStory_->enable(false);
			add(btnHideStory_);

			btnContinue_->alpha(0);
			storyBG_->alpha(0);
			storyMessage_->alpha(0);
			btnHideStory_->icon()->alpha(0);
		}
	}

	phase_ = Phase::FADE_IN;
	timeLeft_ = fadeTime;

	// Java starts a Thread here (:413-461); the port runs the same body
	// synchronously (see the header note).
	runLoading();
	waitingTime_ = 0;
}

// Port-only: the body of the loading Thread. Actor.fixTime() is the
// pre-transition scheduler fix; the switch is Java's.
void InterlevelScene::runLoading() {
	errorMsg_.clear();
	Dungeon::saveLoadError = spd::String("");

	actors::Actor::fixTime();

	switch (mode) {
		case Mode::DESCEND:
			descend();
			break;
		case Mode::ASCEND:
			ascend();
			break;
		case Mode::CONTINUE:
			restore();
			break;
		case Mode::RESURRECT:
			resurrect();
			break;
		case Mode::RETURN:
			returnTo();
			break;
		case Mode::FALL:
			fall();
			break;
		case Mode::RESET:
			reset();
			break;
		case Mode::NONE:
		default:
			break;
	}

	loadFinished_ = true;
}

// Java: public void update() (:467-606).
void InterlevelScene::update() {
	PixelScene::update();

	if (btnContinue_ == nullptr || !btnContinue_->isActive()) {
		waitingTime_ += Game::elapsed;
	}

	// The dots counter. Java divides by fadeTime, which is 0 in debug builds;
	// javaFtoi keeps Java's saturating cast instead of undefined behaviour.
	const float dotPeriod = (2 * fadeTime) / 3.0f;
	const int wantedDots = javaFtoi(std::ceil(waitingTime_ / dotPeriod));
	if (mode != Mode::FALL && dots_ != wantedDots) {
		const std::string text =
		    messages::Messages::get(&MODE_MESSAGE_CLASS, modeName(mode)).str();
		dots_ = wantedDots % 3;
		switch (dots_) {
			case 1:
			default:
				loadingText_->text(text + ".");
				break;
			case 2:
				loadingText_->text(text + "..");
				break;
			case 0:
				loadingText_->text(text + "...");
				break;
		}
	}

	const int w =
	    static_cast<int>(Camera::main->width - insets_.left - insets_.right);
	const int h =
	    static_cast<int>(Camera::main->height - insets_.top - insets_.bottom);

	// The anonymous overlay's update() (:257-260), moved here.
	if (fadeOverlay_ != nullptr) {
		if (lastRegion == 6) {
			fadeOverlay_->aa = 1;
		} else if (phase_ == Phase::FADE_IN) {
			fadeOverlay_->aa =
			    std::max(0.0f, 2 * (timeLeft_ - (fadeTime - 0.333f)));
		} else if (phase_ == Phase::FADE_OUT) {
			fadeOverlay_->aa = std::max(0.0f, 2 * (0.333f - timeLeft_));
		}
		// else aa = 0, as in Java's commented-out line.
	}

	switch (phase_) {
		case Phase::FADE_IN:
			loadingText_->alpha(
			    std::max(0.0f, fadeTime - (timeLeft_ - 0.333f)));
			timeLeft_ -= Game::elapsed;
			if (timeLeft_ <= 0) {
				// Java: synchronized (thread) { if (!thread.isAlive() &&
				// error == null) afterLoading(); else phase = STATIC; }
				if (loadFinished_ && errorMsg_.empty()) {
					afterLoading();
				} else {
					phase_ = Phase::STATIC;
				}
			}
			break;

		case Phase::FADE_OUT:
			background->acc.set(0);
			background->speed.set(0);

			loadingText_->alpha(std::min(1.0f, timeLeft_ + 0.333f));

			if (btnContinue_ != nullptr) {
				btnContinue_->alpha(timeLeft_ / fadeTime);
				storyMessage_->alpha(btnContinue_->alpha());
				storyBG_->alpha(btnContinue_->alpha() * 0.8f);
				btnHideStory_->icon()->alpha(btnContinue_->alpha());
			}

			timeLeft_ -= Game::elapsed;
			if (timeLeft_ <= 0) {
				// The level music starts in GameScene::create()
				// (Dungeon.level.playLevelMusic(), GameScene.java:228).
				Game::switchScene(GameScene::createScene);
				// removes potential listener for continue
				watabou::input::KeyEvent::clearListeners();
				keyListener_ = nullptr;
				loadFinished_ = false;
				errorMsg_.clear();
			}
			break;

		case Phase::STATIC:
			if (btnContinue_ != nullptr && textFadingIn_) {
				btnContinue_->alpha(
				    std::min(1.0f, btnContinue_->alpha() + Game::elapsed));
				storyMessage_->alpha(btnContinue_->alpha());
				storyBG_->alpha(btnContinue_->alpha() * 0.8f);
				btnHideStory_->icon()->alpha(btnContinue_->alpha());

				if (btnContinue_->alpha() == 1) {
					textFadingIn_ = false;
					btnHideStory_->enable(true);
				}
			}

			// slowly pan the background side to side in portrait mode, if
			// story text is displayed
			if (btnContinue_ != nullptr && !textFadingIn_ &&
			    Game::width < Game::height) {
				if (background->speed.isZero() &&
				    background->acc.isZero()) {
					background->acc.x =
					    background->center().x >=
					            (static_cast<float>(w) + insets_.left)
					        ? -1.0f
					        : 1.0f;
				} else {
					const float margin = 25 - insets_.left;
					background->speed.x = watabou::utils::GameMath::gate(
					    -10, background->speed.x, 10);
					if (background->acc.x > 0 && background->x >= -margin) {
						background->acc.x = -2.5f;
					} else if (background->acc.x < 0 &&
					           background->x + background->widthScaled() <=
					               static_cast<float>(w) + margin) {
						background->acc.x = 2.5f;
					}
				}
			}

			if (!errorMsg_.empty()) {
				// Java dispatches on the exception type and shows a
				// WndError; the port's load functions abort instead of
				// throwing, so the resolved message is shown directly.
				add(spd::makeRef<ErrorWindow>(errorMsg_));
				loadFinished_ = false;
				errorMsg_.clear();
			} else if (javaFtoi(waitingTime_) == 10) {
				waitingTime_ = 11.0f;
				// Java walks the loading thread's stack trace and reports it
				// unless it is stuck in FileUtils.bundleToFile. There is no
				// thread and no stack trace in this port, so it reports the
				// wait itself.
				ShatteredPixelDungeon::reportException(
				    "waited more than 10 seconds on levelgen. (InterlevelScene: "
				    "the single-threaded port has no thread stack trace)");
			}
			break;
	}

	if (mode == Mode::FALL) {
		// the randomization is effectively -2 to +2
		// we don't use the generator stack as levelgen may be occurring
		// and we don't want to accidentally use a seeded generator
		// Java evaluates the arguments left to right; sequence the draws.
		const float jitterX =
		    4 * (watabou::utils::Random::Float(
		             watabou::utils::Random::Generator::Base) -
		         0.5f);
		const float jitterY =
		    4 * (watabou::utils::Random::Float(
		             watabou::utils::Random::Generator::Base) -
		         0.5f);
		loadingText_->setPos(
		    (static_cast<float>(w) + insets_.left - loadingText_->width() - 4) +
		        jitterX,
		    (static_cast<float>(h) + insets_.top - loadingText_->height() - 6) +
		        jitterY);
		align(loadingText_.get());
	}
}

// Port-only: unregisters the story key listener on early scene exit.
void InterlevelScene::destroy() {
	if (keyListener_ != nullptr) {
		watabou::input::KeyEvent::removeKeyListener(keyListener_);
		keyListener_ = nullptr;
	}
	PixelScene::destroy();
}

// Java: private void afterLoading() (:608-620).
void InterlevelScene::afterLoading() {
	if (btnContinue_ != nullptr) {
		btnContinue_->visible = true;
		const float alpha = btnContinue_->alpha();
		btnContinue_->enable(true);
		btnContinue_->alpha(alpha);
		phase_ = Phase::STATIC;
	} else {
		phase_ = Phase::FADE_OUT;
		timeLeft_ = fadeTime;
	}
}

// Java: the anonymous IconButton onClick (:342-395).
void InterlevelScene::onHideStoryClick(int region) {
	if (btnContinue_->alpha() != 0 && btnContinue_->alpha() != 1) {
		return;
	}
	if (btnHideStory_->icon()->visible) {
		btnHideStory_->enable(false);
		// button is effectively screen-sized, but invisible
		startUiFade(region, false);
	} else {
		btnHideStory_->setRect(btnContinue_->right() + 2, btnContinue_->top(),
		                       20, 21);
		align(btnHideStory_.get());
		btnHideStory_->icon()->visible = true;
		startUiFade(region, true);
	}
}

// Java: the anonymous KeyEvent listener body (:307-335).
bool InterlevelScene::onContinueKey(
    const spd::Ref<watabou::input::KeyEvent>& keyEvent, int region) {
	if (!keyEvent->pressed && btnContinue_->active) {
		if (btnHideStory_->active && !btnHideStory_->icon()->visible) {
			btnHideStory_->setRect(btnContinue_->right() + 2,
			                       btnContinue_->top(), 20, 21);
			align(btnHideStory_.get());
			btnHideStory_->icon()->visible = true;
			startUiFade(region, true);
		} else {
			phase_ = Phase::FADE_OUT;
			timeLeft_ = fadeTime;
			btnContinue_->enable(false);
			journal::Document::readPage(journal::Document::INTROS, region);
		}
		return true;
	}
	return false;
}

// Port-only: the bodies of Java's two anonymous Tweeners. fadeInText == true
// fades from transparent to opaque; false fades out and, on completion, grows
// the hide button to the whole screen (Java's onComplete, :362-368).
void InterlevelScene::startUiFade(int region, bool fadeInText) {
	(void)region;
	add(spd::makeRef<UiFadeTweener>(
	    this, 0.5f,
	    [this, fadeInText](float progress) {
		    const float uiAlpha = fadeInText ? progress : 1.0f - progress;
		    btnContinue_->alpha(uiAlpha);
		    storyBG_->alpha(uiAlpha * 0.8f);
		    storyMessage_->alpha(uiAlpha);
		    btnHideStory_->icon()->alpha(uiAlpha);
		    loadingText_->alpha(uiAlpha);
		    fadeOverlay_->am = uiAlpha;
	    },
	    [this, fadeInText]() {
		    if (fadeInText) {
			    return;
		    }
		    btnHideStory_->setRect(
		        0, 0, static_cast<float>(Camera::main->width),
		        static_cast<float>(Camera::main->height));
		    btnHideStory_->enable(true);
		    btnHideStory_->icon()->visible = false;
	    }));
}

// Java: private void descend() throws IOException (:622-673).
void InterlevelScene::descend() {
	if (Dungeon::hero == nullptr) {
		actors::mobs::Mob::clearHeldAllies();
		// Dungeon::init() installs the hero and the hero-as-Char provider,
		// and initialises the selected class (Dungeon.cpp).
		Dungeon::init();
		gameLogWipe();

		// When debugging, we may start a game at a later depth to quickly
		// test something
		if (watabou::utils::DeviceCompat::isDebug()) {
			const int trueDepth = Dungeon::depth;
			const int trueBranch = Dungeon::branch;
			for (int i = 1; i < trueDepth + (trueBranch == 0 ? 0 : 1); i++) {
				if (!Dungeon::levelHasBeenGenerated(i, 0)) {
					Dungeon::depth = i;
					Dungeon::branch = 0;
					Dungeon::level = Dungeon::newLevel();
					Dungeon::saveLevel(GamesInProgress::curSlot);
				}
			}
			Dungeon::depth = trueDepth;
			Dungeon::branch = trueBranch;
		}

		spd::Ref<levels::Level> level = Dungeon::newLevel();
		Dungeon::switchLevel(level, -1);
	} else {
		if (curTransition->destBranch != Dungeon::branch &&
		    Dungeon::depth >= 16 && Dungeon::depth <= 20) {
			// FIXME avoids holding allies when entering city quest area, this
			// is very sloppy though
			// perhaps holding allies could be a property of the transition?
		} else {
			actors::mobs::Mob::holdAllies(*Dungeon::level);
		}
		Dungeon::saveAll();
		if (transitionFailed()) {
			errorMsg_ = saveLoadErrorText("could not save the current level");
			return;
		}

		spd::Ref<levels::Level> level;
		Dungeon::depth = curTransition->destDepth;
		Dungeon::branch = curTransition->destBranch;

		if (Dungeon::levelHasBeenGenerated(Dungeon::depth, Dungeon::branch)) {
			level = Dungeon::loadLevel(GamesInProgress::curSlot);
		} else {
			level = Dungeon::newLevel();
		}
		if (level == nullptr) {
			errorMsg_ = saveLoadErrorText("could not load the level");
			return;
		}

		spd::Ref<levels::features::LevelTransition> destTransition =
		    level->getTransition(curTransition->destType);
		curTransition = nullptr;
		Dungeon::switchLevel(level, destTransition->cell());
	}
}

// Java: private void fall() throws IOException (:675-691).
void InterlevelScene::fall() {
	actors::mobs::Mob::holdAllies(*Dungeon::level);

	actors::buffs::Buff::affect<levels::features::Chasm::Falling>(
	    Dungeon::hero, CHASM_FALLING_NAME);
	Dungeon::saveAll();
	if (transitionFailed()) {
		errorMsg_ = saveLoadErrorText("could not save the current level");
		return;
	}

	spd::Ref<levels::Level> level;
	Dungeon::depth++;
	if (Dungeon::levelHasBeenGenerated(Dungeon::depth, Dungeon::branch)) {
		level = Dungeon::loadLevel(GamesInProgress::curSlot);
	} else {
		level = Dungeon::newLevel();
	}
	if (level == nullptr) {
		errorMsg_ = saveLoadErrorText("could not load the level");
		return;
	}
	Dungeon::switchLevel(level, level->fallCell(fallIntoPit));
}

// Java: private void ascend() throws IOException (:693-715).
void InterlevelScene::ascend() {
	if (curTransition->destBranch != Dungeon::branch &&
	    Dungeon::depth >= 16 && Dungeon::depth <= 20) {
		// FIXME avoids holding allies when entering city quest area, this is
		// very sloppy though
	} else {
		actors::mobs::Mob::holdAllies(*Dungeon::level);
	}
	Dungeon::saveAll();
	if (transitionFailed()) {
		errorMsg_ = saveLoadErrorText("could not save the current level");
		return;
	}

	spd::Ref<levels::Level> level;
	Dungeon::depth = curTransition->destDepth;
	Dungeon::branch = curTransition->destBranch;

	if (Dungeon::levelHasBeenGenerated(Dungeon::depth, Dungeon::branch)) {
		level = Dungeon::loadLevel(GamesInProgress::curSlot);
	} else {
		level = Dungeon::newLevel();
	}
	if (level == nullptr) {
		errorMsg_ = saveLoadErrorText("could not load the level");
		return;
	}

	spd::Ref<levels::features::LevelTransition> destTransition =
	    level->getTransition(curTransition->destType);
	curTransition = nullptr;
	Dungeon::switchLevel(level, destTransition->cell());
}

// Java: private void returnTo() throws IOException (:717-731).
void InterlevelScene::returnTo() {
	actors::mobs::Mob::holdAllies(*Dungeon::level);
	Dungeon::saveAll();
	if (transitionFailed()) {
		errorMsg_ = saveLoadErrorText("could not save the current level");
		return;
	}

	spd::Ref<levels::Level> level;
	Dungeon::depth = returnDepth;
	Dungeon::branch = returnBranch;
	if (Dungeon::levelHasBeenGenerated(Dungeon::depth, Dungeon::branch)) {
		level = Dungeon::loadLevel(GamesInProgress::curSlot);
	} else {
		level = Dungeon::newLevel();
	}
	if (level == nullptr) {
		errorMsg_ = saveLoadErrorText("could not load the level");
		return;
	}

	Dungeon::switchLevel(level, returnPos);
}

// Java: private void restore() throws IOException (:733-747).
void InterlevelScene::restore() {
	actors::mobs::Mob::clearHeldAllies();
	gameLogWipe();

	Dungeon::loadGame(GamesInProgress::curSlot);
	if (transitionFailed() || Dungeon::hero == nullptr) {
		errorMsg_ = saveLoadErrorText("could not load the saved game");
		return;
	}
	if (Dungeon::depth == -1) {
		Dungeon::depth = Statistics::deepestFloor;
		spd::Ref<levels::Level> level =
		    Dungeon::loadLevel(GamesInProgress::curSlot);
		if (level == nullptr) {
			errorMsg_ = saveLoadErrorText("could not load the level");
			return;
		}
		Dungeon::switchLevel(level, -1);
	} else {
		spd::Ref<levels::Level> level =
		    Dungeon::loadLevel(GamesInProgress::curSlot);
		if (level == nullptr) {
			errorMsg_ = saveLoadErrorText("could not load the level");
			return;
		}
		Dungeon::switchLevel(level, Dungeon::hero->pos);
	}
}

// Java: private void resurrect() (:749-803).
void InterlevelScene::resurrect() {
	actors::mobs::Mob::holdAllies(*Dungeon::level);

	spd::Ref<levels::Level> level;
	if (Dungeon::level->locked) {
		spd::ArrayList<spd::Ref<items::Item>> preservedItems =
		    Dungeon::level->getItemsToPreserveFromSealedResurrect();

		Dungeon::hero->resurrect();
		level = Dungeon::newLevel();
		Dungeon::hero->pos = level->randomRespawnCell(Dungeon::hero.get());
		if (Dungeon::hero->pos == -1) {
			Dungeon::hero->pos = level->entrance();
		}

		for (const spd::Ref<items::Item>& i : preservedItems) {
			int pos = level->randomRespawnCell(nullptr);
			if (pos == -1) pos = level->entrance();
			level->drop(i, pos);
		}
		int pos = level->randomRespawnCell(nullptr);
		if (pos == -1) pos = level->entrance();
		level->drop(spd::makeRef<items::LostBackpack>(), pos);

		// need to reset key replacement tracking as well
		spd::Ref<items::artifacts::SkeletonKey::KeyReplacementTracker> tracker =
		    std::static_pointer_cast<
		        items::artifacts::SkeletonKey::KeyReplacementTracker>(
		        Dungeon::hero->buff(SKELETON_KEY_TRACKER_NAME));
		if (tracker != nullptr) {
			tracker->clearDepth();
		}
	} else {
		level = Dungeon::level;
		watabou::utils::BArray::setFalse(level->heroFOV);
		watabou::utils::BArray::setFalse(level->visited);
		watabou::utils::BArray::setFalse(level->mapped);
		const int invPos = Dungeon::hero->pos;
		int tries = 0;
		do {
			Dungeon::hero->pos =
			    level->randomRespawnCell(Dungeon::hero.get());
			tries++;

			// prevents spawning on traps or plants, prefers farther
			// locations first
		} while (level->traps.get(Dungeon::hero->pos) != nullptr ||
		         (level->plants.get(Dungeon::hero->pos) != nullptr &&
		          tries < 500) ||
		         level->trueDistance(invPos, Dungeon::hero->pos) <=
		             30 - (tries / 10));

		// directly trample grass
		if (level->map[Dungeon::hero->pos] == levels::Terrain::HIGH_GRASS ||
		    level->map[Dungeon::hero->pos] ==
		        levels::Terrain::FURROWED_GRASS) {
			level->map[Dungeon::hero->pos] = levels::Terrain::GRASS;
		}
		Dungeon::hero->resurrect();
		level->drop(spd::makeRef<items::LostBackpack>(), invPos);
	}

	journal::Notes::add(journal::Notes::Landmark::LOST_PACK);

	Dungeon::switchLevel(level, Dungeon::hero->pos);
}

// Java: private void reset() throws IOException (:805-813).
void InterlevelScene::reset() {
	actors::mobs::Mob::holdAllies(*Dungeon::level);

	levels::rooms::special::SpecialRoom::resetPitRoom(Dungeon::depth + 1);

	spd::Ref<levels::Level> level = Dungeon::newLevel();
	Dungeon::switchLevel(level, level->entrance());
}

// Java: protected void onBackPressed() (:815-818) -- Do nothing.
void InterlevelScene::onBackPressed() {
	// Do nothing
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
