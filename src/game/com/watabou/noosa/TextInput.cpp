// SPD C++17 port -- com.watabou.noosa.TextInput. See TextInput.h.
#include "game/com/watabou/noosa/TextInput.h"

#include <algorithm>

#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "hal/hal.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

namespace {
std::string g_clipboard;
}

TextInput::TextInput(const spd::Ref<NinePatch>& bg, bool multiline, int size)
    : bg_(bg), multiline_(multiline), size_(size) {
	// Java: this.bg = bg; add(bg); ... stage/keyboard setup ...
	// Group::add is safe here (no virtual dispatch).
	if (bg_) add(bg_);
}

void TextInput::enterPressed() {}
void TextInput::onChanged() {}
void TextInput::onClipBoardUpdate() {}

std::string& TextInput::clipboard() {
	return g_clipboard;
}

int TextInput::selectionStart() const {
	return std::min(cursor_, selectionAnchor_);
}

int TextInput::selectionEnd() const {
	return std::max(cursor_, selectionAnchor_);
}

bool TextInput::hasSelection() const {
	return selectionStart() != selectionEnd();
}

std::string TextInput::selectedText() const {
	return text_.substr(static_cast<size_t>(selectionStart()),
	                    static_cast<size_t>(selectionEnd() - selectionStart()));
}

void TextInput::deleteSelection() {
	const int start = selectionStart();
	const int end = selectionEnd();
	if (start == end) return;
	text_.erase(static_cast<size_t>(start), static_cast<size_t>(end - start));
	cursor_ = start;
	selectionAnchor_ = start;
}

void TextInput::clampCursor() {
	cursor_ = std::max(0, std::min(cursor_, static_cast<int>(text_.size())));
	selectionAnchor_ =
	    std::max(0, std::min(selectionAnchor_, static_cast<int>(text_.size())));
}

void TextInput::setText(const std::string& text) {
	// Java: textField.setText(text); textField.setCursorPosition(length);
	text_ = text;
	cursor_ = static_cast<int>(text_.size());
	selectionAnchor_ = cursor_;
	// Programmatic change events are enabled in Java, so the listener runs.
	onChanged();
}

void TextInput::setMaxLength(int maxLength) {
	maxLength_ = maxLength;
}

std::string TextInput::getText() const {
	return text_;
}

bool TextInput::handleAction(int action) {
	// The HAL's semantic actions are the only keyboard input the port has.
	// Mapping mirrors libGDX's TextField listener: ENTER commits (or inserts a
	// line break in a text area), BACKSPACE edits, TAB-like CYCLE selects all.
	switch (action) {
	case HAL_ACT_CONFIRM:
		if (multiline_) {
			insertText("\n");
		} else {
			enterPressed();
		}
		return true;
	case HAL_ACT_BACK:
		backspace();
		return true;
	case HAL_ACT_CYCLE:
		selectAll();
		return true;
	default:
		return false;
	}
}

void TextInput::insertText(const std::string& text) {
	if (text.empty()) return;

	// Java: a single-line TextField's TextFieldListener intercepts \r/\n.
	if (!multiline_ && (text.find('\r') != std::string::npos ||
	                    text.find('\n') != std::string::npos)) {
		enterPressed();
		return;
	}

	deleteSelection();

	std::string insert = text;
	if (maxLength_ > 0) {
		const int room = maxLength_ - static_cast<int>(text_.size());
		if (room <= 0) return;
		if (static_cast<int>(insert.size()) > room) {
			insert.resize(static_cast<size_t>(room));
		}
	}

	text_.insert(static_cast<size_t>(cursor_), insert);
	cursor_ += static_cast<int>(insert.size());
	selectionAnchor_ = cursor_;
	onChanged();
}

void TextInput::backspace() {
	if (hasSelection()) {
		deleteSelection();
	} else if (cursor_ > 0) {
		text_.erase(static_cast<size_t>(cursor_ - 1), 1);
		--cursor_;
		selectionAnchor_ = cursor_;
	} else {
		return;
	}
	onChanged();
}

void TextInput::deleteForward() {
	if (hasSelection()) {
		deleteSelection();
	} else if (cursor_ < static_cast<int>(text_.size())) {
		text_.erase(static_cast<size_t>(cursor_), 1);
		selectionAnchor_ = cursor_;
	} else {
		return;
	}
	onChanged();
}

void TextInput::moveCursor(int delta) {
	// Shift-selection is not modelled (no key state here): moving the cursor
	// collapses the selection, like a plain arrow key in libGDX.
	cursor_ += delta;
	clampCursor();
	selectionAnchor_ = cursor_;
}

void TextInput::selectAll() {
	selectionAnchor_ = 0;
	cursor_ = static_cast<int>(text_.size());
}

void TextInput::setCursorPosition(int position) {
	cursor_ = position;
	clampCursor();
	selectionAnchor_ = cursor_;
}

void TextInput::copyToClipboard() {
	// Java: if (selection.isEmpty()) textField.selectAll();
	//       textField.copy();
	if (!hasSelection()) selectAll();
	g_clipboard = selectedText();
	onClipBoardUpdate();
}

void TextInput::pasteFromClipboard() {
	// Java:
	//   String contents = Gdx.app.getClipboard().getContents();
	//   if (contents == null) return;
	const std::string contents = g_clipboard;

	//   if (!selection.isEmpty()) { textField.cut(); clipboard.set(contents); }
	if (hasSelection()) {
		deleteSelection();
		g_clipboard = contents;
	}

	//   String existing = textField.getText();
	//   int cursorIdx = textField.getCursorPosition();
	//   textField.setText(prefix + contents + suffix);
	//   textField.setCursorPosition(cursorIdx + contents.length());
	const std::string existing = text_;
	const int cursorIdx = cursor_;
	text_ = existing.substr(0, static_cast<size_t>(cursorIdx)) + contents +
	        existing.substr(static_cast<size_t>(cursorIdx));
	cursor_ = cursorIdx + static_cast<int>(contents.size());
	clampCursor();
	selectionAnchor_ = cursor_;
	onChanged();
}

void TextInput::layout() {
	// Java: super.layout(); then the background covers the component and the
	// container is inset by the patch margins.
	float contX = x_;
	float contY = y_;
	float contW = width_;
	float contH = height_;

	if (bg_) {
		bg_->x = x_;
		bg_->y = y_;
		bg_->size(width_, height_);

		contX += static_cast<float>(bg_->marginLeft());
		contY += static_cast<float>(bg_->marginTop());
		contW -= static_cast<float>(bg_->marginHor());
		contH -= static_cast<float>(bg_->marginVer());
	}

	// Java: float zoom = Camera.main.zoom; Camera c = camera();
	//       if (c != null) { zoom = c.zoom; Point p = c.cameraToScreen(contX, contY);
	//                        contX = p.x/zoom; contY = p.y/zoom; }
	float zoom = 1.0f;
	if (Camera::main) zoom = Camera::main->zoom;

	Camera* cam = camera();
	if (cam != nullptr) {
		zoom = cam->zoom;
		const utils::Point p = cam->cameraToScreen(contX, contY);
		contX = static_cast<float>(p.x) / zoom;
		contY = static_cast<float>(p.y) / zoom;
	}

	// Java: container.setPosition(contX*zoom, Game.height-(contY*zoom));
	//       container.size(contW*zoom, contH*zoom);
	containerX_ = contX * zoom;
	containerY_ = static_cast<float>(Game::height) - contY * zoom;
	containerWidth_ = contW * zoom;
	containerHeight_ = contH * zoom;
}

void TextInput::update() {
	// Java: super.update(); stage.act(Game.elapsed);
	// No scene2d stage in the port.
	ui::Component::update();
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
