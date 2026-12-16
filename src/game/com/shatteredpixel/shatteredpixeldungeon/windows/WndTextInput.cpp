// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndTextInput.
// See WndTextInput.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTextInput.h"

#include <cmath>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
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
	// then textBox = new TextInput(...). TextInput is not ported:
	//   textBox = ...; textBox.setText(initialValue);
	//   textBox.setMaxLength(maxLength);
	(void)initialValue;
	(void)maxLength;
	(void)posTxt;

	// Different height for single- or multi-line input.
	const float inputHeight = multiLine ? 64.0f : 16.0f;

	const float textBoxWidth =
	    static_cast<float>(width) - 3.0f * static_cast<float>(MARGIN) -
	    static_cast<float>(BUTTON_HEIGHT);

	// TODO: add(textBox); textBox.setRect(MARGIN, pos, textBoxWidth,
	// inputHeight); -- needs com.watabou.noosa.TextInput.

	btnCopy = ui::RedButton::create("");
	btnCopy->icon(ui::get(ui::Icons::COPY));
	// TODO: btnCopy->enable(!textBox->getText().empty());
	btnCopy->enable(false);
	btnCopy->setOnClick([]() {
		// TODO: textBox->copyToClipboard(); -- TextInput not ported.
	});
	add(btnCopy);

	btnPaste = ui::RedButton::create("");
	btnPaste->icon(ui::get(ui::Icons::PASTE));
	// TODO: btnPaste->enable(clipboard has contents) -- Gdx clipboard and
	// TextInput are not ported.
	btnPaste->enable(false);
	btnPaste->setOnClick([]() {
		// TODO: textBox->pasteFromClipboard(); -- TextInput not ported.
	});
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
		// TODO: pass textBox->getText(); TextInput is not ported.
		onSelect(true, std::string());
		hide();
	});

	spd::Ref<ui::RedButton> negativeBtn;
	if (!negTxt.empty()) {
		negativeBtn = ui::RedButton::create(negTxt);
		negativeBtn->setOnClick([this]() {
			// TODO: pass textBox->getText(); TextInput is not ported.
			onSelect(false, std::string());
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
		const float zoom =
		    camera_ ? camera_->zoom : scenes::PixelScene::defaultZoom;
		offset(0, -static_cast<int>(
		              static_cast<float>(watabou::noosa::Game::height) /
		              (4.0f * (zoom > 0.0f ? zoom : 1.0f))));
		boundOffsetWithMargin(0);
	}

	// TODO: textBox.setRect(MARGIN, textBox.top(), textBoxWidth, inputHeight);

	watabou::input::PointerEvent::clearKeyboardThisPress = false;
}

void WndTextInput::offset(int xOffset, int yOffset) {
	ui::Window::offset(xOffset, yOffset);
	// TODO: if (textBox != null) textBox.setRect(textBox.left(), textBox.top(),
	// textBox.width(), textBox.height()); -- TextInput is not ported.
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
