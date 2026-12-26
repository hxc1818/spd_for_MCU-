// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndTextInput.
// See WndTextInput.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTextInput.h"

#include <cmath>
#include <functional>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/TextInput.h"
#include "game/com/watabou/utils/DeviceCompat.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

int wrapWidth(const watabou::noosa::BitmapText& text, int screenWidth) {
	const float sx = text.scale.x > 0.0f ? text.scale.x : 1.0f;
	return static_cast<int>(
	    std::lround(static_cast<float>(screenWidth) / sx));
}

// Java's anonymous TextInput inside the constructor. The callbacks are
// std::function members because a file-local class cannot reach WndTextInput's
// protected button fields.
class TextInputBox : public watabou::noosa::TextInput {
public:
	TextInputBox(const spd::Ref<watabou::noosa::NinePatch>& bg, bool multiline,
	             int size)
	    : TextInput(bg, multiline, size) {}

	std::function<void()> onEnter;
	std::function<void()> onChangedCallback;
	std::function<void()> onClipboardCallback;

	// Java: @Override public void enterPressed()
	void enterPressed() override {
		TextInput::enterPressed();
		if (onEnter) onEnter();
	}

	// Java: @Override public void onChanged()
	void onChanged() override {
		TextInput::onChanged();
		if (onChangedCallback) onChangedCallback();
	}

	// Java: @Override public void onClipBoardUpdate()
	void onClipBoardUpdate() override {
		TextInput::onClipBoardUpdate();
		if (onClipboardCallback) onClipboardCallback();
	}
};

// Java's anonymous RedButton for the copy/paste icons: both pointer hooks
// clear PointerEvent.clearKeyboardThisPress so tapping the button does not
// dismiss the text box's keyboard.
class TextInputButton : public ui::RedButton {
public:
	explicit TextInputButton(const std::string& label) : RedButton(label) {}

	std::function<void()> clickCallback;

protected:
	void onPointerDown() override {
		RedButton::onPointerDown();
		watabou::input::PointerEvent::clearKeyboardThisPress = false;
	}

	void onPointerUp() override {
		RedButton::onPointerUp();
		watabou::input::PointerEvent::clearKeyboardThisPress = false;
	}

	void onClick() override {
		if (clickCallback) clickCallback();
	}
};

}  // namespace

WndTextInput::WndTextInput(const std::string& title,
                           const std::string& body,
                           const std::string& initialValue, int maxLength,
                           bool multiLine, const std::string& posTxt,
                           const std::string& negTxt)
    : Window() {
	int width;
	if (scenes::PixelScene::landscape() && (multiLine || !body.empty())) {
		width = W_LAND_EXTRA;
	} else {
		width = WIDTH;
	}

	float pos = 2.0f;

	if (!title.empty()) {
		spd::Ref<watabou::noosa::BitmapText> txtTitle =
		    scenes::PixelScene::renderTextBlock(title, 9);
		txtTitle->maxWidth(wrapWidth(*txtTitle, width));
		txtTitle->hardlight(TITLE_COLOR);
		txtTitle->x =
		    (static_cast<float>(width) - txtTitle->widthScaled()) / 2.0f;
		txtTitle->y = 2.0f;
		add(txtTitle);

		pos = txtTitle->y + txtTitle->heightScaled() +
		      4.0f * static_cast<float>(MARGIN);
	}

	if (!body.empty()) {
		spd::Ref<watabou::noosa::BitmapText> txtBody =
		    scenes::PixelScene::renderTextBlock(body, 6);
		txtBody->maxWidth(wrapWidth(*txtBody, width));
		txtBody->x = 0.0f;
		txtBody->y = pos;
		add(txtBody);

		pos = txtBody->y + txtBody->heightScaled() +
		      2.0f * static_cast<float>(MARGIN);
	}

	// Java: int textSize = (int)PixelScene.uiCamera.zoom * (multiLine ? 6 : 9);
	const float zoom = scenes::PixelScene::uiCamera
	                       ? scenes::PixelScene::uiCamera->zoom
	                       : scenes::PixelScene::defaultZoom;
	const int textSize =
	    static_cast<int>(zoom) * (multiLine ? 6 : 9);

	spd::Ref<TextInputBox> box = spd::makeRef<TextInputBox>(
	    Chrome::get(Chrome::Type::TOAST_WHITE), multiLine, textSize);
	textBox = box;
	box->onEnter = [this]() {
		// Triggers the positive action on enter, only when single-line
		// (TextInput only fires enterPressed in that mode).
		onSelect(true, textBox->getText());
		hide();
	};
	box->onChangedCallback = [this]() {
		if (btnCopy != nullptr) btnCopy->enable(!textBox->getText().empty());
	};
	box->onClipboardCallback = [this]() {
		btnPaste->enable(!watabou::noosa::TextInput::clipboard().empty());
	};
	if (!initialValue.empty()) textBox->setText(initialValue);
	textBox->setMaxLength(maxLength);

	// Different height for single- or multi-line input.
	const float inputHeight = multiLine ? 64.0f : 16.0f;

	const float textBoxWidth =
	    static_cast<float>(width) - 3.0f * static_cast<float>(MARGIN) -
	    static_cast<float>(BUTTON_HEIGHT);

	add(textBox);
	textBox->setRect(static_cast<float>(MARGIN), pos, textBoxWidth,
	                 inputHeight);

	spd::Ref<TextInputButton> copy = spd::makeRef<TextInputButton>("");
	copy->init();
	copy->icon(ui::get(ui::Icons::COPY));
	copy->enable(!textBox->getText().empty());
	copy->clickCallback = [this]() { textBox->copyToClipboard(); };
	btnCopy = copy;
	add(btnCopy);

	spd::Ref<TextInputButton> paste = spd::makeRef<TextInputButton>("");
	paste->init();
	paste->icon(ui::get(ui::Icons::PASTE));
	paste->enable(!watabou::noosa::TextInput::clipboard().empty());
	paste->clickCallback = [this, pastePtr = paste.get()]() {
		if (!watabou::noosa::TextInput::clipboard().empty()) {
			textBox->pasteFromClipboard();
		} else {
			pastePtr->enable(false);
		}
	};
	btnPaste = paste;
	add(btnPaste);

	btnCopy->setRect(textBoxWidth + 2.0f * static_cast<float>(MARGIN), pos,
	                 static_cast<float>(BUTTON_HEIGHT),
	                 static_cast<float>(BUTTON_HEIGHT));
	btnPaste->setRect(textBoxWidth + 2.0f * static_cast<float>(MARGIN),
	                  btnCopy->bottom() + static_cast<float>(MARGIN),
	                  static_cast<float>(BUTTON_HEIGHT),
	                  static_cast<float>(BUTTON_HEIGHT));

	pos += inputHeight + static_cast<float>(MARGIN);

	spd::Ref<ui::RedButton> positiveBtn =
	    ui::RedButton::create(posTxt);
	positiveBtn->setOnClick([this]() {
		onSelect(true, textBox->getText());
		hide();
	});

	spd::Ref<ui::RedButton> negativeBtn;
	if (!negTxt.empty()) {
		negativeBtn = ui::RedButton::create(negTxt);
		negativeBtn->setOnClick([this]() {
			onSelect(false, textBox->getText());
			hide();
		});
	}

	const float btnWidth =
	    multiLine ? static_cast<float>(width) -
	                    2.0f * static_cast<float>(MARGIN)
	              : textBoxWidth;
	if (!negTxt.empty()) {
		positiveBtn->setRect(static_cast<float>(MARGIN), pos,
		                     (btnWidth - static_cast<float>(MARGIN)) / 2.0f,
		                     static_cast<float>(BUTTON_HEIGHT));
		add(positiveBtn);
		negativeBtn->setRect(positiveBtn->right() +
		                         static_cast<float>(MARGIN),
		                     pos,
		                     (btnWidth - static_cast<float>(MARGIN)) / 2.0f,
		                     static_cast<float>(BUTTON_HEIGHT));
		add(negativeBtn);
	} else {
		positiveBtn->setRect(static_cast<float>(MARGIN), pos, btnWidth,
		                     static_cast<float>(BUTTON_HEIGHT));
		add(positiveBtn);
	}

	pos += static_cast<float>(BUTTON_HEIGHT);

	// Resize first: the text box layout depends on the window camera.
	resize(width, static_cast<int>(pos));

	// Offset 50% up to give space for the soft keyboard.
	if (!watabou::utils::DeviceCompat::hasHardKeyboard()) {
		const float camZoom =
		    camera_ ? camera_->zoom : scenes::PixelScene::defaultZoom;
		offset(0, -static_cast<int>(
		              static_cast<float>(watabou::noosa::Game::height) /
		              (4.0f * (camZoom > 0.0f ? camZoom : 1.0f))));
		boundOffsetWithMargin(0);
	}

	textBox->setRect(static_cast<float>(MARGIN), textBox->top(),
	                 textBoxWidth, inputHeight);

	watabou::input::PointerEvent::clearKeyboardThisPress = false;
}

void WndTextInput::offset(int xOffset, int yOffset) {
	ui::Window::offset(xOffset, yOffset);
	if (textBox != nullptr) {
		textBox->setRect(textBox->left(), textBox->top(), textBox->width(),
		                 textBox->height());
	}
}

void WndTextInput::onSelect(bool positive, const std::string& text) {
	(void)positive;
	(void)text;
}

void WndTextInput::onBackPressed() {
	// Do nothing: prevents accidentally losing writing.
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
