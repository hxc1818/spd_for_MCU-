// SPD C++17 port -- com.watabou.noosa.TextInput (SPN v4.0.3)
//
// Faithful port of the NON-libGDX API surface of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/TextInput.java
//
// WHAT HAS NO C++ COUNTERPART (documented, not invented)
//   * libGDX's Stage/Container/TextField/TextArea/Skin and the `gdx/textfield.json`
//     skin. There is no scene2d in this port.
//   * The onscreen keyboard, the platform font lookup and the OS clipboard
//     (Game.platform.setOnscreenKeyboardVisible / Gdx.app.getClipboard()).
//     The clipboard is an in-memory string here, exposed through clipboard()
//     so a platform backend can replace it later.
//   * The GL state juggling in draw() (Quad indices, Script/Texture/Blending).
//     Component::draw() is enough in the software renderer.
//
// WHAT IS KEPT
//   * the public API (setText/getText/setMaxLength/copyToClipboard/
//     pasteFromClipboard) and the three overridable callbacks
//     (enterPressed/onChanged/onClipBoardUpdate).
//   * the NinePatch background and Java's layout() math (background margins,
//     camera zoom, top-left container placement).
//   * the text-buffer behaviour libGDX's TextField provided, written out as
//     plain string/cursor operations so it can be tested headlessly:
//     insertion with selection replacement and max length, backspace/delete,
//     cursor movement, select-all, copy/cut/paste, and Enter firing
//     enterPressed() in single-line mode.

#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class TextInput : public ui::Component {
public:
	// Java: public TextInput( NinePatch bg, boolean multiline, int size )
	TextInput(const spd::Ref<NinePatch>& bg, bool multiline, int size);

	// Java: public void enterPressed() {} / onChanged() {} /
	//       onClipBoardUpdate() {}
	virtual void enterPressed();
	virtual void onChanged();
	virtual void onClipBoardUpdate();

	// Java: public void setText( String text )
	void setText(const std::string& text);
	// Java: public void setMaxLength( int maxLength )
	void setMaxLength(int maxLength);
	// Java: public String getText()
	std::string getText() const;
	// Java: public void copyToClipboard()
	void copyToClipboard();
	// Java: public void pasteFromClipboard()
	void pasteFromClipboard();

	// Port-only: the in-memory stand-in for Gdx.app.getClipboard().
	static std::string& clipboard();

	// Port-only: feed one semantic HAL action (hal.h enum HalAction) into the
	// buffer. The HAL has no text-event group, so this is the whole keyboard
	// glue: CONFIRM enters (or inserts a newline when multiline), BACK deletes
	// backwards, CYCLE selects all. Returns true when the action was consumed;
	// pointer/scroll/movement actions are not text editing and return false.
	bool handleAction(int action);

	// Port-only buffer operations (libGDX's TextField owned these).
	void insertText(const std::string& text);
	void backspace();
	void deleteForward();
	void moveCursor(int delta);
	void selectAll();
	bool hasSelection() const;
	std::string selectedText() const;
	int cursorPosition() const { return cursor_; }
	void setCursorPosition(int position);

	// Port-only accessors for the libGDX-only constructor arguments.
	bool multiline() const { return multiline_; }
	int textSize() const { return size_; }

	// Port-only: the container rectangle computed by layout(), in game
	// coordinates (the scene2d container lives in screen coordinates in Java).
	float containerX() const { return containerX_; }
	float containerY() const { return containerY_; }
	float containerWidth() const { return containerWidth_; }
	float containerHeight() const { return containerHeight_; }

	void update() override;

protected:
	void layout() override;

private:
	int selectionStart() const;
	int selectionEnd() const;
	void deleteSelection();
	void clampCursor();

	// Java: private NinePatch bg;
	spd::Ref<NinePatch> bg_;
	// Java: constructor arguments multiline / size.
	bool multiline_ = false;
	int size_ = 0;

	std::string text_;
	// Java: TextField.setMaxLength(int); 0 means unlimited here (libGDX
	// uses -1 for that, but 0 is the natural C++ default).
	int maxLength_ = 0;

	int cursor_ = 0;
	int selectionAnchor_ = 0;

	float containerX_ = 0;
	float containerY_ = 0;
	float containerWidth_ = 0;
	float containerHeight_ = 0;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
