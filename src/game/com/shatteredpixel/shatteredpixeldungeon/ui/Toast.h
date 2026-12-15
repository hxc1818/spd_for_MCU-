// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.Toast
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/Toast.java
//
// WHAT THIS IS: the small dismissible notification: a TOAST_TR chrome patch,
// a close button, and a one-line text block. Its size is fixed to the content
// when it is created; layout() centres the close button and right-aligns the
// text next to it.
//
// PORT NOTES
//   * Java's constructor builds the children through Component's constructor.
//     C++ cannot dispatch to a virtual from a constructor, so the constructor
//     only stores the message; init() (or the create() factory) builds the
//     children and then applies the text and the size math.
//   * Java's anonymous IconButton becomes the nested CloseButton, whose
//     onClick() forwards to the Toast's onClose() and whose keyAction() is
//     GameAction.BACK.
//   * PixelScene.renderTextBlock() returns BitmapText in this tree, so the
//     RenderedTextBlock is constructed directly.
//
// NAME NOTE: Java has the field `text` AND the method `text(String)`; the
// field is `text_` here and the method keeps Java's name.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class Toast : public watabou::noosa::ui::Component {
public:
	// Java: public Toast( String text )
	explicit Toast(const std::string& text);

	// makeRef + init().
	static spd::Ref<Toast> create(const std::string& text);

	// Java: public void text( String txt )
	void text(const std::string& txt);

protected:
	// Java: private static final float MARGIN_HOR = 2; MARGIN_VER = 2;
	static constexpr float MARGIN_HOR = 2.0f;
	static constexpr float MARGIN_VER = 2.0f;

	// Java: protected NinePatch bg;
	spd::Ref<watabou::noosa::NinePatch> bg;
	// Java: protected IconButton close;
	spd::Ref<IconButton> close;
	// Java: protected RenderedTextBlock text; (renamed, see NAME NOTE)
	spd::Ref<RenderedTextBlock> text_;

	// Java: @Override protected void createChildren()
	void createChildren() override;
	// Java: @Override protected void layout()
	void layout() override;

	// Java: protected void onClose() {}
	virtual void onClose();

private:
	// Java's anonymous IconButton in createChildren().
	class CloseButton;

	// The message the constructor received; applied once children exist.
	std::string initialText_;
	bool toastInitialized_ = false;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
