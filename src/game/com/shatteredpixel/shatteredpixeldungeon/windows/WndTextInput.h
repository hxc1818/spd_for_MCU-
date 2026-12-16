// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndTextInput
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndTextInput.java
//
// WHAT THIS IS: the text-entry dialog -- an optional title/body, a text box
// with copy/paste buttons, and positive/negative buttons that pass the entered
// text to onSelect(). Back is ignored so writing is never lost.
//
// PORT NOTES / SEAMS
//   * com.watabou.noosa.TextInput is NOT ported: `textBox` is forward-declared
//     and stays empty. The window chrome, title/body and buttons are laid out
//     exactly, but reading/writing/clipboard operations on the box are TODOs
//     until TextInput lands.
//   * RenderedTextBlock is replaced by BitmapText.
//   * Java's `title != null` / `body != null` / `negTxt != null` become
//     non-empty-string checks (the port's null-String convention).
//   * WndTextInput::offset SHADOWS Window::offset (not virtual in the port);
//     Window::boundOffsetWithMargin calls the base version internally.
//   * PointerEvent.clearKeyboardThisPress is kept at the end of the
//     constructor, exactly like Java.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
class TextInput;
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndTextInput : public ui::Window {
public:
	WndTextInput(const std::string& title, const std::string& body,
	             const std::string& initialValue, int maxLength,
	             bool multiLine, const std::string& posTxt,
	             const std::string& negTxt);

	// Java: @Override public void offset( int xOffset, int yOffset ) --
	// shadows the non-virtual Window::offset in the port.
	void offset(int xOffset, int yOffset);

	// Java: public void onSelect( boolean positive, String text ) {}
	virtual void onSelect(bool positive, const std::string& text);

	void onBackPressed() override;

protected:
	// Java's constants.
	static constexpr int WIDTH = 135;
	static constexpr int W_LAND_EXTRA = 220;
	static constexpr int MARGIN = 1;
	static constexpr int BUTTON_HEIGHT = 16;

	// Java: protected TextInput textBox; -- TextInput is not ported yet.
	spd::Ref<watabou::noosa::TextInput> textBox;

	spd::Ref<ui::RedButton> btnCopy;
	spd::Ref<ui::RedButton> btnPaste;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
