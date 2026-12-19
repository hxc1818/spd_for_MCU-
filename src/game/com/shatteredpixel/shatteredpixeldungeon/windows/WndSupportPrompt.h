// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndSupportPrompt
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndSupportPrompt.java
//
// WHAT THIS IS: the "support the developer" prompt -- a title, an intro text
// mixing the WndSupportPrompt and SupporterScene messages, a Patreon link
// button and a close button. hide() is a no-op so the player must use one of
// the buttons.
//
// PORT NOTES / SEAMS
//   * The title is the real IconTitle with the SHPX icon.
//   * SupporterScene is ported: its patreon_msg/patreon_english/supporter_link
//     messages are looked up through the same MessageClass chain.
//   * ShatteredPixelDungeon.platform.openURI is not ported: the link button
//     keeps its layout and records the nag, but opening the URI is a TODO.
//   * Messages.lang()/Languages is not ported; the English-only branch uses
//     Messages::languageCode().
//   * RenderedTextBlock is replaced by BitmapText.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndSupportPrompt : public ui::Window {
public:
	// Java binary name (SPD_REGISTER_WINDOW / makeRestorableWindow key).
	static constexpr const char* JAVA_NAME =
	    "com.shatteredpixel.shatteredpixeldungeon.windows.WndSupportPrompt";

	WndSupportPrompt();

	void hide() override;

protected:
	// Java: protected static final int WIDTH_P = 120; WIDTH_L = 200;
	static constexpr int WIDTH_P = 120;
	static constexpr int WIDTH_L = 200;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
