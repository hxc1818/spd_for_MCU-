// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.HeroSelectScene
// (SPN v4.0.3), implementation. HeroSelectScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/HeroSelectScene.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Journal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ActionIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CheckBox.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ExitButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/OptionSlider.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndChallenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndHeroInfo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMessage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTextInput.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndVictoryCongrats.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/DungeonSeed.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/PointerArea.h"
#include "game/com/watabou/noosa/SkinnedBlock.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/tweeners/Tweener.h"
#include "game/com/watabou/noosa/ui/Component.h"
#include "game/com/watabou/utils/DeviceCompat.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

using actors::hero::HeroClass;
using actors::hero::HeroSubClass;
using ui::Icons;
using ui::RenderedTextBlock;
using ui::StyledButton;
using watabou::noosa::Camera;
using watabou::noosa::ColorBlock;
using watabou::noosa::Game;
using watabou::noosa::Image;
using watabou::noosa::NinePatch;

// Java HeroBtn.MIN_WIDTH / HEIGHT.
constexpr int HERO_BTN_MIN_WIDTH = 20;
constexpr int HERO_BTN_HEIGHT = 24;

// Java's daily-button time constants.
constexpr int64_t SECOND = 1000;
constexpr int64_t HOUR = 60 * 60 * SECOND;
constexpr int64_t DAY = 24 * HOUR;

// Java: private static boolean heroWasRandomized / chalWasRandomized. They are
// file-local because the only reader is the local WndRandomize stand-in.
bool heroWasRandomized = true;
bool chalWasRandomized = false;

// Java: Messages.get(HeroSelectScene.class, ...).
const messages::MessageClass HERO_SELECT = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.HeroSelectScene", nullptr};
// Java: Messages.get(WndChallenges.class, "title").
const messages::MessageClass WND_CHALLENGES = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndChallenges", nullptr};
// Java: Messages.get(HeroClass.class, ...).
const messages::MessageClass HERO_CLASS = {
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.HeroClass", nullptr};

// Java: PixelScene.getCommonInsets() (not declared in the ported PixelScene).
// The HAL has no system bars, cutouts or safe insets, so every edge is 0.
watabou::utils::RectF commonInsets() {
	return watabou::utils::RectF(0, 0, 0, 0);
}

// Port of the helper half of PixelScene.renderTextBlock( text, size ): the
// RenderedTextBlock widget with Java's default zoom.
spd::Ref<RenderedTextBlock> renderText(const std::string& str, int pxSize) {
	auto result = spd::makeRef<RenderedTextBlock>(str, pxSize);
	result->setPos(0, 0);
	result->zoom(PixelScene::defaultZoom);
	return result;
}

// Java: HeroClass.splashArt() (HeroClass.java:313-328). HeroClass does not
// declare it in the port, so the exact mapping lives here (the HeroSprite::
// sheetFor precedent). The staged splash files are PNG bytes under the Java
// .jpg names (tools/stage_assets.py), so Texture::get can load them.
const char* heroSplashArt(HeroClass c) {
	switch (c) {
	case HeroClass::MAGE:
		return Assets::Splashes::MAGE;
	case HeroClass::ROGUE:
		return Assets::Splashes::ROGUE;
	case HeroClass::HUNTRESS:
		return Assets::Splashes::HUNTRESS;
	case HeroClass::DUELIST:
		return Assets::Splashes::DUELIST;
	case HeroClass::CLERIC:
		return Assets::Splashes::CLERIC;
	case HeroClass::WARRIOR:
	default:
		return Assets::Splashes::WARRIOR;
	}
}

// Java: HeroClass.isUnlocked() (:330-348) -- not ported in HeroClass.h because
// it needs Badges and DeviceCompat. This is the Java body, verbatim in
// behaviour, as a local helper.
bool heroClassUnlocked(HeroClass c) {
	if (watabou::utils::DeviceCompat::isDebug()) return true;
	switch (c) {
	case HeroClass::MAGE:
		return Badges::isUnlocked(Badges::Badge::UNLOCK_MAGE);
	case HeroClass::ROGUE:
		return Badges::isUnlocked(Badges::Badge::UNLOCK_ROGUE);
	case HeroClass::HUNTRESS:
		return Badges::isUnlocked(Badges::Badge::UNLOCK_HUNTRESS);
	case HeroClass::DUELIST:
		return Badges::isUnlocked(Badges::Badge::UNLOCK_DUELIST);
	case HeroClass::CLERIC:
		return Badges::isUnlocked(Badges::Badge::UNLOCK_CLERIC);
	case HeroClass::WARRIOR:
	default:
		return true;
	}
}

// Java: HeroClass.values(). HeroClass is a scoped enum in the port.
const std::vector<HeroClass>& heroClassValues() {
	static const std::vector<HeroClass> values = {
	    HeroClass::WARRIOR, HeroClass::MAGE,    HeroClass::ROGUE,
	    HeroClass::HUNTRESS, HeroClass::DUELIST, HeroClass::CLERIC};
	return values;
}

// Java: SimpleDateFormat("HH:mm:ss", Locale.ROOT) at UTC, for the daily
// countdown. The port formats the remaining milliseconds directly.
std::string formatHms(int64_t millis) {
	const int64_t totalSeconds = millis / 1000;
	const int64_t hours = totalSeconds / 3600;
	const int64_t minutes = (totalSeconds % 3600) / 60;
	const int64_t seconds = totalSeconds % 60;
	char buffer[32];
	std::snprintf(buffer, sizeof(buffer), "%02lld:%02lld:%02lld",
	              static_cast<long long>(hours),
	              static_cast<long long>(minutes),
	              static_cast<long long>(seconds));
	return buffer;
}

// Java: TextureCache.createGradient( colors... ). Java builds a
// colors.length x 1 pixmap; the port builds the same 1-row ARGB bitmap
// directly (the texture cache is not part of the software renderer) and
// filters it LINEAR like createGradient (TextureCache.java:73).
spd::Ref<watabou::noosa::Texture> gradientTexture(
    std::initializer_list<uint32_t> colors) {
	const int n = static_cast<int>(colors.size());
	auto bitmap = spd::makeRef<watabou::noosa::Bitmap>(n, 1);
	int column = 0;
	for (const uint32_t color : colors) {
		bitmap->set(column++, 0, color);
	}
	spd::Ref<watabou::noosa::Texture> tex =
	    spd::makeRef<watabou::noosa::Texture>(bitmap);
	tex->filter(watabou::noosa::Texture::Filter::LINEAR);
	return tex;
}

// Java's anonymous IconButton overrides: C++ installs callbacks instead.
class ActionIconButton : public ui::IconButton {
public:
	explicit ActionIconButton(spd::Ref<Image> img)
	    : IconButton(std::move(img)) {}

	std::function<void()> onPress;
	std::function<void()> onRelease;

protected:
	void onClick() override {
		if (onPress) onPress();
	}

	void onPointerUp() override {
		ui::IconButton::onPointerUp();
		if (onRelease) onRelease();
	}
};

// Java's anonymous Image subclass for the splash background: it fades the
// hardlight back to white after the hero art changes.
class FadingBackground : public Image {
public:
	FadingBackground(const spd::Ref<watabou::noosa::Texture>& tx, int left,
	                 int top, int frameWidth, int frameHeight)
	    : Image(tx, left, top, frameWidth, frameHeight) {}

	void update() override {
		Image::update();
		if (GamesInProgress::selectedClass.has_value()) {
			if (rm > 1.0f) {
				rm -= Game::elapsed;
				gm = bm = rm;
			} else {
				rm = gm = bm = 1;
			}
		}
	}
};

// Java's anonymous Tweener in btnFade/fadeResetter. The callbacks are lambdas
// defined inside HeroSelectScene::create(), so they keep access to its private
// fade state without exposing it.
class FadeTweener : public watabou::noosa::tweeners::Tweener {
public:
	FadeTweener(watabou::noosa::Gizmo* target,
	            std::function<void(float)> updateFn,
	            std::function<void()> completeFn)
	    : Tweener(target, 0.5f),
	      updateFn_(std::move(updateFn)),
	      completeFn_(std::move(completeFn)) {}

protected:
	void updateValues(float progress) override {
		if (updateFn_) updateFn_(progress);
	}

	void onComplete() override {
		if (completeFn_) completeFn_();
	}

private:
	std::function<void(float)> updateFn_;
	std::function<void()> completeFn_;
};

// Java's anonymous PointerArea in HeroSelectScene: on any UP it either starts
// the fade-in tweener or resets the fade. onSignal() is not virtual in the C++
// PointerArea, so the virtual onPointerUp() hook is used instead; the area is
// full-screen like Java's and NEVER_BLOCK keeps Java's `return false`.
class FadeResetter : public watabou::noosa::PointerArea {
public:
	FadeResetter(float px, float py, float width, float height,
	             std::function<void()> onUp)
	    : PointerArea(px, py, width, height), onUp_(std::move(onUp)) {
		blockLevel = watabou::noosa::PointerArea::NEVER_BLOCK;
	}

protected:
	void onPointerUp(const spd::Ref<watabou::input::PointerEvent>&) override {
		if (onUp_) onUp_();
	}

private:
	std::function<void()> onUp_;
};

// Java's anonymous StyledButton for the daily run: its label counts down to
// the next reset once per second.
class DailyButton : public ui::StyledButton {
public:
	explicit DailyButton(const std::string& label)
	    : StyledButton(Chrome::Type::BLANK, label, 6) {}

	void update() override {
		ui::StyledButton::update();

		if (Game::realTime > timeToUpdate_ && visible) {
			const int64_t diff = (SPDSettings::lastDaily() + DAY) - Game::realTime;

			if (diff > 0) {
				if (diff > 30 * HOUR) {
					text("30:00:00+");
				} else {
					text(formatHms(diff));
				}
				timeToUpdate_ = Game::realTime + SECOND;
			} else {
				text(messages::Messages::get(&HERO_SELECT, "daily").str());
				timeToUpdate_ = std::numeric_limits<int64_t>::max();
			}
		}
	}

private:
	int64_t timeToUpdate_ = 0;
};

// The concrete OptionSlider inside WndRandomize: Java's onChange() is empty.
class RandomizeSlider : public ui::OptionSlider {
public:
	RandomizeSlider(const std::string& titleText, const std::string& minText,
	                const std::string& maxText, int minValue, int maxValue)
	    : OptionSlider(titleText, minText, maxText, minValue, maxValue) {}

protected:
	void onChange() override {}
};

// Java: private class WndRandomize extends Window (inside GameOptions). The
// confirm action is a callback so this local class needs no access to the
// scene's private members.
class WndRandomize : public ui::Window {
public:
	WndRandomize(bool heroChecked, bool chalChecked, int maxChals,
	             int initialChals,
	             std::function<void(bool, bool, int)> onConfirm)
	    : onConfirm_(std::move(onConfirm)) {
		chkHero_ =
		    ui::CheckBox::create(messages::Messages::get(&HERO_SELECT,
		                                                "randomize_hero")
		                             .str());
		chkHero_->setRect(0, 0, 120, 16);
		chkHero_->checked(heroChecked);
		add(chkHero_);

		chkChals_ =
		    ui::CheckBox::create(messages::Messages::get(&HERO_SELECT,
		                                                "randomize_chals")
		                             .str());
		chkChals_->setRect(0, 20, 120, 16);
		add(chkChals_);

		optChals_ = spd::makeRef<RandomizeSlider>(
		    messages::Messages::get(&HERO_SELECT, "randomize_chals_title").str(),
		    "0", std::to_string(maxChals), 0, maxChals);
		optChals_->init();
		optChals_->enable(false);
		optChals_->setSelectedValue(initialChals);
		optChals_->setRect(0, 38, 120, 22);
		add(optChals_);

		chkChals_->checked(chalChecked);
		lastChal_ = chalChecked;
		optChals_->enable(chalChecked);

		auto btnCancel = ui::RedButton::create(
		    messages::Messages::get(&HERO_SELECT, "randomize_cancel").str());
		btnCancel->setOnClick([this]() { hide(); });
		btnCancel->setRect(61, 64, 60, 16);
		add(btnCancel);

		auto btnConfirm = ui::RedButton::create(
		    messages::Messages::get(&HERO_SELECT, "randomize_confirm").str());
		btnConfirm->setOnClick([this]() {
			hide();
			if (onConfirm_) {
				onConfirm_(chkHero_->checked(), chkChals_->checked(),
				           optChals_->getSelectedValue());
			}
		});
		btnConfirm->setRect(0, 64, 60, 16);
		add(btnConfirm);

		resize(120, static_cast<int>(btnConfirm->bottom()));
	}

	// CheckBox::checked(boolean) is not virtual in the port, so Java's
	// override-driven side effects are polled here instead.
	void update() override {
		ui::Window::update();

		if (chkHero_) heroWasRandomized = chkHero_->checked();
		if (chkChals_) {
			const bool value = chkChals_->checked();
			if (value != lastChal_) {
				lastChal_ = value;
				optChals_->enable(value);
			}
			chalWasRandomized = value;
		}
	}

private:
	spd::Ref<ui::CheckBox> chkHero_;
	spd::Ref<ui::CheckBox> chkChals_;
	spd::Ref<RandomizeSlider> optChals_;
	std::function<void(bool, bool, int)> onConfirm_;
	bool lastChal_ = false;
};

// Subclass of the ported WndOptions so the daily confirmation can act on the
// selected option (Java uses an anonymous subclass).
class DailyOptions : public windows::WndOptions {
public:
	DailyOptions(spd::Ref<Image> icon, const std::string& titleText,
	             const std::string& message,
	             const std::vector<std::string>& options, int64_t diff)
	    : WndOptions(std::move(icon), titleText, message, options), diff_(diff) {}

protected:
	void onSelect(int index) override {
		if (index != 0) return;

		if (diff_ <= 0) {
			int64_t time = Game::realTime - (Game::realTime % DAY);
			// earliest possible daily for v4.0 is Apr 01 2026, which is
			// 20,544 days after Jan 1 1970
			// The explicit template argument keeps the comparison portable:
			// on LP64 int64_t is `long` while 20544LL is `long long`, and
			// std::max cannot deduce a common type from the two.
			time = std::max<int64_t>(time, 20544LL * DAY);
			SPDSettings::lastDaily(time);
			Dungeon::dailyReplay = false;
		} else {
			Dungeon::dailyReplay = true;
		}

		Dungeon::hero = nullptr;
		Dungeon::daily = true;
		// Java: Dungeon.initSeed(); ActionIndicator.clearAction();
		// InterlevelScene.mode = DESCEND; Game.switchScene(InterlevelScene).
		// A daily seed derives from the saved date, so it is deterministic on
		// both paths below.
		Dungeon::initSeed();
		ui::ActionIndicator::clearAction();
		InterlevelScene::mode = InterlevelScene::Mode::DESCEND;
		if (HeroSelectScene::startSceneFactory() != nullptr) {
			if (GamesInProgress::curSlot <= 0) {
				const int emptySlot = GamesInProgress::firstEmpty();
				if (emptySlot != -1) GamesInProgress::curSlot = emptySlot;
			}
			Game::switchScene(HeroSelectScene::startSceneFactory());
			return;
		}
		if (GamesInProgress::selectedClass.has_value()) {
			Dungeon::newGame(*GamesInProgress::selectedClass);
			Game::switchScene(GameScene::createScene);
		}
	}

private:
	int64_t diff_;
};

// Java's anonymous WndTextInput for the custom seed (HeroSelectScene.java:
// 652-683): formats and validates the text through DungeonSeed, refuses a
// duplicate of an unseeded run's seed, and stores the accepted text.
class SeedInput : public windows::WndTextInput {
public:
	SeedInput(const std::string& title, const std::string& body,
	          const std::string& initialValue,
	          spd::Ref<watabou::noosa::Image> icon,
	          std::function<void()> onChanged,
	          std::function<void(const std::string&)> onDuplicate)
	    : WndTextInput(
	          title, body, initialValue, 20, false,
	          messages::Messages::get(&HERO_SELECT, "custom_seed_set").str(),
	          messages::Messages::get(&HERO_SELECT, "custom_seed_clear").str()),
	      icon_(std::move(icon)),
	      onChanged_(std::move(onChanged)),
	      onDuplicate_(std::move(onDuplicate)) {}

	void onSelect(bool positive, const std::string& text) override {
		// Java: text = DungeonSeed.formatText(text);
		//       long seed = DungeonSeed.convertFromText(text);
		const spd::String formatted =
		    utils::DungeonSeed::formatText(spd::String(text));
		const int64_t seed = utils::DungeonSeed::convertFromText(formatted);

		if (positive && seed != -1) {
			// Java: for (GamesInProgress.Info info : checkAll())
			//           if (info.customSeed.isEmpty() && info.seed == seed) {
			//               SPDSettings.customSeed(""); icon.resetColor();
			//               addToFront(new WndMessage("custom_seed_duplicate"));
			//               return; }
			for (const spd::Ref<GamesInProgress::Info>& info :
			     GamesInProgress::checkAll()) {
				if (info != nullptr && info->customSeed.isEmpty() &&
				    info->seed == seed) {
					SPDSettings::customSeed("");
					if (icon_ != nullptr) icon_->resetColor();
					if (onDuplicate_) {
						onDuplicate_(messages::Messages::get(
						                 &HERO_SELECT,
						                 "custom_seed_duplicate")
						                 .str());
					}
					return;
				}
			}

			SPDSettings::customSeed(formatted.str());
			if (icon_ != nullptr) icon_->hardlight(1.0f, 1.5f, 0.67f);
		} else {
			SPDSettings::customSeed("");
			if (icon_ != nullptr) icon_->resetColor();
		}
		if (onChanged_) onChanged_();
	}

private:
	spd::Ref<watabou::noosa::Image> icon_;
	std::function<void()> onChanged_;
	std::function<void(const std::string&)> onDuplicate_;
};

}  // namespace

// Java: private class HeroBtn extends StyledButton
class HeroSelectScene::HeroBtn : public StyledButton {
public:
	HeroBtn(HeroSelectScene* scene, HeroClass cl)
	    : StyledButton(Chrome::Type::GREY_BUTTON_TR, ""),
	      scene_(scene),
	      cl_(cl) {
		init();
		// Java: icon(new Image(cl.spritesheet(), 0, 90, 12, 15)).
		// HeroClass::spritesheet() is still not declared (HeroClass is outside
		// this lane); HeroSprite::sheetFor() is the same class -> sheet
		// mapping, already used by the hero sprite itself. Texture::get is the
		// HAL asset loader (PNG), and a null texture leaves a blank icon.
		icon(spd::makeRef<watabou::noosa::Image>(
		    watabou::noosa::Texture::get(
		        actors::sprites::HeroSprite::sheetFor(cl_)),
		    0, 90, 12, 15));
	}

	void update() override {
		ui::StyledButton::update();
		if (!GamesInProgress::selectedClass.has_value() ||
		    cl_ != *GamesInProgress::selectedClass) {
			if (!heroClassUnlocked(cl_)) {
				icon()->brightness(0.1f);
			} else {
				icon()->brightness(0.6f);
			}
		} else {
			icon()->brightness(1.0f);
		}
	}

protected:
	void onClick() override {
		ui::StyledButton::onClick();

		if (!heroClassUnlocked(cl_)) {
			// Java: WndMessage(cl.unlockMsg()). unlockMsg() is not ported;
			// its two message lookups are reproduced locally.
			const spd::String key =
			    spd::String(actors::hero::heroClassName(cl_)) + "_unlock";
			const spd::String msg =
			    actors::hero::heroClassShortDesc(cl_) + "\n\n" +
			    messages::Messages::get(&HERO_CLASS, key);
			scene_->addToFront(spd::makeRef<windows::WndMessage>(msg.str()));
		} else if (GamesInProgress::selectedClass.has_value() &&
		           *GamesInProgress::selectedClass == cl_) {
			scene_->showHeroInfo(cl_);
		} else {
			scene_->setSelectedHero(cl_);
		}
	}

	void layout() override {
		ui::StyledButton::layout();
		// if we're super tall (i.e. rendering into display inset) then put
		// hero at the top
		if (height_ > 30.0f) {
			icon()->y = y_ + (static_cast<float>(HERO_BTN_HEIGHT) -
			                  icon()->heightScaled()) /
			                     2.0f;
		}
	}

private:
	HeroSelectScene* scene_;
	HeroClass cl_;
};

// Java: private class GameOptions extends Component
class HeroSelectScene::GameOptions : public watabou::noosa::ui::Component {
public:
	explicit GameOptions(HeroSelectScene* scene) : scene_(scene) {}

	// Java: @Override protected void layout() -- public here so the enclosing
	// scene can call it (C++ gives the enclosing class no access to nested
	// protected members).
	void layout() override {
		watabou::noosa::ui::Component::layout();

		bg->x = x_;
		bg->y = y_;

		int width = 0;
		for (const spd::Ref<StyledButton>& btn : buttons) {
			if (static_cast<float>(width) < btn->reqWidth()) {
				width = static_cast<int>(btn->reqWidth());
			}
		}
		width += bg->marginHor();

		int top = static_cast<int>(y_) + bg->marginTop() - 1;
		int i = 0;
		for (const spd::Ref<StyledButton>& btn : buttons) {
			btn->setRect(x_ + static_cast<float>(bg->marginLeft()),
			             static_cast<float>(top),
			             static_cast<float>(width - bg->marginHor()), 16);
			top = static_cast<int>(btn->bottom());
			if (i < static_cast<int>(spacers.size())) {
				spacers[static_cast<size_t>(i)]->size(btn->width(), 1);
				spacers[static_cast<size_t>(i)]->x = btn->left();
				spacers[static_cast<size_t>(i)]->y =
				    PixelScene::align(btn->bottom() - 0.5f);
				i++;
			}
		}

		width_ = static_cast<float>(width);
		height_ = static_cast<float>(top) + bg->marginBottom() - y_ - 1.0f;
		bg->size(width_, height_);
	}

	// Java: private void alpha( float value ) -- public here, called by the
	// enclosing scene.
	void alpha(float value) {
		bg->alpha(value);

		for (const spd::Ref<StyledButton>& btn : buttons) {
			btn->alpha(value);
		}

		for (const spd::Ref<ColorBlock>& spc : spacers) {
			spc->alpha(value);
		}
	}

protected:
	void createChildren() override {
		bg = Chrome::get(Chrome::Type::GREY_BUTTON_TR);
		add(bg);

		buttons.clear();
		spacers.clear();

		auto seedButton = StyledButton::create(
		    Chrome::Type::BLANK,
		    messages::Messages::get(&HERO_SELECT, "custom_seed").str(), 6);
		seedButton->leftJustify = true;
		seedButton->icon(ui::get(Icons::SEED));
		if (!SPDSettings::customSeed().empty()) {
			seedButton->icon()->hardlight(1.0f, 1.5f, 0.67f);
		}
		const spd::Ref<watabou::noosa::Image> seedIcon = seedButton->icon();
		seedButton->setOnClick([this, seedIcon]() {
			if (!Badges::isUnlocked(Badges::Badge::VICTORY) &&
			    !watabou::utils::DeviceCompat::isDebug()) {
				scene_->addToFront(spd::makeRef<windows::WndTitledMessage>(
				    ui::get(Icons::SEED),
				    messages::Messages::get(&HERO_SELECT, "custom_seed").str(),
				    messages::Messages::get(&HERO_SELECT, "custom_seed_nowin")
				        .str()));
				return;
			}

			// Java: scene().addToFront(new WndTextInput(custom_seed_title,
			//     custom_seed_desc, existingSeedtext, 20, false,
			//     custom_seed_set, custom_seed_clear) { onSelect ... });
			scene_->addToFront(spd::makeRef<SeedInput>(
			    messages::Messages::get(&HERO_SELECT, "custom_seed_title")
			        .str(),
			    messages::Messages::get(&HERO_SELECT, "custom_seed_desc")
			        .str(),
			    SPDSettings::customSeed(), seedIcon,
			    [this]() { scene_->updateOptionsColor(); },
			    [this](const std::string& text) {
				    scene_->addToFront(
				        spd::makeRef<windows::WndMessage>(text));
			    }));
		});
		buttons.push_back(seedButton);
		add(seedButton);

		auto dailyButton = spd::makeRef<DailyButton>(
		    messages::Messages::get(&HERO_SELECT, "daily").str());
		dailyButton->init();
		dailyButton->leftJustify = true;
		dailyButton->icon(ui::get(Icons::CALENDAR));
		dailyButton->setOnClick([this]() {
			if (!Badges::isUnlocked(Badges::Badge::VICTORY) &&
			    !watabou::utils::DeviceCompat::isDebug()) {
				scene_->addToFront(spd::makeRef<windows::WndTitledMessage>(
				    ui::get(Icons::CALENDAR),
				    messages::Messages::get(&HERO_SELECT, "daily").str(),
				    messages::Messages::get(&HERO_SELECT, "daily_nowin").str()));
				return;
			}

			const int64_t diff = (SPDSettings::lastDaily() + DAY) - Game::realTime;
			if (diff > 24 * HOUR) {
				scene_->addToFront(spd::makeRef<windows::WndMessage>(
				    messages::Messages::get(&HERO_SELECT,
				                            "daily_unavailable_long",
				                            (diff / DAY) + 1)
				        .str()));
				return;
			}

			// Java: for (GamesInProgress.Info game : GamesInProgress.checkAll())
			//           if (game.daily) { WndMessage("daily_existing"); return; }
			for (const spd::Ref<GamesInProgress::Info>& game :
			     GamesInProgress::checkAll()) {
				if (game != nullptr && game->daily) {
					scene_->addToFront(spd::makeRef<windows::WndMessage>(
					    messages::Messages::get(&HERO_SELECT, "daily_existing")
					        .str()));
					return;
				}
			}

			auto icon = ui::get(Icons::CALENDAR);
			if (diff <= 0) {
				icon->hardlight(0.5f, 1.0f, 2.0f);
			} else {
				icon->hardlight(1.0f, 0.5f, 2.0f);
			}
			scene_->addToFront(spd::makeRef<DailyOptions>(
			    icon, messages::Messages::get(&HERO_SELECT, "daily").str(),
			    diff > 0 ? messages::Messages::get(&HERO_SELECT, "daily_repeat").str()
			             : messages::Messages::get(&HERO_SELECT, "daily_desc").str(),
			    std::vector<std::string>{
			        messages::Messages::get(&HERO_SELECT, "daily_yes").str(),
			        messages::Messages::get(&HERO_SELECT, "daily_no").str()},
			    diff));
		});
		add(dailyButton);
		buttons.push_back(dailyButton);

		challengeButton = StyledButton::create(
		    Chrome::Type::BLANK,
		    messages::Messages::get(&WND_CHALLENGES, "title").str(), 6);
		challengeButton->leftJustify = true;
		challengeButton->icon(ui::get(SPDSettings::challenges() > 0
		                                 ? Icons::CHALLENGE_COLOR
		                                 : Icons::CHALLENGE_GREY));
		challengeButton->setOnClick([this]() {
			if (!Badges::isUnlocked(Badges::Badge::VICTORY) &&
			    !watabou::utils::DeviceCompat::isDebug()) {
				scene_->addToFront(spd::makeRef<windows::WndTitledMessage>(
				    ui::get(Icons::CHALLENGE_GREY),
				    messages::Messages::get(&WND_CHALLENGES, "title").str(),
					messages::Messages::get(&HERO_SELECT, "challenges_nowin")
				        .str()));
				return;
			}
			// Java: ShatteredPixelDungeon.scene().addToFront(
			//     new WndChallenges(SPDSettings.challenges(), true) { ... });
			scene_->addToFront(
			    spd::makeRef<ChallengeWindow>(SPDSettings::challenges(), this));
		});
		add(challengeButton);
		buttons.push_back(challengeButton);

		int unlockedCount = 0;
		for (const HeroClass cls : heroClassValues()) {
			if (heroClassUnlocked(cls)) unlockedCount++;
		}

		if (unlockedCount >= 2) {
			auto randomButton = StyledButton::create(
			    Chrome::Type::BLANK,
			    messages::Messages::get(&HERO_SELECT, "randomize").str(), 6);
			randomButton->leftJustify = true;
			randomButton->icon(ui::get(Icons::SHUFFLE));
			randomButton->setOnClick([this]() {
				if (Badges::isUnlocked(Badges::Badge::VICTORY) ||
				    watabou::utils::DeviceCompat::isDebug()) {
					scene_->addToFront(spd::makeRef<WndRandomize>(
					    heroWasRandomized, chalWasRandomized,
					    Challenges::MAX_CHALS,
					    Challenges::activeChallenges(SPDSettings::challenges()),
					    [this](bool randomizeHero, bool randomizeChals,
					           int chals) {
						    if (randomizeChals) {
							    std::vector<int> chalMasks;
							    for (int j = 0; j < Challenges::MAX_CHALS; j++) {
								    chalMasks.push_back(1 << j);
							    }
							    watabou::utils::Random::shuffle(chalMasks);
							    int mask = 0;
							    for (int j = 0; j < chals; j++) {
								    mask += chalMasks.front();
								    chalMasks.erase(chalMasks.begin());
							    }
							    applyChallenges(mask);
							    // Java: addToFront(new WndChallenges(mask, false)).
							    scene_->addToFront(spd::makeRef<windows::WndChallenges>(
							        mask, false));
						    }

						    if (randomizeHero) {
							    HeroClass randomCls;
							    do {
								    randomCls =
								        *watabou::utils::Random::element(
								            heroClassValues());
							    } while (!heroClassUnlocked(randomCls));
							    scene_->setSelectedHero(randomCls);
							    GamesInProgress::randomizedClass = true;
						    } else if (GamesInProgress::selectedClass
						                   .has_value()) {
							    scene_->setSelectedHero(
							        *GamesInProgress::selectedClass);
						    }
					    }));
				} else {
					HeroClass randomCls;
					do {
						randomCls = *watabou::utils::Random::element(
						    heroClassValues());
					} while (!heroClassUnlocked(randomCls));
					scene_->setSelectedHero(randomCls);
					GamesInProgress::randomizedClass = true;
				}
			});
			buttons.push_back(randomButton);
			add(randomButton);
		}

		for (size_t i = 1; i < buttons.size(); i++) {
			auto spc = spd::makeRef<ColorBlock>(
			    1, 1, static_cast<int>(0xFF000000u));
			add(spc);
			spacers.push_back(spc);
		}
	}

private:
	void applyChallenges(int mask) {
		SPDSettings::challenges(mask);
		if (challengeButton) {
			challengeButton->icon(ui::get(mask > 0 ? Icons::CHALLENGE_COLOR
			                                       : Icons::CHALLENGE_GREY));
		}
	}

	// Java: the anonymous WndChallenges subclass in the challenge button's
	// onClick (:...): when the window closes, refresh the icon and the option
	// colours from the (already stored) SPDSettings mask.
	class ChallengeWindow : public windows::WndChallenges {
	public:
		ChallengeWindow(int checked, GameOptions* pane)
		    : windows::WndChallenges(checked, true), pane_(pane) {}

		void onBackPressed() override {
			windows::WndChallenges::onBackPressed();
			pane_->refreshChallengeButton();
		}

	private:
		GameOptions* pane_;
	};

	void refreshChallengeButton() {
		if (challengeButton) {
			challengeButton->icon(
			    ui::get(SPDSettings::challenges() > 0 ? Icons::CHALLENGE_COLOR
			                                         : Icons::CHALLENGE_GREY));
		}
		scene_->updateOptionsColor();
	}

	HeroSelectScene* scene_;
	spd::Ref<NinePatch> bg;
	std::vector<spd::Ref<StyledButton>> buttons;
	std::vector<spd::Ref<ColorBlock>> spacers;
	spd::Ref<StyledButton> challengeButton;
};

void HeroSelectScene::setStartSceneFactory(
    watabou::noosa::Game::SceneFactory factory) {
	startSceneFactory_ = factory;
}

watabou::noosa::Game::SceneFactory HeroSelectScene::startSceneFactory() {
	return startSceneFactory_;
}

spd::Ref<watabou::noosa::Scene> HeroSelectScene::createScene() {
	return spd::makeRef<HeroSelectScene>();
}

spd::Ref<StyledButton> HeroSelectScene::startButton() const {
	return startBtn;
}

int HeroSelectScene::heroButtonCount() const {
	return static_cast<int>(heroBtns.size());
}

spd::Ref<StyledButton> HeroSelectScene::heroButton(int index) const {
	if (index < 0 || index >= static_cast<int>(heroBtns.size())) {
		return nullptr;
	}
	return heroBtns[static_cast<size_t>(index)];
}

// Java: public void create()
void HeroSelectScene::create() {
	PixelScene::create();

	Dungeon::hero = nullptr;

	// Java: Badges.loadGlobal(); Journal.loadGlobal(); A missing save file
	// initialises an empty profile, so this never aborts on first run.
	Badges::loadGlobal();
	journal::Journal::loadGlobal();

	const watabou::utils::RectF scaledInsets =
	    commonInsets().scale(1.0f / defaultZoom);
	insets.set(scaledInsets.left, scaledInsets.top, scaledInsets.right,
	           scaledInsets.bottom);

	const float w =
	    static_cast<float>(Camera::main->width) - insets.left - insets.right;
	const float h =
	    static_cast<float>(Camera::main->height) - insets.top - insets.bottom;

	background = spd::makeRef<FadingBackground>(
	    watabou::noosa::Texture::solid(0xFF2D2F31u), 0, 0, 800, 450);
	background->scale.set(static_cast<float>(Camera::main->height) /
	                      background->height);
	background->x =
	    (static_cast<float>(Camera::main->width) - background->widthScaled()) /
	    2.0f;
	background->y =
	    (static_cast<float>(Camera::main->height) - background->heightScaled()) /
	    2.0f;
	align(background.get());
	add(background);

	fadeLeft = spd::makeRef<Image>(
	    gradientTexture({0xFF000000u, 0xFF000000u, 0x00000000u}));
	fadeLeft->x = background->x - 2.0f;
	fadeLeft->scale.set(3.0f, background->heightScaled());
	add(fadeLeft);

	fadeRight = spd::makeRef<Image>(*fadeLeft);
	fadeRight->x = background->x + background->widthScaled() + 2.0f;
	fadeRight->y = background->y + background->heightScaled();
	fadeRight->angle = 180.0f;
	add(fadeRight);

	title =
	    renderText(messages::Messages::get(&HERO_SELECT, "title").str(), 12);
	title->hardlight(ui::Window::TITLE_COLOR);
	align(title.get());
	add(title);

	startBtn = StyledButton::create(Chrome::Type::GREY_BUTTON_TR, "");
	startBtn->setOnClick([]() {
		if (!GamesInProgress::selectedClass.has_value()) return;

		Dungeon::hero = nullptr;
		Dungeon::daily = Dungeon::dailyReplay = false;
		ui::ActionIndicator::clearAction();
		InterlevelScene::mode = InterlevelScene::Mode::DESCEND;

		if (startSceneFactory_ != nullptr) {
			// Java: Dungeon.initSeed(); InterlevelScene.mode = DESCEND;
			// Game.switchScene(InterlevelScene.class). The host factory is the
			// real InterlevelScene flow, so the seed is rolled exactly there.
			if (GamesInProgress::curSlot <= 0) {
				const int emptySlot = GamesInProgress::firstEmpty();
				if (emptySlot != -1) GamesInProgress::curSlot = emptySlot;
			}
			Dungeon::initSeed();
			Game::switchScene(startSceneFactory_);
			return;
		}

		// Headless composition: Dungeon::newGame() builds the starter floor
		// directly (real level generation still has unported item/step stubs),
		// then GameScene shows the run. It keeps the caller's seed
		// deterministic, which the scene tests pin; a host that installs the
		// InterlevelScene factory above gets Java's initSeed() instead.
		Dungeon::newGame(*GamesInProgress::selectedClass);
		Game::switchScene(GameScene::createScene);
	});
	startBtn->icon(ui::get(Icons::ENTER));
	startBtn->setSize(80, 21);
	startBtn->textColor(ui::Window::TITLE_COLOR);
	add(startBtn);
	startBtn->visible = startBtn->active = false;

	auto info = spd::makeRef<ActionIconButton>(ui::get(Icons::INFO));
	info->init();
	info->onPress = [this]() {
		if (GamesInProgress::selectedClass.has_value()) {
			showHeroInfo(*GamesInProgress::selectedClass);
		}
	};
	info->visible = info->active = false;
	info->setSize(20, 21);
	add(info);
	infoButton = info;

	for (const HeroClass cl : heroClassValues()) {
		auto button = spd::makeRef<HeroBtn>(this, cl);
		add(button);
		heroBtns.push_back(button);
	}

	optionsPane = spd::makeRef<GameOptions>(this);
	optionsPane->init();
	optionsPane->visible = optionsPane->active = false;
	optionsPane->layout();
	add(optionsPane);

	auto optionsButton = spd::makeRef<ActionIconButton>(ui::get(Icons::PREFS));
	optionsButton->init();
	optionsButton->onPress = [this]() {
		optionsPane->visible = !optionsPane->visible;
		optionsPane->active = !optionsPane->active;
	};
	optionsButton->onRelease = [this]() { updateOptionsColor(); };
	btnOptions = optionsButton;
	updateOptionsColor();
	optionsButton->visible = false;

	if (!SPDSettings::intro()) {
		add(optionsButton);
	}

	if (!Badges::isUnlocked(Badges::Badge::VICTORY) &&
	    !watabou::utils::DeviceCompat::isDebug()) {
		Dungeon::challenges = 0;
		SPDSettings::challenges(0);
		SPDSettings::customSeed("");
	}

	if (landscape()) {
		const float leftArea = std::max(100.0f, w / 3.0f);
		float uiHeight = std::min(h - 20.0f, 300.0f);
		float uiSpacing = (uiHeight - 120.0f) / 2.0f;

		if (uiHeight >= 160) uiSpacing -= 5;
		if (uiHeight >= 180) uiSpacing -= 6;

		background->x += insets.left + leftArea / 6.0f;

		const float fadeLeftScale =
		    47.0f * (leftArea - background->x) / leftArea;
		fadeLeft->scale.set(3.0f + std::max(0.0f, fadeLeftScale),
		                    background->heightScaled());

		title->setPos(insets.left + (leftArea - title->width()) / 2.0f,
		              (h - uiHeight) / 2.0f);
		align(title.get());

		int btnWidth = HERO_BTN_MIN_WIDTH + 15;
		int btnHeight = HERO_BTN_HEIGHT;
		if (uiHeight >= 180) {
			btnHeight += 6;
		}

		const int cols =
		    static_cast<int>(std::ceil(static_cast<float>(heroBtns.size()) / 2.0f));
		float curX = insets.left +
		             (leftArea - static_cast<float>(btnWidth) *
		                              static_cast<float>(cols) +
		              static_cast<float>(cols - 1)) /
		                 2.0f;
		float curY = title->bottom() + uiSpacing;

		int count = 0;
		for (const spd::Ref<StyledButton>& button : heroBtns) {
			button->setRect(curX, curY, static_cast<float>(btnWidth),
			                static_cast<float>(btnHeight));
			align(button.get());
			curX += static_cast<float>(btnWidth + 1);
			count++;
			if (count >=
			    static_cast<int>((1 + heroBtns.size()) / 2)) {
				curX -= static_cast<float>(btnWidth) * static_cast<float>(count) +
				        static_cast<float>(count);
				curY += static_cast<float>(btnHeight + 1);
				if (heroBtns.size() % 2 != 0) {
					curX += static_cast<float>(btnWidth) / 2.0f;
				}
				count = 0;
			}
		}

		heroName = renderText("", 9);
		heroName->setPos(insets.left, heroBtns.back()->bottom() + 5.0f);
		add(heroName);

		if (uiHeight >= 160) {
			heroDesc = renderText("", 6);
		} else {
			heroDesc = renderText("", 5);
		}
		heroDesc->align(RenderedTextBlock::CENTER_ALIGN);
		heroDesc->setPos(insets.left, heroName->bottom() + 5.0f);
		add(heroDesc);

		startBtn->text(
		    messages::Messages::titleCase(
		        messages::Messages::get(&HERO_SELECT, "start"))
		        .str());
		startBtn->setSize(startBtn->reqWidth() + 8, 21);
		startBtn->setPos(insets.left + (leftArea - startBtn->width()) / 2.0f,
		                 title->top() + uiHeight - startBtn->height());
		align(startBtn.get());

		auto fadeButton = spd::makeRef<ActionIconButton>(ui::get(Icons::CHEVRON));
		fadeButton->init();
		fadeButton->onPress = [this]() {
			btnFade->enable(false);
			add(spd::makeRef<FadeTweener>(
			    this,
			    [this](float progress) {
				    uiAlpha = 1.0f - progress;
				    updateFade();
			    },
			    nullptr));
		};
		fadeButton->icon()->originToCenter();
		fadeButton->icon()->angle = 270.0f;
		fadeButton->visible = fadeButton->active = false;
		fadeButton->setRect(startBtn->left() - 20.0f, startBtn->top(), 20, 21);
		align(fadeButton.get());
		add(fadeButton);
		btnFade = fadeButton;

		btnOptions->setRect(startBtn->right(), startBtn->top(), 20, 21);
		optionsPane->setPos(btnOptions->right(),
		                    btnOptions->top() - optionsPane->height() - 2.0f);
		align(optionsPane.get());
	} else {
		background->visible = false;

		int btnWidth = HERO_BTN_MIN_WIDTH;

		float curX = insets.left +
		             (w - static_cast<float>(btnWidth) *
		                      static_cast<float>(heroBtns.size())) /
		                 2.0f;
		if (curX > 0) {
			btnWidth += static_cast<int>(std::min(
			    curX / (static_cast<float>(heroBtns.size()) / 2.0f), 15.0f));
			curX = insets.left +
			       (w - static_cast<float>(btnWidth) *
			                static_cast<float>(heroBtns.size())) /
			           2.0f;
		}
		const float curY = insets.top + h - static_cast<float>(HERO_BTN_HEIGHT) +
		                   3.0f;

		for (const spd::Ref<StyledButton>& button : heroBtns) {
			button->setRect(curX, curY, static_cast<float>(btnWidth),
			                static_cast<float>(HERO_BTN_HEIGHT) + insets.bottom);
			curX += static_cast<float>(btnWidth);
		}

		// add a darkening bar along bottom
		if (insets.bottom > 0) {
			// Java: new SkinnedBlock(Camera.main.width, insets.bottom,
			//       TextureCache.createSolid(0xAA000000)). Texture::solid is
			// the port's cached 1x1 solid texture, so the bar is a real
			// SkinnedBlock.
			auto bar = spd::makeRef<watabou::noosa::SkinnedBlock>(
			    static_cast<float>(Camera::main->width), insets.bottom,
			    watabou::noosa::Texture::solid(0xAA000000u));
			bar->y = h + insets.top;
			add(bar);

			// Java passes Camera.main.width as the y coordinate here; kept
			// verbatim (PointerArea(x, y, width, height)).
			auto blocker = spd::makeRef<watabou::noosa::PointerArea>(
			    0.0f, static_cast<float>(Camera::main->width) - insets.bottom,
			    static_cast<float>(Camera::main->width), insets.bottom);
			add(blocker);
		}

		title->setPos(insets.left + (w - title->width()) / 2.0f,
		              insets.top + (h - static_cast<float>(HERO_BTN_HEIGHT) -
		                            title->height() - 4.0f));

		btnOptions->setRect(heroBtns[0]->left() + 16.0f,
		                    static_cast<float>(Camera::main->height) -
		                        static_cast<float>(HERO_BTN_HEIGHT) - 16.0f,
		                    20, 21);
		optionsPane->setPos(heroBtns[0]->left(), 0);
	}

	btnExit = spd::makeRef<ui::ExitButton>();
	const int ofs = landscape() ? 0 : 4;
	btnExit->setPos(static_cast<float>(Camera::main->width) - btnExit->width() -
	                    static_cast<float>(ofs),
	                static_cast<float>(ofs));
	add(btnExit);
	btnExit->visible = btnExit->active = !SPDSettings::intro();

	auto fadeResetter = spd::makeRef<FadeResetter>(
	    0.0f, 0.0f, static_cast<float>(Camera::main->width),
	    static_cast<float>(Camera::main->height), [this]() {
		    if (uiAlpha == 0 && landscape()) {
			    add(spd::makeRef<FadeTweener>(
			        this,
			        [this](float progress) {
				        uiAlpha = progress;
				        updateFade();
			        },
			        [this]() { resetFade(); }));
		    } else {
			    resetFade();
		    }
	    });
	add(fadeResetter);
	resetFade();

	if (GamesInProgress::selectedClass.has_value()) {
		setSelectedHero(*GamesInProgress::selectedClass);
	}

	if (Badges::isUnlocked(Badges::Badge::VICTORY) &&
	    !SPDSettings::victoryNagged()) {
		// Java: SPDSettings.victoryNagged(true);
		//       add(new WndVictoryCongrats());
		SPDSettings::victoryNagged(true);
		add(PixelScene::makeRestorableWindow<windows::WndVictoryCongrats>());
	}

	fadeIn();
}

// Java: private void updateOptionsColor()
void HeroSelectScene::updateOptionsColor() {
	if (!SPDSettings::customSeed().empty()) {
		btnOptions->icon()->hardlight(1.0f, 1.5f, 0.67f);
	} else if (SPDSettings::challenges() != 0) {
		btnOptions->icon()->hardlight(2.0f, 1.33f, 0.5f);
	} else {
		btnOptions->icon()->resetColor();
	}
}

// Java: private void setSelectedHero( HeroClass cl )
void HeroSelectScene::setSelectedHero(HeroClass cl) {
	GamesInProgress::selectedClass = cl;
	GamesInProgress::randomizedClass = false;

	// Java: try { background.texture(cl.splashArt()); }
	//       catch (Exception e) { Game.reportException(e);
	//           background.texture(TextureCache.createSolid(0xFF2d2f31));
	//           background.frame(0, 0, 800, 450); }
	// Texture::get returns null instead of throwing when the asset is
	// missing, which is the same catch.
	const spd::Ref<watabou::noosa::Texture> splash =
	    watabou::noosa::Texture::get(heroSplashArt(cl));
	if (splash != nullptr) {
		background->setTexture(splash);
	} else {
		background->setTexture(watabou::noosa::Texture::solid(0xFF2D2F31u));
		background->frame(0, 0, 800, 450);
	}
	background->visible = true;
	background->hardlight(1.5f, 1.5f, 1.5f);

	const float leftPortion = std::max(
	    100.0f,
	    (static_cast<float>(Camera::main->width) - insets.left - insets.right) /
	        3.0f);

	if (landscape()) {
		heroName->text(
		    messages::Messages::titleCase(actors::hero::heroClassTitle(cl)).str());
		heroName->hardlight(ui::Window::TITLE_COLOR);
		heroName->setPos(
		    insets.left + (leftPortion - heroName->width() - 20.0f) / 2.0f,
		    heroName->top());
		align(heroName.get());

		heroDesc->text(actors::hero::heroClassShortDesc(cl).str());
		heroDesc->maxWidth(80);
		heroDesc->setPos(insets.left +
		                     (leftPortion - heroDesc->width()) / 2.0f,
		                 heroName->bottom() + 5.0f);
		align(heroDesc.get());

		while (startBtn->top() < heroDesc->bottom()) {
			heroDesc->maxWidth(heroDesc->maxWidth() + 10);
			heroDesc->setPos(
			    std::max(insets.left, (leftPortion - heroDesc->width()) / 2.0f),
			    heroName->bottom() + 5.0f);
			align(heroDesc.get());
		}

		btnFade->visible = btnFade->active = true;
		startBtn->visible = startBtn->active = true;

		infoButton->visible = infoButton->active = true;
		infoButton->setPos(
		    heroName->right(),
		    heroName->top() + (heroName->height() - infoButton->height()) / 2.0f);
		align(infoButton.get());

		btnOptions->visible = btnOptions->active = !SPDSettings::intro();
	} else {
		title->visible = false;

		startBtn->visible = startBtn->active = true;
		startBtn->text(
		    messages::Messages::titleCase(actors::hero::heroClassTitle(cl)).str());
		startBtn->setSize(startBtn->reqWidth() + 8, 21);

		startBtn->setPos(
		    (static_cast<float>(Camera::main->width) - startBtn->width()) / 2.0f,
		    static_cast<float>(Camera::main->height) - insets.bottom -
		        static_cast<float>(HERO_BTN_HEIGHT) + 2.0f - startBtn->height());
		PixelScene::align(startBtn.get());

		infoButton->visible = infoButton->active = true;
		infoButton->setPos(startBtn->right(), startBtn->top());

		btnOptions->visible = btnOptions->active = !SPDSettings::intro();
		btnOptions->setPos(startBtn->left() - btnOptions->width(),
		                   startBtn->top());

		optionsPane->setPos(heroBtns[0]->left(),
		                    startBtn->top() - optionsPane->height() - 2.0f);
		align(optionsPane.get());
	}

	updateOptionsColor();
}

// Java: private void showHeroInfo( HeroClass cl ) -- Java's info button body:
// WndHeroInfo, offset by a sixth of the screen in landscape.
void HeroSelectScene::showHeroInfo(HeroClass cl) {
	auto info = spd::makeRef<windows::WndHeroInfo>(cl);
	if (landscape()) {
		info->offset(static_cast<int>(static_cast<float>(Camera::main->width) /
		                              6.0f),
		             0);
	}
	addToFront(info);
}

// Java: public void update()
void HeroSelectScene::update() {
	PixelScene::update();

	if (SPDSettings::intro() && Rankings::INSTANCE.totalNumber > 0) {
		SPDSettings::intro(false);
	}
	btnExit->visible = btnExit->active = !SPDSettings::intro();
	// do not fade when a window is open
	for (int i = 0; i < length; i++) {
		const spd::Ref<watabou::noosa::Gizmo>& v = members_[static_cast<size_t>(i)];
		if (v && ui::Window::isWindow(v.get())) resetFade();
	}
	if (!landscape() && GamesInProgress::selectedClass.has_value()) {
		if (uiAlpha > 0.0f) {
			uiAlpha -= Game::elapsed / 4.0f;
		}
		updateFade();
	}
}

// Java: private void updateFade()
void HeroSelectScene::updateFade() {
	const float alpha = watabou::utils::GameMath::gate(0.0f, uiAlpha, 1.0f);

	if (title) title->alpha(alpha);
	for (const spd::Ref<StyledButton>& b : heroBtns) {
		b->enable(alpha != 0);
		b->alpha(alpha);
	}
	if (heroName != nullptr) {
		heroName->alpha(alpha);
		heroDesc->alpha(alpha);
		if (btnFade) {
			btnFade->enable(alpha != 0);
			if (btnFade->icon()) btnFade->icon()->alpha(alpha);
		}
	}
	startBtn->enable(alpha != 0);
	startBtn->alpha(alpha);
	btnExit->enable(btnExit->visible && alpha != 0);
	if (btnExit->icon()) btnExit->icon()->alpha(alpha);
	optionsPane->active = optionsPane->visible && alpha != 0;
	optionsPane->alpha(alpha);
	btnOptions->enable(alpha != 0);
	if (btnOptions->icon()) btnOptions->icon()->alpha(alpha);
	infoButton->enable(alpha != 0);
	if (infoButton->icon()) infoButton->icon()->alpha(alpha);

	if (landscape()) {
		const int w = static_cast<int>(static_cast<float>(Camera::main->width) -
		                               insets.left - insets.right);

		background->x =
		    insets.left + (static_cast<float>(w) - background->widthScaled()) / 2.0f;

		const float leftPortion = std::max(100.0f, static_cast<float>(w) / 3.0f);

		background->x += (leftPortion / 2.0f) * alpha;

		const float fadeLeftScale =
		    47.0f * (leftPortion - (background->x - insets.left)) / leftPortion;
		fadeLeft->scale.x = 3.0f + std::max(fadeLeftScale, 0.0f) * alpha;
		fadeLeft->x = background->x - 4.0f;
		fadeRight->x = background->x + background->widthScaled() + 4.0f;
	}

	fadeLeft->x = background->x - 5.0f;
	fadeRight->x = background->x + background->widthScaled() + 5.0f;

	fadeLeft->visible = background->x > 0.0f || (alpha > 0.0f && landscape());
	fadeRight->visible =
	    background->x + background->widthScaled() <
	    static_cast<float>(Camera::main->width);
}

// Java: private void resetFade()
void HeroSelectScene::resetFade() {
	// starts fading after 4 seconds, fades over 4 seconds.
	uiAlpha = 2.0f;
	updateFade();
}

// Java: protected void onBackPressed()
void HeroSelectScene::onBackPressed() {
	if (btnExit->active) {
		// Java: ShatteredPixelDungeon.switchScene(TitleScene.class) (with fade).
		Game::switchScene(TitleScene::createScene);
	} else {
		PixelScene::onBackPressed();
	}
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
