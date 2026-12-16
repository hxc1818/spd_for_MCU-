// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndSettings (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndSettings.java
//
// WHAT THIS IS: the settings window -- six tabs (Display, UI, Input, Data,
// Audio, Languages) of check boxes and option sliders over SPDSettings, with
// the language warning tab icon and the Arabic-support warning window.
//
// PORT NOTES / SEAMS
//   * Languages and ArabicUtils are not ported: the Languages tab keeps its
//     title/info shell (using Messages::languageCode()) but has no language
//     buttons or credits window (TODO), and the tab icon status tint is
//     skipped.
//   * Toolbar, GameLog, NoosaScript, GameScene.updateFog/layoutTags and the
//     Android backup/restore windows are not ported; each setting that needs
//     them keeps the SPDSettings write and stops at a documented TODO.
//   * Device/platform capability checks (fullscreen support, MIN_*_FULL) have
//     no exact port; the closest available constants/assumptions are used and
//     noted at the call site.
//   * OptionSlider and CheckBox are two-phase constructs; local
//     LambdaSlider/LambdaCheckBox subclasses call init() and route their
//     onChange/onClick to a std::function.
//   * RenderedTextBlock is replaced by BitmapText.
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
	WndSettings();

	void hide() override;

	// Java: public static int last_index = 0;
	static int last_index;

	// Java: public static class WndArabicWarn extends WndTitledMessage.
	class WndArabicWarn;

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
