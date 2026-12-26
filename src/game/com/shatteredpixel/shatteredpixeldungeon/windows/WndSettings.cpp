// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndSettings.
// See WndSettings.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndSettings.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/services/news/News.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/services/updates/Updates.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CheckBox.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/OptionSlider.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Toolbar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndAndroidLocalBackupRestore.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndError.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndKeyBindings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/input/ControllerHandler.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/NoosaScript.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/DeviceCompat.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

int WndSettings::last_index = 0;

namespace {

const messages::MessageClass WND_SETTINGS = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndSettings", nullptr};
const messages::MessageClass DISPLAY_TAB = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndSettings$DisplayTab",
    &WND_SETTINGS};
const messages::MessageClass UI_TAB = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndSettings$UITab",
    &WND_SETTINGS};
const messages::MessageClass INPUT_TAB = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndSettings$InputTab",
    &WND_SETTINGS};
const messages::MessageClass DATA_TAB = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndSettings$DataTab",
    &WND_SETTINGS};
const messages::MessageClass AUDIO_TAB = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndSettings$AudioTab",
    &WND_SETTINGS};
const messages::MessageClass LANGS_TAB = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndSettings$LangsTab",
    &WND_SETTINGS};

void addToWindow(const spd::Ref<ui::Window>& w) {
	if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

// Java's anonymous OptionSlider subclasses: run a callback in onChange().
class LambdaSlider : public ui::OptionSlider {
public:
	LambdaSlider(const std::string& titleText, const std::string& minText,
	             const std::string& maxText, int minValue, int maxValue,
	             std::function<void()> onChange)
	    : OptionSlider(titleText, minText, maxText, minValue, maxValue),
	      onChange_(std::move(onChange)) {}

	void setOnChange(std::function<void()> onChange) {
		onChange_ = std::move(onChange);
	}

protected:
	void onChange() override {
		if (onChange_) onChange_();
	}

private:
	std::function<void()> onChange_;
};

// Java's anonymous CheckBox subclasses read checked() AFTER super.onClick()
// has toggled it; this subclass does the same.
class LambdaCheckBox : public ui::CheckBox {
public:
	explicit LambdaCheckBox(const std::string& label,
	                        std::function<void()> onChange = nullptr)
	    : CheckBox(label), onChange_(std::move(onChange)) {}

	void setOnChange(std::function<void()> onChange) {
		onChange_ = std::move(onChange);
	}

protected:
	void onClick() override {
		ui::CheckBox::onClick();
		if (onChange_) onChange_();
	}

private:
	std::function<void()> onChange_;
};

class LambdaIconTab : public WndTabbed::IconTab {
public:
	LambdaIconTab(WndTabbed* owner, spd::Ref<watabou::noosa::Image> icon,
	              std::function<void(bool)> callback)
	    : IconTab(owner, std::move(icon)), callback_(std::move(callback)) {}

	void select(bool value) override {
		IconTab::select(value);
		if (callback_) callback_(value);
	}

private:
	std::function<void(bool)> callback_;
};

spd::Ref<WndTabbed::Tab> lambdaTab(WndTabbed* owner,
                                 spd::Ref<watabou::noosa::Image> icon,
                                 std::function<void(bool)> callback) {
	return spd::makeRef<LambdaIconTab>(owner, std::move(icon),
	                                  std::move(callback));
}

spd::Ref<watabou::noosa::BitmapText> textBlock(const std::string& text,
                                              int size) {
	return scenes::PixelScene::renderTextBlock(text, size);
}

int wrapWidth(const watabou::noosa::BitmapText& text, int screenWidth) {
	const float sx = text.scale.x > 0.0f ? text.scale.x : 1.0f;
	return static_cast<int>(
	    std::lround(static_cast<float>(screenWidth) / sx));
}

// Java: the anonymous Window opened by the UI tab's toolbar-settings button
// (WndSettings.java:430-551). Window is a Group, not a Component, so there is
// no layout() hook: the Java instance initializer's layout block runs at the
// end of the constructor, exactly like this layoutChildren().
class ToolbarSettingsWindow : public ui::Window {
public:
	ToolbarSettingsWindow(int width, int btnHeight, float gap)
	    : width_(static_cast<float>(width)),
	      btnHeight_(static_cast<float>(btnHeight)),
	      gap_(gap) {
		barDesc_ =
		    textBlock(messages::Messages::get(&UI_TAB, "mode").str(), 9);
		add(barDesc_);

		btnSplit_ = modeButton("split", ui::Toolbar::Mode::SPLIT);
		add(btnSplit_);
		btnGrouped_ = modeButton("group", ui::Toolbar::Mode::GROUP);
		add(btnGrouped_);
		btnCentered_ = modeButton("center", ui::Toolbar::Mode::CENTER);
		add(btnCentered_);

		chkQuickSwapper_ = spd::makeRef<LambdaCheckBox>(
		    messages::Messages::get(&UI_TAB, "quickslot_swapper").str());
		chkQuickSwapper_->setOnChange(
		    [chkPtr = chkQuickSwapper_.get()]() {
			    SPDSettings::quickSwapper(chkPtr->checked());
			    ui::Toolbar::updateLayout();
		    });
		chkQuickSwapper_->init();
		chkQuickSwapper_->checked(SPDSettings::quickSwapper());
		add(chkQuickSwapper_);

		swapperDesc_ = textBlock(
		    messages::Messages::get(&UI_TAB, "swapper_desc").str(), 5);
		swapperDesc_->hardlight(0x888888);
		add(swapperDesc_);

		chkFlipToolbar_ = spd::makeRef<LambdaCheckBox>(
		    messages::Messages::get(&UI_TAB, "flip_toolbar").str());
		chkFlipToolbar_->setOnChange(
		    [chkPtr = chkFlipToolbar_.get()]() {
			    SPDSettings::flipToolbar(chkPtr->checked());
			    ui::Toolbar::updateLayout();
		    });
		chkFlipToolbar_->init();
		chkFlipToolbar_->checked(SPDSettings::flipToolbar());
		add(chkFlipToolbar_);

		chkFlipTags_ = spd::makeRef<LambdaCheckBox>(
		    messages::Messages::get(&UI_TAB, "flip_indicators").str());
		chkFlipTags_->setOnChange([chkPtr = chkFlipTags_.get()]() {
			SPDSettings::flipTags(chkPtr->checked());
			// Java: GameScene.layoutTags();
			scenes::GameScene::layoutTags();
		});
		chkFlipTags_->init();
		chkFlipTags_->checked(SPDSettings::flipTags());
		add(chkFlipTags_);

		layoutChildren();
	}

	void layoutChildren() {
		// Java: resize(WIDTH_P, 0).
		resize(static_cast<int>(width_), 0);

		barDesc_->x = (width_ - barDesc_->widthScaled()) / 2.0f;
		barDesc_->y = gap_;
		scenes::PixelScene::align(barDesc_.get());

		const int btnWidth = static_cast<int>(width_ - 2.0f * gap_) / 3;
		const float btnH = btnHeight_ - 2.0f;
		btnSplit_->setRect(
		    0.0f, barDesc_->y + barDesc_->heightScaled() + gap_,
		    static_cast<float>(btnWidth), btnH);
		btnGrouped_->setRect(btnSplit_->right() + gap_, btnSplit_->top(),
		                     static_cast<float>(btnWidth), btnH);
		btnCentered_->setRect(btnGrouped_->right() + gap_,
		                      btnSplit_->top(),
		                      static_cast<float>(btnWidth), btnH);

		chkQuickSwapper_->setRect(0.0f, btnGrouped_->bottom() + gap_,
		                          width_, btnHeight_);

		swapperDesc_->maxWidth(
		    wrapWidth(*swapperDesc_, static_cast<int>(width_)));
		swapperDesc_->x = 0.0f;
		swapperDesc_->y = chkQuickSwapper_->bottom() + 1.0f;
		const float swapperBottom =
		    swapperDesc_->y + swapperDesc_->heightScaled();

		if (width_ > 200.0f) {
			const float half = width_ / 2.0f - 1.0f;
			chkFlipToolbar_->setRect(0.0f, swapperBottom + gap_, half,
			                         btnHeight_);
			chkFlipTags_->setRect(chkFlipToolbar_->right() + gap_,
			                      chkFlipToolbar_->top(), half,
			                      btnHeight_);
		} else {
			chkFlipToolbar_->setRect(0.0f, swapperBottom + gap_, width_,
			                         btnHeight_);
			chkFlipTags_->setRect(0.0f,
			                      chkFlipToolbar_->bottom() + gap_,
			                      width_, btnHeight_);
		}

		resize(static_cast<int>(width_),
		       static_cast<int>(chkFlipTags_->bottom()));
	}

private:
	static const char* modeName(ui::Toolbar::Mode mode) {
		switch (mode) {
			case ui::Toolbar::Mode::SPLIT:
				return "SPLIT";
			case ui::Toolbar::Mode::GROUP:
				return "GROUP";
			case ui::Toolbar::Mode::CENTER:
				return "CENTER";
		}
		return "SPLIT";
	}

	spd::Ref<ui::RedButton> modeButton(const char* messageKey,
	                                  ui::Toolbar::Mode mode) {
		spd::Ref<ui::RedButton> button = ui::RedButton::create(
		    messages::Messages::get(&UI_TAB, messageKey).str());
		// Raw pointer capture: a Ref here would cycle (the button owns this
		// callback, the window owns the button).
		button->setOnClick([this, mode]() {
			btnSplit_->textColor(ui::Window::WHITE);
			btnGrouped_->textColor(ui::Window::WHITE);
			btnCentered_->textColor(ui::Window::WHITE);
			buttonFor(mode)->textColor(ui::Window::TITLE_COLOR);
			SPDSettings::toolbarMode(modeName(mode));
			ui::Toolbar::updateLayout();
		});
		if (SPDSettings::toolbarMode() == modeName(mode)) {
			button->textColor(ui::Window::TITLE_COLOR);
		}
		return button;
	}

	ui::RedButton* buttonFor(ui::Toolbar::Mode mode) const {
		switch (mode) {
			case ui::Toolbar::Mode::SPLIT:
				return btnSplit_.get();
			case ui::Toolbar::Mode::GROUP:
				return btnGrouped_.get();
			case ui::Toolbar::Mode::CENTER:
				return btnCentered_.get();
		}
		return btnSplit_.get();
	}

	spd::Ref<watabou::noosa::BitmapText> barDesc_;
	spd::Ref<ui::RedButton> btnSplit_;
	spd::Ref<ui::RedButton> btnGrouped_;
	spd::Ref<ui::RedButton> btnCentered_;
	spd::Ref<LambdaCheckBox> chkQuickSwapper_;
	spd::Ref<watabou::noosa::BitmapText> swapperDesc_;
	spd::Ref<LambdaCheckBox> chkFlipToolbar_;
	spd::Ref<LambdaCheckBox> chkFlipTags_;
	float width_;
	float btnHeight_;
	float gap_;
};

}  // namespace

// ------------------------------------------------------------ DisplayTab

class WndSettings::DisplayTab : public watabou::noosa::ui::Component {
protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();

		title = textBlock(
		    messages::Messages::get(&DISPLAY_TAB, "title").str(), 9);
		title->hardlight(ui::Window::TITLE_COLOR);
		add(title);

		sep1 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF000000u));
		add(sep1);

		std::string fullscreenText =
		    messages::Messages::get(&DISPLAY_TAB, "fullscreen").str();
		if (watabou::utils::DeviceCompat::isAndroid()) {
			fullscreenText = messages::Messages::get(&DISPLAY_TAB,
			                                         "hide_navigation")
			                     .str();
		} else if (watabou::utils::DeviceCompat::isiOS()) {
			fullscreenText =
			    messages::Messages::get(&DISPLAY_TAB, "hide_gesture").str();
		}
		spd::Ref<LambdaCheckBox> chk = spd::makeRef<LambdaCheckBox>(
		    fullscreenText, nullptr);
		chkFullscreen = chk;
		// Raw pointer capture: a Ref here would cycle (the checkbox owns
		// this callback).
		chk->setOnChange([chkPtr = chk.get()]() {
			SPDSettings::fullscreen(chkPtr->checked());
		});
		chk->init();
		// PlatformSupport::supportsFullScreen() exists, but the game exposes
		// no PlatformSupport instance; desktop is assumed to support it.
		if (watabou::utils::DeviceCompat::isDesktop()) {
			chk->checked(SPDSettings::fullscreen());
		} else {
			chk->checked(true);
			chk->enable(false);
		}
		add(chk);

		if (watabou::utils::DeviceCompat::isAndroid()) {
			spd::Ref<LambdaCheckBox> chkL = spd::makeRef<LambdaCheckBox>(
			    messages::Messages::get(&DISPLAY_TAB, "landscape").str(),
			    nullptr);
			chkLandscape = chkL;
			chkL->setOnChange([chkPtr = chkL.get()]() {
				SPDSettings::landscape(chkPtr->checked());
			});
			chkL->init();
			chkL->checked(SPDSettings::landscape());
			add(chkL);
		}

		sep2 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF000000u));
		add(sep2);

		optBrightness = makeSlider(
		    messages::Messages::get(&DISPLAY_TAB, "brightness").str(),
		    messages::Messages::get(&DISPLAY_TAB, "dark").str(),
		    messages::Messages::get(&DISPLAY_TAB, "bright").str(), -2, 2,
		    [this]() {
			    const int value = optBrightness->getSelectedValue();
			    SPDSettings::brightness(value);
			    // Java: NoosaScript.brightness(1f/(1f-getSelectedValue()/10f))
			    watabou::noosa::NoosaScript::brightness(
			        1.0f / (1.0f - static_cast<float>(value) / 10.0f));
			    // Java: GameScene.updateFog();
			    scenes::GameScene::updateFog();
		    });
		optBrightness->setSelectedValue(SPDSettings::brightness());
		add(optBrightness);

		optVisGrid = makeSlider(
		    messages::Messages::get(&DISPLAY_TAB, "visual_grid").str(),
		    messages::Messages::get(&DISPLAY_TAB, "off").str(),
		    messages::Messages::get(&DISPLAY_TAB, "high").str(), -1, 2,
		    [this]() {
			    SPDSettings::visualGrid(
			        optVisGrid->getSelectedValue());
		    });
		optVisGrid->setSelectedValue(SPDSettings::visualGrid());
		add(optVisGrid);

		optFollowIntensity = makeSlider(
		    messages::Messages::get(&DISPLAY_TAB, "camera_follow").str(),
		    messages::Messages::get(&DISPLAY_TAB, "low").str(),
		    messages::Messages::get(&DISPLAY_TAB, "high").str(), 1, 4,
		    [this]() {
			    SPDSettings::cameraFollow(
			        optFollowIntensity->getSelectedValue());
		    });
		optFollowIntensity->setSelectedValue(SPDSettings::cameraFollow());
		add(optFollowIntensity);

		optScreenShake = makeSlider(
		    messages::Messages::get(&DISPLAY_TAB, "screenshake").str(),
		    messages::Messages::get(&DISPLAY_TAB, "off").str(),
		    messages::Messages::get(&DISPLAY_TAB, "high").str(), 0, 4,
		    [this]() {
			    SPDSettings::screenShake(
			        optScreenShake->getSelectedValue());
		    });
		optScreenShake->setSelectedValue(SPDSettings::screenShake());
		add(optScreenShake);
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();

		float bottom = y_;

		title->x = (width_ - title->widthScaled()) / 2.0f;
		title->y = bottom + GAP;
		sep1->size(width_, 1.0f);
		sep1->y = title->y + title->heightScaled() + 3.0f * GAP;

		bottom = sep1->y + 1.0f;

		chkFullscreen->setRect(0.0f, bottom + GAP, width_,
		                       static_cast<float>(BTN_HEIGHT));
		bottom = chkFullscreen->bottom();

		if (chkLandscape) {
			chkLandscape->setRect(0.0f, bottom + GAP, width_,
			                      static_cast<float>(BTN_HEIGHT));
			bottom = chkLandscape->bottom();
		}

		sep2->size(width_, 1.0f);
		sep2->y = bottom + GAP;
		bottom = sep2->y + 1.0f;

		if (width_ > 200.0f) {
			optBrightness->setRect(0.0f, bottom + GAP, width_ / 2.0f - GAP / 2.0f,
			                       static_cast<float>(SLIDER_HEIGHT));
			optVisGrid->setRect(optBrightness->right() + GAP,
			                    optBrightness->top(),
			                    width_ / 2.0f - GAP / 2.0f,
			                    static_cast<float>(SLIDER_HEIGHT));

			optFollowIntensity->setRect(0.0f, optVisGrid->bottom() + GAP,
			                            width_ / 2.0f - GAP / 2.0f,
			                            static_cast<float>(SLIDER_HEIGHT));
			optScreenShake->setRect(optFollowIntensity->right() + GAP,
			                        optFollowIntensity->top(),
			                        width_ / 2.0f - GAP / 2.0f,
			                        static_cast<float>(SLIDER_HEIGHT));
		} else {
			optBrightness->setRect(0.0f, bottom + GAP, width_,
			                       static_cast<float>(SLIDER_HEIGHT));
			optVisGrid->setRect(0.0f, optBrightness->bottom() + GAP, width_,
			                    static_cast<float>(SLIDER_HEIGHT));

			optFollowIntensity->setRect(0.0f, optVisGrid->bottom() + GAP,
			                            width_,
			                            static_cast<float>(SLIDER_HEIGHT));
			optScreenShake->setRect(0.0f,
			                        optFollowIntensity->bottom() + GAP,
			                        width_,
			                        static_cast<float>(SLIDER_HEIGHT));
		}

		height_ = optScreenShake->bottom();
	}

private:
	spd::Ref<ui::OptionSlider> makeSlider(
	    const std::string& titleText, const std::string& minText,
	    const std::string& maxText, int minValue, int maxValue,
	    std::function<void()> onChange) {
		spd::Ref<LambdaSlider> slider = spd::makeRef<LambdaSlider>(
		    titleText, minText, maxText, minValue, maxValue,
		    std::move(onChange));
		slider->init();
		return slider;
	}

	spd::Ref<watabou::noosa::BitmapText> title;
	spd::Ref<watabou::noosa::ColorBlock> sep1;
	spd::Ref<ui::CheckBox> chkFullscreen;
	spd::Ref<ui::CheckBox> chkLandscape;
	spd::Ref<watabou::noosa::ColorBlock> sep2;
	spd::Ref<ui::OptionSlider> optBrightness;
	spd::Ref<ui::OptionSlider> optVisGrid;
	spd::Ref<ui::OptionSlider> optFollowIntensity;
	spd::Ref<ui::OptionSlider> optScreenShake;
};

// ----------------------------------------------------------------- UITab

class WndSettings::UITab : public watabou::noosa::ui::Component {
protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();

		title =
		    textBlock(messages::Messages::get(&UI_TAB, "title").str(), 9);
		title->hardlight(ui::Window::TITLE_COLOR);
		add(title);

		sep1 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF000000u));
		add(sep1);

		// Add the UI-size slider only if the device has enough space.
		const float wMin =
		    static_cast<float>(watabou::noosa::Game::width) /
		    scenes::PixelScene::MIN_WIDTH_FULL;
		const float hMin =
		    static_cast<float>(watabou::noosa::Game::height) /
		    scenes::PixelScene::MIN_HEIGHT_FULL;
		if (std::min(wMin, hMin) >=
		    2.0f * watabou::noosa::Game::density) {
			spd::Ref<LambdaSlider> slider = spd::makeRef<LambdaSlider>(
			    messages::Messages::get(&UI_TAB, "ui_mode").str(),
			    messages::Messages::get(&UI_TAB, "mobile").str(),
			    messages::Messages::get(&UI_TAB, "full").str(), 0, 2,
			    nullptr);
			slider->init();
			slider->setOnChange([sliderPtr = slider.get()]() {
				SPDSettings::interfaceSize(sliderPtr->getSelectedValue());
				ShatteredPixelDungeon::seamlessResetScene();
			});
			optUIMode = slider;
			optUIMode->setSelectedValue(SPDSettings::interfaceSize());
			add(optUIMode);
		}

		if (static_cast<int>(std::ceil(
		        2.0f * watabou::noosa::Game::density)) <
		    static_cast<int>(scenes::PixelScene::maxDefaultZoom)) {
			spd::Ref<LambdaSlider> slider = spd::makeRef<LambdaSlider>(
			    messages::Messages::get(&UI_TAB, "scale").str(),
			    std::to_string(static_cast<int>(std::ceil(
			        2.0f * watabou::noosa::Game::density))) +
			        "X",
			    std::to_string(
			        static_cast<int>(scenes::PixelScene::maxDefaultZoom)) +
			        "X",
			    static_cast<int>(
			        std::ceil(2.0f * watabou::noosa::Game::density)),
			    static_cast<int>(scenes::PixelScene::maxDefaultZoom),
			    nullptr);
			slider->init();
			slider->setOnChange([sliderPtr = slider.get()]() {
				if (sliderPtr->getSelectedValue() != SPDSettings::scale()) {
					SPDSettings::scale(sliderPtr->getSelectedValue());
					ShatteredPixelDungeon::seamlessResetScene();
				}
			});
			optUIScale = slider;
			optUIScale->setSelectedValue(
			    static_cast<int>(scenes::PixelScene::defaultZoom));
			add(optUIScale);
		}

		if (SPDSettings::interfaceSize() == 0) {
			btnToolbarSettings = ui::RedButton::create(
			    messages::Messages::get(&UI_TAB, "toolbar_settings")
			        .str(),
			    9);
			btnToolbarSettings->setOnClick([this]() {
				addToWindow(spd::makeRef<ToolbarSettingsWindow>(
				    WIDTH_P, BTN_HEIGHT, GAP));
			});
			add(btnToolbarSettings);
		} else {
			spd::Ref<LambdaCheckBox> chk = spd::makeRef<LambdaCheckBox>(
			    messages::Messages::get(&UI_TAB, "flip_indicators")
			        .str(),
			    nullptr);
			chkFlipTags = chk;
			chk->setOnChange([chkPtr = chk.get()]() {
				SPDSettings::flipTags(chkPtr->checked());
				// Java: GameScene.layoutTags();
				scenes::GameScene::layoutTags();
			});
			chk->init();
			chk->checked(SPDSettings::flipTags());
			add(chk);
		}

		sep2 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF000000u));
		add(sep2);

		spd::Ref<LambdaCheckBox> chkF = spd::makeRef<LambdaCheckBox>(
		    messages::Messages::get(&UI_TAB, "system_font").str(), nullptr);
		chkFont = chkF;
		chkF->setOnChange([chkPtr = chkF.get()]() {
			SPDSettings::systemFont(chkPtr->checked());
			// Java does this in a beforeCreate callback; the port's
			// seamlessResetScene has no callback overload, so the setting
			// is applied first.
			ShatteredPixelDungeon::seamlessResetScene();
		});
		chkF->init();
		chkF->checked(SPDSettings::systemFont());
		add(chkF);

		spd::Ref<LambdaCheckBox> chkV = spd::makeRef<LambdaCheckBox>(
		    messages::Messages::get(&UI_TAB, "vibration").str(), nullptr);
		chkVibrate = chkV;
		chkV->setOnChange([chkPtr = chkV.get()]() {
			SPDSettings::vibration(chkPtr->checked());
			if (chkPtr->checked()) {
				watabou::input::ControllerHandler::vibrate(250);
			}
		});
		chkV->init();
		chkV->enable(watabou::input::ControllerHandler::vibrationSupported());
		if (chkV->active) {
			chkV->checked(SPDSettings::vibration());
		}
		add(chkV);
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();

		title->x = (width_ - title->widthScaled()) / 2.0f;
		title->y = y_ + GAP;
		sep1->size(width_, 1.0f);
		sep1->y = title->y + title->heightScaled() + 3.0f * GAP;

		height_ = sep1->y + 1.0f;

		if (optUIMode && optUIScale && width_ > 200.0f) {
			optUIMode->setRect(0.0f, height_ + GAP, width_ / 2.0f - 1.0f,
			                   static_cast<float>(SLIDER_HEIGHT));
			optUIScale->setRect(width_ / 2.0f + 1.0f, height_ + GAP,
			                    width_ / 2.0f - 1.0f,
			                    static_cast<float>(SLIDER_HEIGHT));
			height_ = optUIScale->bottom();
		} else {
			if (optUIMode) {
				optUIMode->setRect(0.0f, height_ + GAP, width_,
				                   static_cast<float>(SLIDER_HEIGHT));
				height_ = optUIMode->bottom();
			}
			if (optUIScale) {
				optUIScale->setRect(0.0f, height_ + GAP, width_,
				                    static_cast<float>(SLIDER_HEIGHT));
				height_ = optUIScale->bottom();
			}
		}

		if (btnToolbarSettings) {
			btnToolbarSettings->setRect(0.0f, height_ + GAP, width_,
			                            static_cast<float>(BTN_HEIGHT));
			height_ = btnToolbarSettings->bottom();
		} else {
			chkFlipTags->setRect(0.0f, height_ + GAP, width_,
			                     static_cast<float>(BTN_HEIGHT));
			height_ = chkFlipTags->bottom();
		}

		sep2->size(width_, 1.0f);
		sep2->y = height_ + GAP;

		if (width_ > 200.0f) {
			chkFont->setRect(0.0f, sep2->y + 1.0f + GAP, width_ / 2.0f - 1.0f,
			                 static_cast<float>(BTN_HEIGHT));
			chkVibrate->setRect(chkFont->right() + 2.0f, chkFont->top(),
			                    width_ / 2.0f - 1.0f,
			                    static_cast<float>(BTN_HEIGHT));
			height_ = chkVibrate->bottom();
		} else {
			chkFont->setRect(0.0f, sep2->y + 1.0f + GAP, width_,
			                 static_cast<float>(BTN_HEIGHT));
			chkVibrate->setRect(0.0f, chkFont->bottom() + GAP, width_,
			                    static_cast<float>(BTN_HEIGHT));
			height_ = chkVibrate->bottom();
		}
	}

private:
	spd::Ref<watabou::noosa::BitmapText> title;
	spd::Ref<watabou::noosa::ColorBlock> sep1;
	spd::Ref<ui::OptionSlider> optUIMode;
	spd::Ref<ui::OptionSlider> optUIScale;
	spd::Ref<ui::RedButton> btnToolbarSettings;
	spd::Ref<ui::CheckBox> chkFlipTags;
	spd::Ref<watabou::noosa::ColorBlock> sep2;
	spd::Ref<ui::CheckBox> chkFont;
	spd::Ref<ui::CheckBox> chkVibrate;
};

// -------------------------------------------------------------- InputTab

class WndSettings::InputTab : public watabou::noosa::ui::Component {
protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();

		title = textBlock(
		    messages::Messages::get(&INPUT_TAB, "title").str(), 9);
		title->hardlight(ui::Window::TITLE_COLOR);
		add(title);

		sep1 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF000000u));
		add(sep1);

		if (watabou::utils::DeviceCompat::hasHardKeyboard()) {
			btnKeyBindings = ui::RedButton::create(
			    messages::Messages::get(&INPUT_TAB, "key_bindings").str());
			btnKeyBindings->setOnClick([]() {
				addToWindow(spd::makeRef<WndKeyBindings>(false));
			});
			add(btnKeyBindings);
		}

		if (watabou::input::ControllerHandler::isControllerConnected()) {
			btnControllerBindings = ui::RedButton::create(
			    messages::Messages::get(&INPUT_TAB, "controller_bindings")
			        .str());
			btnControllerBindings->setOnClick([]() {
				addToWindow(spd::makeRef<WndKeyBindings>(true));
			});
			add(btnControllerBindings);
		}

		sep2 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF000000u));
		add(sep2);

		spd::Ref<LambdaSlider> controlSens = spd::makeRef<LambdaSlider>(
		    messages::Messages::get(&INPUT_TAB, "controller_sensitivity")
		        .str(),
		    "1", "10", 1, 10, nullptr);
		controlSens->init();
		controlSens->setOnChange([sliderPtr = controlSens.get()]() {
			SPDSettings::controllerPointerSensitivity(
			    sliderPtr->getSelectedValue());
		});
		optControlSens = controlSens;
		optControlSens->setSelectedValue(
		    SPDSettings::controllerPointerSensitivity());
		add(optControlSens);

		spd::Ref<LambdaSlider> holdMove = spd::makeRef<LambdaSlider>(
		    messages::Messages::get(&INPUT_TAB, "movement_sensitivity")
		        .str(),
		    messages::Messages::get(&INPUT_TAB, "off").str(),
		    messages::Messages::get(&INPUT_TAB, "high").str(), 0, 4,
		    nullptr);
		holdMove->init();
		holdMove->setOnChange([sliderPtr = holdMove.get()]() {
			SPDSettings::movementHoldSensitivity(
			    sliderPtr->getSelectedValue());
		});
		optHoldMoveSens = holdMove;
		optHoldMoveSens->setSelectedValue(
		    SPDSettings::movementHoldSensitivity());
		add(optHoldMoveSens);
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();

		title->x = (width_ - title->widthScaled()) / 2.0f;
		title->y = y_ + GAP;
		sep1->size(width_, 1.0f);
		sep1->y = title->y + title->heightScaled() + 3.0f * GAP;

		height_ = sep1->y + 1.0f;

		if (width_ > 200.0f && btnKeyBindings && btnControllerBindings) {
			btnKeyBindings->setRect(0.0f, height_ + GAP, width_ / 2.0f - 1.0f,
			                        static_cast<float>(BTN_HEIGHT));
			btnControllerBindings->setRect(
			    width_ / 2.0f + 1.0f, height_ + GAP, width_ / 2.0f - 1.0f,
			    static_cast<float>(BTN_HEIGHT));
			height_ = btnControllerBindings->bottom();
		} else {
			if (btnKeyBindings) {
				btnKeyBindings->setRect(0.0f, height_ + GAP, width_,
				                        static_cast<float>(BTN_HEIGHT));
				height_ = btnKeyBindings->bottom();
			}
			if (btnControllerBindings) {
				btnControllerBindings->setRect(0.0f, height_ + GAP, width_,
				                               static_cast<float>(BTN_HEIGHT));
				height_ = btnControllerBindings->bottom();
			}
		}

		sep2->size(width_, 1.0f);
		sep2->y = height_ + GAP;

		if (width_ > 200.0f) {
			optControlSens->setRect(0.0f, sep2->y + 1.0f + GAP,
			                        width_ / 2.0f - 1.0f,
			                        static_cast<float>(SLIDER_HEIGHT));
			optHoldMoveSens->setRect(width_ / 2.0f + 1.0f,
			                         optControlSens->top(),
			                         width_ / 2.0f - 1.0f,
			                         static_cast<float>(SLIDER_HEIGHT));
		} else {
			optControlSens->setRect(0.0f, sep2->y + 1.0f + GAP, width_,
			                        static_cast<float>(SLIDER_HEIGHT));
			optHoldMoveSens->setRect(0.0f, optControlSens->bottom() + GAP,
			                         width_,
			                         static_cast<float>(SLIDER_HEIGHT));
		}

		height_ = optHoldMoveSens->bottom();
	}

private:
	spd::Ref<watabou::noosa::BitmapText> title;
	spd::Ref<watabou::noosa::ColorBlock> sep1;
	spd::Ref<ui::RedButton> btnKeyBindings;
	spd::Ref<ui::RedButton> btnControllerBindings;
	spd::Ref<watabou::noosa::ColorBlock> sep2;
	spd::Ref<ui::OptionSlider> optControlSens;
	spd::Ref<ui::OptionSlider> optHoldMoveSens;
};

// --------------------------------------------------------------- DataTab

class WndSettings::DataTab : public watabou::noosa::ui::Component {
protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();

		title = textBlock(
		    messages::Messages::get(&DATA_TAB, "title").str(), 9);
		title->hardlight(ui::Window::TITLE_COLOR);
		add(title);

		sep1 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF000000u));
		add(sep1);

		spd::Ref<LambdaCheckBox> chkN = spd::makeRef<LambdaCheckBox>(
		    messages::Messages::get(&DATA_TAB, "news").str(), nullptr);
		chkNews = chkN;
		chkN->setOnChange([chkPtr = chkN.get()]() {
			SPDSettings::news(chkPtr->checked());
			services::news::News::clearArticles();
		});
		chkN->init();
		chkN->checked(SPDSettings::news());
		add(chkN);

		if (services::updates::Updates::supportsUpdates() &&
		    services::updates::Updates::supportsUpdatePrompts()) {
			spd::Ref<LambdaCheckBox> chkU = spd::makeRef<LambdaCheckBox>(
			    messages::Messages::get(&DATA_TAB, "updates").str(),
			    nullptr);
			chkUpdates = chkU;
			chkU->setOnChange([chkPtr = chkU.get()]() {
				SPDSettings::updates(chkPtr->checked());
				services::updates::Updates::clearUpdate();
			});
			chkU->init();
			chkU->checked(SPDSettings::updates());
			add(chkU);

			if (services::updates::Updates::supportsBetaChannel()) {
				spd::Ref<LambdaCheckBox> chkB =
				    spd::makeRef<LambdaCheckBox>(
				        messages::Messages::get(&DATA_TAB, "betas")
				            .str(),
				        nullptr);
				chkBetas = chkB;
				chkB->setOnChange([chkPtr = chkB.get()]() {
					SPDSettings::betas(chkPtr->checked());
					services::updates::Updates::clearUpdate();
				});
				chkB->init();
				chkB->checked(SPDSettings::betas());
				add(chkB);
			}
		}

		if (!watabou::utils::DeviceCompat::isDesktop()) {
			spd::Ref<LambdaCheckBox> chkW = spd::makeRef<LambdaCheckBox>(
			    messages::Messages::get(&DATA_TAB, "wifi").str(), nullptr);
			chkWifi = chkW;
			chkW->setOnChange([chkPtr = chkW.get()]() {
				SPDSettings::WiFi(chkPtr->checked());
			});
			chkW->init();
			chkW->checked(SPDSettings::WiFi());
			add(chkW);
		}

		if (watabou::utils::DeviceCompat::isAndroid()) {
			sep2 = spd::makeRef<watabou::noosa::ColorBlock>(
			    1.0f, 1.0f, static_cast<int>(0xFF000000u));
			add(sep2);

			btnBackupRestore = ui::RedButton::create(
			    messages::Messages::get(&DATA_TAB, "backup").str());
			btnBackupRestore->setOnClick([]() {
				// Java: if (scene instanceof GameScene) GameScene.show(
				//   new WndError(Messages.get(DataTab.this,
				//   "backup_main_menu"))); else scene.addToFront(
				//   new WndAndroidLocalBackupRestore());
				if (scenes::GameScene::scene != nullptr &&
				    watabou::noosa::Game::scene() ==
				        static_cast<watabou::noosa::Scene*>(
				            scenes::GameScene::scene)) {
					scenes::GameScene::show(spd::makeRef<WndError>(
					    messages::Messages::get(&DATA_TAB,
					                            "backup_main_menu")
					        .str()));
				} else {
					// Java: scene.addToFront(new
					// WndAndroidLocalBackupRestore()).
					addToWindow(scenes::PixelScene::makeRestorableWindow<
					            WndAndroidLocalBackupRestore>());
				}
			});
			add(btnBackupRestore);
		}
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();

		title->x = (width_ - title->widthScaled()) / 2.0f;
		title->y = y_ + GAP;
		sep1->size(width_, 1.0f);
		sep1->y = title->y + title->heightScaled() + 3.0f * GAP;

		float pos;
		if (width_ > 200.0f && chkUpdates) {
			chkNews->setRect(0.0f, sep1->y + 1.0f + GAP,
			                 width_ / 2.0f - 1.0f,
			                 static_cast<float>(BTN_HEIGHT));
			chkUpdates->setRect(chkNews->right() + GAP, chkNews->top(),
			                    width_ / 2.0f - 1.0f,
			                    static_cast<float>(BTN_HEIGHT));
			pos = chkUpdates->bottom();
		} else {
			chkNews->setRect(0.0f, sep1->y + 1.0f + GAP, width_,
			                 static_cast<float>(BTN_HEIGHT));
			pos = chkNews->bottom();
			if (chkUpdates) {
				chkUpdates->setRect(0.0f, chkNews->bottom() + GAP, width_,
				                    static_cast<float>(BTN_HEIGHT));
				pos = chkUpdates->bottom();
			}
		}

		if (chkBetas) {
			chkBetas->setRect(0.0f, pos + GAP, width_,
			                  static_cast<float>(BTN_HEIGHT));
			pos = chkBetas->bottom();
		}
		if (chkWifi) {
			chkWifi->setRect(0.0f, pos + GAP, width_,
			                 static_cast<float>(BTN_HEIGHT));
			pos = chkWifi->bottom();
		}
		if (sep2) {
			sep2->size(width_, 1.0f);
			sep2->y = pos + GAP;
			pos = sep2->y + 1.0f;
		}
		if (btnBackupRestore) {
			btnBackupRestore->setRect(0.0f, pos + GAP, width_,
			                          static_cast<float>(BTN_HEIGHT));
			pos = btnBackupRestore->bottom();
		}

		height_ = pos;
	}

private:
	spd::Ref<watabou::noosa::BitmapText> title;
	spd::Ref<watabou::noosa::ColorBlock> sep1;
	spd::Ref<ui::CheckBox> chkNews;
	spd::Ref<ui::CheckBox> chkUpdates;
	spd::Ref<ui::CheckBox> chkBetas;
	spd::Ref<ui::CheckBox> chkWifi;
	spd::Ref<watabou::noosa::ColorBlock> sep2;
	spd::Ref<ui::RedButton> btnBackupRestore;
};

// -------------------------------------------------------------- AudioTab

class WndSettings::AudioTab : public watabou::noosa::ui::Component {
protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();

		title = textBlock(
		    messages::Messages::get(&AUDIO_TAB, "title").str(), 9);
		title->hardlight(ui::Window::TITLE_COLOR);
		add(title);

		sep1 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF000000u));
		add(sep1);

		spd::Ref<LambdaSlider> music = spd::makeRef<LambdaSlider>(
		    messages::Messages::get(&AUDIO_TAB, "music_vol").str(), "0",
		    "10", 0, 10, nullptr);
		music->init();
		music->setOnChange([sliderPtr = music.get()]() {
			SPDSettings::musicVol(sliderPtr->getSelectedValue());
		});
		optMusic = music;
		optMusic->setSelectedValue(SPDSettings::musicVol());
		add(optMusic);

		spd::Ref<LambdaCheckBox> chkM = spd::makeRef<LambdaCheckBox>(
		    messages::Messages::get(&AUDIO_TAB, "music_mute").str(),
		    nullptr);
		chkMusicMute = chkM;
		chkM->setOnChange([chkPtr = chkM.get()]() {
			SPDSettings::music(!chkPtr->checked());
		});
		chkM->init();
		chkM->checked(!SPDSettings::music());
		add(chkM);

		sep2 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF000000u));
		add(sep2);

		spd::Ref<LambdaSlider> sfx = spd::makeRef<LambdaSlider>(
		    messages::Messages::get(&AUDIO_TAB, "sfx_vol").str(), "0",
		    "10", 0, 10, nullptr);
		sfx->init();
		sfx->setOnChange([sliderPtr = sfx.get()]() {
			SPDSettings::SFXVol(sliderPtr->getSelectedValue());
			// Java: if (Random.Int(100) == 0) play(MIMIC); else
			// play(Random.oneOf(GOLD, HIT, ITEM, SHATTER, EVOKE, SECRET)).
			if (watabou::utils::Random::Int(100) == 0) {
				watabou::noosa::Sample::instance().play(Assets::Sounds::MIMIC);
			} else {
				const char* options[] = {
				    Assets::Sounds::GOLD,   Assets::Sounds::HIT,
				    Assets::Sounds::ITEM,   Assets::Sounds::SHATTER,
				    Assets::Sounds::EVOKE,  Assets::Sounds::SECRET};
				watabou::noosa::Sample::instance().play(
				    watabou::utils::Random::oneOf(options, 6));
			}
		});
		optSFX = sfx;
		optSFX->setSelectedValue(SPDSettings::SFXVol());
		add(optSFX);

		spd::Ref<LambdaCheckBox> chkS = spd::makeRef<LambdaCheckBox>(
		    messages::Messages::get(&AUDIO_TAB, "sfx_mute").str(),
		    nullptr);
		chkMuteSFX = chkS;
		chkS->setOnChange([chkPtr = chkS.get()]() {
			SPDSettings::soundFx(!chkPtr->checked());
			// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK ).
			watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK);
		});
		chkS->init();
		chkS->checked(!SPDSettings::soundFx());
		add(chkS);

		if (watabou::utils::DeviceCompat::isiOS()) {
			sep3 = spd::makeRef<watabou::noosa::ColorBlock>(
			    1.0f, 1.0f, static_cast<int>(0xFF000000u));
			add(sep3);

			spd::Ref<LambdaCheckBox> chkSilent =
			    spd::makeRef<LambdaCheckBox>(
			        messages::Messages::get(&AUDIO_TAB, "ignore_silent")
			            .str());
			chkIgnoreSilent = chkSilent;
			chkSilent->setOnChange([chkPtr = chkSilent.get()]() {
				SPDSettings::ignoreSilentMode(chkPtr->checked());
			});
			chkSilent->init();
			chkSilent->checked(SPDSettings::ignoreSilentMode());
			add(chkSilent);
		} else if (watabou::utils::DeviceCompat::isDesktop()) {
			sep3 = spd::makeRef<watabou::noosa::ColorBlock>(
			    1.0f, 1.0f, static_cast<int>(0xFF000000u));
			add(sep3);

			spd::Ref<LambdaCheckBox> chkBG = spd::makeRef<LambdaCheckBox>(
			    messages::Messages::get(&AUDIO_TAB, "music_bg").str());
			chkMusicBG = chkBG;
			chkBG->setOnChange([chkPtr = chkBG.get()]() {
				SPDSettings::playMusicInBackground(chkPtr->checked());
			});
			chkBG->init();
			chkBG->checked(SPDSettings::playMusicInBackground());
			add(chkBG);
		}
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();

		title->x = (width_ - title->widthScaled()) / 2.0f;
		title->y = y_ + GAP;
		sep1->size(width_, 1.0f);
		sep1->y = title->y + title->heightScaled() + 3.0f * GAP;

		if (width_ > 200.0f) {
			optMusic->setRect(0.0f, sep1->y + 1.0f + GAP, width_ / 2.0f - 1.0f,
			                  static_cast<float>(SLIDER_HEIGHT));
			chkMusicMute->setRect(0.0f, optMusic->bottom() + GAP,
			                      width_ / 2.0f - 1.0f,
			                      static_cast<float>(BTN_HEIGHT));

			sep2->size(width_, 1.0f);
			sep2->y = sep1->y;  // just have them overlap

			optSFX->setRect(optMusic->right() + 2.0f, sep2->y + 1.0f + GAP,
			                width_ / 2.0f - 1.0f,
			                static_cast<float>(SLIDER_HEIGHT));
			chkMuteSFX->setRect(chkMusicMute->right() + 2.0f,
			                    optSFX->bottom() + GAP,
			                    width_ / 2.0f - 1.0f,
			                    static_cast<float>(BTN_HEIGHT));
		} else {
			optMusic->setRect(0.0f, sep1->y + 1.0f + GAP, width_,
			                  static_cast<float>(SLIDER_HEIGHT));
			chkMusicMute->setRect(0.0f, optMusic->bottom() + GAP, width_,
			                      static_cast<float>(BTN_HEIGHT));

			sep2->size(width_, 1.0f);
			sep2->y = chkMusicMute->bottom() + GAP;

			optSFX->setRect(0.0f, sep2->y + 1.0f + GAP, width_,
			                static_cast<float>(SLIDER_HEIGHT));
			chkMuteSFX->setRect(0.0f, optSFX->bottom() + GAP, width_,
			                    static_cast<float>(BTN_HEIGHT));
		}

		height_ = chkMuteSFX->bottom();

		if (chkIgnoreSilent) {
			sep3->size(width_, 1.0f);
			sep3->y = chkMuteSFX->bottom() + GAP;
			chkIgnoreSilent->setRect(0.0f, sep3->y + 1.0f + GAP, width_,
			                         static_cast<float>(BTN_HEIGHT));
			height_ = chkIgnoreSilent->bottom();
		} else if (chkMusicBG) {
			sep3->size(width_, 1.0f);
			sep3->y = chkMuteSFX->bottom() + GAP;
			chkMusicBG->setRect(0.0f, sep3->y + 1.0f + GAP, width_,
			                    static_cast<float>(BTN_HEIGHT));
			height_ = chkMusicBG->bottom();
		}
	}

private:
	spd::Ref<watabou::noosa::BitmapText> title;
	spd::Ref<watabou::noosa::ColorBlock> sep1;
	spd::Ref<ui::OptionSlider> optMusic;
	spd::Ref<ui::CheckBox> chkMusicMute;
	spd::Ref<watabou::noosa::ColorBlock> sep2;
	spd::Ref<ui::OptionSlider> optSFX;
	spd::Ref<ui::CheckBox> chkMuteSFX;
	spd::Ref<watabou::noosa::ColorBlock> sep3;
	spd::Ref<ui::CheckBox> chkIgnoreSilent;
	spd::Ref<ui::CheckBox> chkMusicBG;
};

// -------------------------------------------------------------- LangsTab

class WndSettings::LangsTab : public watabou::noosa::ui::Component {
protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();

		title =
		    textBlock(messages::Messages::get(&LANGS_TAB, "title").str(), 9);
		title->hardlight(ui::Window::TITLE_COLOR);
		add(title);

		sep1 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF000000u));
		add(sep1);

		txtLangInfo = textBlock("", 6);
		const spd::String langCode = messages::Messages::languageCode();
		std::string info = "_" +
		                   messages::Messages::titleCase(langCode).str() +
		                   "_ - ";
		if (langCode.equals("en")) {
			info +=
			    "This is the source language, written by the developer.";
		} else {
			// TODO: Languages::status() is not ported; the unfinished text
			// stands in for the completed/unreviewed/unfinished branch.
			info += messages::Messages::get(&LANGS_TAB, "unfinished").str();
		}
		txtLangInfo->text(info);
		add(txtLangInfo);

		sep2 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF000000u));
		add(sep2);

		// TODO: Languages is not ported, so there are no language buttons
		// and no credits window.

		sep3 = spd::makeRef<watabou::noosa::ColorBlock>(
		    1.0f, 1.0f, static_cast<int>(0xFF000000u));
		add(sep3);

		txtTranifex = textBlock(
		    messages::Messages::get(&LANGS_TAB, "transifex").str(), 5);
		add(txtTranifex);
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();

		title->x = (width_ - title->widthScaled()) / 2.0f;
		title->y = y_ + GAP;
		sep1->size(width_, 1.0f);
		sep1->y = title->y + title->heightScaled() + 3.0f * GAP;

		txtLangInfo->x = 0.0f;
		txtLangInfo->y = sep1->y + 1.0f + GAP;
		txtLangInfo->maxWidth(
		    wrapWidth(*txtLangInfo, static_cast<int>(width_)));

		float pos = txtLangInfo->y + txtLangInfo->heightScaled() + 2.0f * GAP;

		sep2->size(width_, 1.0f);
		sep2->y = pos;
		pos += 2.0f;

		sep3->size(width_, 1.0f);
		sep3->y = pos;
		pos += 2.0f;

		txtTranifex->x = 0.0f;
		txtTranifex->y = pos;
		txtTranifex->maxWidth(
		    wrapWidth(*txtTranifex, static_cast<int>(width_)));

		height_ = txtTranifex->y + txtTranifex->heightScaled();
	}

private:
	spd::Ref<watabou::noosa::BitmapText> title;
	spd::Ref<watabou::noosa::ColorBlock> sep1;
	spd::Ref<watabou::noosa::BitmapText> txtLangInfo;
	spd::Ref<watabou::noosa::ColorBlock> sep2;
	spd::Ref<watabou::noosa::ColorBlock> sep3;
	spd::Ref<watabou::noosa::BitmapText> txtTranifex;
};

// ---------------------------------------------------------- WndArabicWarn

class WndSettings::WndArabicWarn : public WndTitledMessage {
public:
	WndArabicWarn()
	    : WndTitledMessage(
	          ui::get(ui::Icons::INFO),
	          "\xD8\xAF\xD8\xB9\xD9\x85 \xD8\xAA\xD8\xAC\xD8\xB1\xD9\x8A"
	          "\xD8\xA8\xD9\x8A \xD9\x84\xD9\x84\xD8\xBA\xD8\xA9 "
	          "\xD8\xA7\xD9\x84\xD8\xB9\xD8\xB1\xD8\xA8\xD9\x8A\xD8\xA9!",
	          "") {
		spd::Ref<watabou::noosa::BitmapText> textBlock =
		    scenes::PixelScene::renderTextBlock(std::string(), 6);
		textBlock->maxWidth(wrapWidth(*textBlock, width_));
		textBlock->text(
		    "_Experimental Arabic Support!_\n\nShattered Pixel Dungeon "
		    "now supports Arabic! Because Arabic is a right-to-left "
		    "language, some new text-rendering functionality was needed. "
		    "Things should work for the most part, but please let me know "
		    "if you encounter issues! You can switch the language back to "
		    "English in the settings menu.");
		textBlock->x = 0.0f;
		textBlock->y =
		    static_cast<float>(height_) + 2.0f * static_cast<float>(GAP);
		add(textBlock);

		resize(width_, static_cast<int>(textBlock->y +
		                                textBlock->heightScaled()));
	}
};

// Port addition: WelcomeScene shows the nested class, whose body lives here.
spd::Ref<ui::Window> WndSettings::arabicWarn() {
	return spd::makeRef<WndArabicWarn>();
}

// ------------------------------------------------------------- WndSettings

WndSettings::WndSettings() : WndTabbed() {
	const int width =
	    scenes::PixelScene::landscape() ? WIDTH_L : WIDTH_P;

	float height = 0.0f;

	display = spd::makeRef<DisplayTab>();
	display->init();
	display->setSize(static_cast<float>(width), 0.0f);
	height = display->height();
	add(display);

	add(lambdaTab(this, ui::get(ui::Icons::DISPLAY),
	              [this](bool value) {
		              display->visible = display->active = value;
		              if (value) last_index = 0;
	              }));

	ui = spd::makeRef<UITab>();
	ui->init();
	ui->setSize(static_cast<float>(width), 0.0f);
	height = std::max(height, ui->height());
	add(ui);

	add(lambdaTab(this, ui::get(ui::Icons::PREFS), [this](bool value) {
		ui->visible = ui->active = value;
		if (value) last_index = 1;
	}));

	input = spd::makeRef<InputTab>();
	input->init();
	input->setSize(static_cast<float>(width), 0.0f);
	height = std::max(height, input->height());

	if (watabou::utils::DeviceCompat::hasHardKeyboard() ||
	    watabou::input::ControllerHandler::isControllerConnected()) {
		add(input);
		spd::Ref<watabou::noosa::Image> icon;
		if (watabou::input::ControllerHandler::controllerActive ||
		    !watabou::utils::DeviceCompat::hasHardKeyboard()) {
			icon = ui::get(ui::Icons::CONTROLLER);
		} else {
			icon = ui::get(ui::Icons::KEYBOARD);
		}
		add(lambdaTab(this, icon, [this](bool value) {
			input->visible = input->active = value;
			if (value) last_index = 2;
		}));
	}

	data = spd::makeRef<DataTab>();
	data->init();
	data->setSize(static_cast<float>(width), 0.0f);
	height = std::max(height, data->height());
	add(data);

	add(lambdaTab(this, ui::get(ui::Icons::DATA), [this](bool value) {
		data->visible = data->active = value;
		if (value) last_index = 3;
	}));

	audio = spd::makeRef<AudioTab>();
	audio->init();
	audio->setSize(static_cast<float>(width), 0.0f);
	height = std::max(height, audio->height());
	add(audio);

	add(lambdaTab(this, ui::get(ui::Icons::AUDIO), [this](bool value) {
		audio->visible = audio->active = value;
		if (value) last_index = 4;
	}));

	langs = spd::makeRef<LangsTab>();
	langs->init();
	langs->setSize(static_cast<float>(width), 0.0f);
	height = std::max(height, langs->height());
	add(langs);

	add(lambdaTab(this, ui::get(ui::Icons::LANGS), [this](bool value) {
		langs->visible = langs->active = value;
		if (value) last_index = 5;
		// TODO: the language status tint (X_UNFINISH/__UNREVIEW) is skipped;
		// Languages is not ported.
	}));

	resize(width, static_cast<int>(std::ceil(height)));

	layoutTabs();

	if (tabs.size() == 5u && last_index >= 3) {
		// The input tab isn't visible.
		select(last_index - 1);
	} else {
		select(last_index);
	}
}

void WndSettings::hide() {
	WndTabbed::hide();
	// Resets generators because there is no need to retain chars for
	// languages not selected.
	ShatteredPixelDungeon::seamlessResetScene();
}

namespace {

const bool kRegisteredWndSettings =
	SPD_REGISTER_WINDOW(WndSettings::JAVA_NAME, WndSettings);

}  // namespace

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
