// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.
// RenderedTextBlock. See RenderedTextBlock.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::RenderedText;

// Java: Messages.lang() == Languages.CHI_SMPL / CHI_TRAD / JAPANESE.
// The port keeps the language code, not the enum (see Messages.h).
bool isCJKLanguage() {
	const std::string code = messages::Messages::languageCode().str();
	return code == "zh" || code == "zh-hant" || code == "ja";
}

}  // namespace

// Java: private static final RenderedText SPACE = new RenderedText();
const spd::Ref<RenderedText>& RenderedTextBlock::space() {
	static const spd::Ref<RenderedText> value = spd::makeRef<RenderedText>();
	return value;
}

// Java: private static final RenderedText NEWLINE = new RenderedText();
const spd::Ref<RenderedText>& RenderedTextBlock::newline() {
	static const spd::Ref<RenderedText> value = spd::makeRef<RenderedText>();
	return value;
}

// Java: public RenderedTextBlock( int size ) { this.size = size; }
RenderedTextBlock::RenderedTextBlock(int size)
    : size_(size), hightlightColor_(Window::TITLE_COLOR) {}

// Java: public RenderedTextBlock( String text, int size )
RenderedTextBlock::RenderedTextBlock(const std::string& text, int size)
    : RenderedTextBlock(size) {
	this->text(text);
}

// Java: public void text( String text ) (:72-91)
void RenderedTextBlock::text(const std::string& value) {
	text_ = value;

	// ArabicUtils::containsARChars() is ported, but this call site does not
	// use it yet: RTL is never flagged here.
	rightToLeft = false;

	if (!value.empty()) {
		tokens_ = splitForTextBlock(value, multiline || rightToLeft);
		hasTokens_ = true;
		build();
	}
}

// Java: public void text( String text, int maxWidth ) (:105-109)
void RenderedTextBlock::text(const std::string& value, int maxWidth) {
	maxWidth_ = maxWidth;
	multiline = true;
	text(value);
}

// Java: public void tokens( String... words ) (:94-103)
void RenderedTextBlock::tokens(const std::vector<std::string>& wordsArg) {
	std::string fullText;
	for (const std::string& word : wordsArg) {
		fullText += word;
	}
	text_ = fullText;

	tokens_ = wordsArg;
	hasTokens_ = true;
	build();
}

// Java: public void maxWidth( int maxWidth ) (:115-121)
void RenderedTextBlock::maxWidth(int value) {
	if (maxWidth_ != value) {
		maxWidth_ = value;
		multiline = true;
		text(text_);
	}
}

// Java: public synchronized void zoom( float zoom ) (:159-165)
void RenderedTextBlock::zoom(float value) {
	zoom_ = value;
	for (const spd::Ref<RenderedText>& word : words) {
		if (word) word->scale.set(value);
	}
	layout();
}

// Java: public synchronized void hardlight( int color ) (:167-172)
void RenderedTextBlock::hardlight(int color) {
	color_ = color;
	for (const spd::Ref<RenderedText>& word : words) {
		if (word) word->hardlight(color);
	}
}

// Java: public synchronized void resetColor() (:174-179)
void RenderedTextBlock::resetColor() {
	color_ = -1;
	for (const spd::Ref<RenderedText>& word : words) {
		if (word) word->resetColor();
	}
}

// Java: public synchronized void alpha( float value ) (:181-185)
void RenderedTextBlock::alpha(float value) {
	for (const spd::Ref<RenderedText>& word : words) {
		if (word) word->alpha(value);
	}
}

// Java: public synchronized void setHightlighting( boolean enabled ) (:187-189)
void RenderedTextBlock::setHightlighting(bool enabled) {
	setHightlighting(enabled, Window::TITLE_COLOR);
}

// Java: public synchronized void setHightlighting( boolean, int ) (:191-197)
void RenderedTextBlock::setHightlighting(bool enabled, int color) {
	if (enabled != highlightingEnabled_ || color != hightlightColor_) {
		hightlightColor_ = color;
		highlightingEnabled_ = enabled;
		build();
	}
}

// Java: public synchronized void invert() (:199-212)
void RenderedTextBlock::invert() {
	for (const spd::Ref<RenderedText>& word : words) {
		if (word) {
			word->ra = 0.77f;
			word->ga = 0.73f;
			word->ba = 0.62f;
			word->rm = -0.77f;
			word->gm = -0.73f;
			word->bm = -0.62f;
		}
	}
}

// Java: public synchronized void align( int align ) (:214-217)
void RenderedTextBlock::align(int value) {
	alignment_ = value;
	layout();
}

// Java: private synchronized void build() (:127-157)
void RenderedTextBlock::build() {
	if (!hasTokens_) return;

	clear();
	words.clear();
	bool highlighting = false;
	for (const std::string& str : tokens_) {
		// '_' or '**' toggles highlighting; the symbol is not rendered.
		if ((str == "_" || str == "**") && highlightingEnabled_) {
			highlighting = !highlighting;
		} else if (str == "\n") {
			words.push_back(newline());
		} else if (str == " ") {
			words.push_back(space());
		} else {
			spd::Ref<RenderedText> word =
			    spd::makeRef<RenderedText>(str, size_, false);

			if (highlighting) {
				word->hardlight(hightlightColor_);
			} else if (color_ != -1) {
				word->hardlight(color_);
			}
			word->scale.set(zoom_);

			words.push_back(word);
			add(word);

			if (height_ < word->heightScaled()) height_ = word->heightScaled();
		}
	}
	layout();
}

// Java: @Override protected synchronized void layout() (:219-309)
void RenderedTextBlock::layout() {
	watabou::noosa::ui::Component::layout();

	float x = this->x_;
	float y = this->y_;
	float height = 0;
	nLines = 1;

	std::vector<std::vector<spd::Ref<RenderedText>>> lines;
	lines.emplace_back();

	width_ = 0;
	for (std::size_t i = 0; i < words.size(); i++) {
		const spd::Ref<RenderedText>& word = words[i];
		if (word == space()) {
			x += 1.667f;
		} else if (word == newline()) {
			// newline
			y += height + 2.0f;
			x = this->x_;
			nLines++;
			lines.emplace_back();
		} else {
			if (word->heightScaled() > height) height = word->heightScaled();

			float fullWidth = word->widthScaled();
			std::size_t j = i + 1;

			// Group words that are split only by highlighting, so a wrapped
			// line never separates them. CJK text renders every character
			// separately and has no such grouping.
			while (!isCJKLanguage() && j < words.size() &&
			       words[j] != space() && words[j] != newline()) {
				fullWidth += words[j]->widthScaled() - 0.667f;
				j++;
			}

			if ((x - this->x_) + fullWidth - 0.001f >
			        static_cast<float>(maxWidth_) &&
			    !lines.back().empty()) {
				y += height + 2.0f;
				x = this->x_;
				nLines++;
				lines.emplace_back();
			}

			word->x = x;
			word->y = y;
			scenes::PixelScene::align(word.get());
			x += word->widthScaled();
			lines.back().push_back(word);

			if ((x - this->x_) > width_) width_ = (x - this->x_);

			// Spacing does not factor in halfwidth/fullwidth characters.
			x -= 0.667f;
		}
	}
	height_ = (y - this->y_) + height;

	if (alignment_ != LEFT_ALIGN) {
		for (const std::vector<spd::Ref<RenderedText>>& line : lines) {
			if (line.empty()) continue;
			const spd::Ref<RenderedText>& last = line.back();
			const float lineWidth = last->widthScaled() + last->x - this->x_;
			if (alignment_ == CENTER_ALIGN) {
				for (const spd::Ref<RenderedText>& text : line) {
					text->x += (width_ - lineWidth) / 2.0f;
					scenes::PixelScene::align(text.get());
				}
			} else if (alignment_ == RIGHT_ALIGN) {
				for (const spd::Ref<RenderedText>& text : line) {
					text->x += width_ - lineWidth;
					scenes::PixelScene::align(text.get());
				}
			}
		}
	}

	if (rightToLeft) {
		for (const std::vector<spd::Ref<RenderedText>>& line : lines) {
			for (const spd::Ref<RenderedText>& text : line) {
				const float ofs = text->x - this->x_;
				text->x = this->x_ + width_ - ofs - text->widthScaled();
				scenes::PixelScene::align(text.get());
			}
		}
	}
}

// Port-only: the desktop platform's splitforTextBlock() regex,
//   (?<=\n)|(?=\n)|(?<=_)|(?=_)|(?<=\*\*)|(?=\*\*)|(?<=\\))|(?=\\)
//   |(?<=\()|(?=\()          [+ (?<= )|(?= ) when multiline]
// reproduced with plain look-around logic (no regex library).
std::vector<std::string> RenderedTextBlock::splitForTextBlock(
    const std::string& value, bool multiline) const {
	std::vector<std::string> out;

	std::size_t start = 0;
	for (std::size_t i = 1; i < value.size(); i++) {
		const char prev = value[i - 1];
		const char cur = value[i];

		bool boundary = false;
		// (?<=\n) | (?=\n)
		if (prev == '\n' || cur == '\n') boundary = true;
		// (?<=_) | (?=_)
		if (prev == '_' || cur == '_') boundary = true;
		// (?<=\*\*) | (?=\*\*)
		if ((i >= 2 && value[i - 2] == '*' && prev == '*') ||
		    (i + 1 < value.size() && cur == '*' && value[i + 1] == '*')) {
			boundary = true;
		}
		// (?<=\\) | (?=\\)
		if (prev == '\\' || cur == '\\') boundary = true;
		// (?<=\() | (?=\()
		if (prev == '(' || cur == '(') boundary = true;
		// multiline adds (?<= ) | (?= )
		if (multiline && (prev == ' ' || cur == ' ')) boundary = true;

		if (boundary) {
			out.push_back(value.substr(start, i - start));
			start = i;
		}
	}
	out.push_back(value.substr(start));
	return out;
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
