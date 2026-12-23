// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndSettings (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndSettings.java
//
// WHAT THIS IS: the settings window -- six tabs (Display, UI, Input, Data,
// Audio, Languages) of check boxes and option sliders over SPDSettings, plus
// the Arabic-support warning window.
//
// PORT NOTES / SEAMS
//   * WndKeyBindings, WndAndroidLocalBackupRestore, WndError, IconTitle,
//     Toolbar, GameLog and NoosaScript exist in this tree. Languages does NOT:
//     its header is a documented refusal (English message bundle only). Wired
//     here: the key/controller binding buttons, the toolbar-settings
//     sub-window, backup/restore (WndError on the main menu, the local backup
//     window otherwise) and brightness through NoosaScript.
//   * Wired since Wave 46: GameScene::updateFog() (brightness slider) and
//     GameScene::layoutTags() (flip-indicators checkbox). The language picker
//     and credits window stay out with Languages and SPDSettings::language().
//   * Device/platform capability checks: PlatformSupport::supportsFullScreen()
//     exists but no PlatformSupport instance is exposed; the closest
//     available constants/assumptions are used and noted at the call site.
//   * OptionSlider and CheckBox are two-phase constructs; local
//     LambdaSlider/LambdaCheckBox subclasses call init() and route their
//     onChange/onClick to a std::function.
//   * PixelScene::renderTextBlock() returns BitmapText; ui::RenderedTextBlock
//     is available where token/highlighting layout is needed.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTabbed.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndSettings : public WndTabbed {
public:
	// Java binary name (SPD_REGISTER_WINDOW / makeRestorableWindow key).
	static constexpr const char* JAVA_NAME =
	    "com.shatteredpixel.shatteredpixeldungeon.windows.WndSettings";

	WndSettings();

	void hide() override;

	// Java: public static int last_index = 0;
	static int last_index;

	// Java: public static class WndArabicWarn extends WndTitledMessage.
	class WndArabicWarn;
	// Port addition for WelcomeScene: Java calls addToFront(new
	// WndSettings.WndArabicWarn()), but the class body is private to
	// WndSettings.cpp. Returns the warning window.
	static spd::Ref<ui::Window> arabicWarn();

private:
	class DisplayTab;
	class UITab;
	class InputTab;
	class DataTab;
	class AudioTab;
	class LangsTab;

	static constexpr int WIDTH_P = 122;
	static constexpr int WIDTH_L = 223;
	static constexpr int SLIDER_HEIGHT = 21;
	static constexpr int BTN_HEIGHT = 16;
	static constexpr float GAP = 1.0f;

	spd::Ref<DisplayTab> display;
	spd::Ref<UITab> ui;
	spd::Ref<InputTab> input;
	spd::Ref<DataTab> data;
	spd::Ref<AudioTab> audio;
	spd::Ref<LangsTab> langs;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
