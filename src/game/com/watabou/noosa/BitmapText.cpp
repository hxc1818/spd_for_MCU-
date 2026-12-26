// SPD C++17 port -- bitmap text Visual.
// See BitmapText.h.
#include "game/com/watabou/noosa/BitmapText.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>

#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Renderer.h"
#include "game/com/watabou/utils/BitmapCache.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

namespace {

constexpr int kFirstChar = 0x20;
constexpr int kLastChar = 0x7E;
constexpr int kGlyphCount = kLastChar - kFirstChar + 1;
constexpr int kGlyphWidth = 5;
constexpr int kGlyphHeight = 7;
constexpr int kAdvance = 6;
constexpr int kLinePitch = 8;

// Java LATIN_FULL covers 0x20..0x7F (96 characters, DEL included).
constexpr int kLatinCount = 0x7F - 0x20 + 1;
constexpr int kLatinFirst = 0x20;

// Same asset as Assets.Fonts.PIXELFONT in the game layer; noosa cannot include
// that header (it lives on the game package, which depends on noosa).
constexpr const char* kFontAsset = "fonts/pixel_font.png";

// 5x7 glyphs for printable ASCII 0x20..0x7E, one entry per character in code
// point order. Each row is a 5-bit mask: bit 4 is the leftmost column, bit 0 the
// rightmost, so a row reads like the picture it draws:
//
//     0b01110  ->  .###.
//
// The table is deliberately literal data: no image file, no font decoder, no
// platform dependency, so the same glyphs appear on every host and on the MCU.
const uint8_t kFont[][kGlyphHeight] = {
	// 0x20 ' '
	{0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000},
	// 0x21 '!'
	{0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00000, 0b00100},
	// 0x22 '"'
	{0b01010, 0b01010, 0b01010, 0b00000, 0b00000, 0b00000, 0b00000},
	// 0x23 '#'
	{0b01010, 0b01010, 0b11111, 0b01010, 0b11111, 0b01010, 0b01010},
	// 0x24 '$'
	{0b00100, 0b01111, 0b10010, 0b01110, 0b00101, 0b11110, 0b00100},
	// 0x25 '%'
	{0b11001, 0b11001, 0b00010, 0b00100, 0b01000, 0b10011, 0b10011},
	// 0x26 '&'
	{0b01100, 0b10010, 0b10010, 0b01100, 0b10101, 0b10010, 0b01101},
	// 0x27 '\''
	{0b00100, 0b00100, 0b00100, 0b00000, 0b00000, 0b00000, 0b00000},
	// 0x28 '('
	{0b00010, 0b00100, 0b01000, 0b01000, 0b01000, 0b00100, 0b00010},
	// 0x29 ')'
	{0b01000, 0b00100, 0b00010, 0b00010, 0b00010, 0b00100, 0b01000},
	// 0x2A '*'
	{0b00000, 0b00100, 0b10101, 0b01110, 0b10101, 0b00100, 0b00000},
	// 0x2B '+'
	{0b00000, 0b00100, 0b00100, 0b11111, 0b00100, 0b00100, 0b00000},
	// 0x2C ','
	{0b00000, 0b00000, 0b00000, 0b00000, 0b00100, 0b00100, 0b01000},
	// 0x2D '-'
	{0b00000, 0b00000, 0b00000, 0b11111, 0b00000, 0b00000, 0b00000},
	// 0x2E '.'
	{0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00100},
	// 0x2F '/'
	{0b00001, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b10000},
	// 0x30 '0'
	{0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110},
	// 0x31 '1'
	{0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110},
	// 0x32 '2'
	{0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111},
	// 0x33 '3'
	{0b11111, 0b00010, 0b00100, 0b00010, 0b00001, 0b10001, 0b01110},
	// 0x34 '4'
	{0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010},
	// 0x35 '5'
	{0b11111, 0b10000, 0b11110, 0b00001, 0b00001, 0b10001, 0b01110},
	// 0x36 '6'
	{0b00110, 0b01000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110},
	// 0x37 '7'
	{0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000},
	// 0x38 '8'
	{0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110},
	// 0x39 '9'
	{0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00010, 0b01100},
	// 0x3A ':'
	{0b00000, 0b00100, 0b00100, 0b00000, 0b00100, 0b00100, 0b00000},
	// 0x3B ';'
	{0b00000, 0b00100, 0b00100, 0b00000, 0b00100, 0b00100, 0b01000},
	// 0x3C '<'
	{0b00010, 0b00100, 0b01000, 0b10000, 0b01000, 0b00100, 0b00010},
	// 0x3D '='
	{0b00000, 0b00000, 0b11111, 0b00000, 0b11111, 0b00000, 0b00000},
	// 0x3E '>'
	{0b01000, 0b00100, 0b00010, 0b00001, 0b00010, 0b00100, 0b01000},
	// 0x3F '?'
	{0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b00000, 0b00100},
	// 0x40 '@'
	{0b01110, 0b10001, 0b10111, 0b10101, 0b10111, 0b10000, 0b01110},
	// 0x41 'A'
	{0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001},
	// 0x42 'B'
	{0b11110, 0b10001, 0b10001, 0b11110, 0b10001, 0b10001, 0b11110},
	// 0x43 'C'
	{0b01110, 0b10001, 0b10000, 0b10000, 0b10000, 0b10001, 0b01110},
	// 0x44 'D'
	{0b11110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b11110},
	// 0x45 'E'
	{0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111},
	// 0x46 'F'
	{0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b10000},
	// 0x47 'G'
	{0b01110, 0b10001, 0b10000, 0b10111, 0b10001, 0b10001, 0b01111},
	// 0x48 'H'
	{0b10001, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001},
	// 0x49 'I'
	{0b01110, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110},
	// 0x4A 'J'
	{0b00111, 0b00010, 0b00010, 0b00010, 0b00010, 0b10010, 0b01100},
	// 0x4B 'K'
	{0b10001, 0b10010, 0b10100, 0b11000, 0b10100, 0b10010, 0b10001},
	// 0x4C 'L'
	{0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111},
	// 0x4D 'M'
	{0b10001, 0b11011, 0b10101, 0b10101, 0b10001, 0b10001, 0b10001},
	// 0x4E 'N'
	{0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001, 0b10001},
	// 0x4F 'O'
	{0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110},
	// 0x50 'P'
	{0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000},
	// 0x51 'Q'
	{0b01110, 0b10001, 0b10001, 0b10001, 0b10101, 0b10010, 0b01101},
	// 0x52 'R'
	{0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001},
	// 0x53 'S'
	{0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110},
	// 0x54 'T'
	{0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100},
	// 0x55 'U'
	{0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110},
	// 0x56 'V'
	{0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01010, 0b00100},
	// 0x57 'W'
	{0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b11011, 0b10001},
	// 0x58 'X'
	{0b10001, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b10001},
	// 0x59 'Y'
	{0b10001, 0b10001, 0b01010, 0b00100, 0b00100, 0b00100, 0b00100},
	// 0x5A 'Z'
	{0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b11111},
	// 0x5B '['
	{0b01110, 0b01000, 0b01000, 0b01000, 0b01000, 0b01000, 0b01110},
	// 0x5C '\\'
	{0b10000, 0b10000, 0b01000, 0b00100, 0b00010, 0b00001, 0b00001},
	// 0x5D ']'
	{0b01110, 0b00010, 0b00010, 0b00010, 0b00010, 0b00010, 0b01110},
	// 0x5E '^'
	{0b00100, 0b01010, 0b10001, 0b00000, 0b00000, 0b00000, 0b00000},
	// 0x5F '_'
	{0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111},
	// 0x60 '`'
	{0b01000, 0b00100, 0b00010, 0b00000, 0b00000, 0b00000, 0b00000},
	// 0x61 'a'
	{0b00000, 0b00000, 0b01110, 0b00001, 0b01111, 0b10001, 0b01111},
	// 0x62 'b'
	{0b10000, 0b10000, 0b11110, 0b10001, 0b10001, 0b10001, 0b11110},
	// 0x63 'c'
	{0b00000, 0b00000, 0b01110, 0b10000, 0b10000, 0b10000, 0b01110},
	// 0x64 'd'
	{0b00001, 0b00001, 0b01111, 0b10001, 0b10001, 0b10001, 0b01111},
	// 0x65 'e'
	{0b00000, 0b00000, 0b01110, 0b10001, 0b11111, 0b10000, 0b01110},
	// 0x66 'f'
	{0b00110, 0b01000, 0b01000, 0b11110, 0b01000, 0b01000, 0b01000},
	// 0x67 'g'
	{0b00000, 0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b01110},
	// 0x68 'h'
	{0b10000, 0b10000, 0b11110, 0b10001, 0b10001, 0b10001, 0b10001},
	// 0x69 'i'
	{0b00100, 0b00000, 0b01100, 0b00100, 0b00100, 0b00100, 0b01110},
	// 0x6A 'j'
	{0b00010, 0b00000, 0b00110, 0b00010, 0b00010, 0b10010, 0b01100},
	// 0x6B 'k'
	{0b10000, 0b10000, 0b10010, 0b10100, 0b11000, 0b10100, 0b10010},
	// 0x6C 'l'
	{0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110},
	// 0x6D 'm'
	{0b00000, 0b00000, 0b11010, 0b10101, 0b10101, 0b10101, 0b10101},
	// 0x6E 'n'
	{0b00000, 0b00000, 0b11110, 0b10001, 0b10001, 0b10001, 0b10001},
	// 0x6F 'o'
	{0b00000, 0b00000, 0b01110, 0b10001, 0b10001, 0b10001, 0b01110},
	// 0x70 'p'
	{0b00000, 0b00000, 0b11110, 0b10001, 0b10001, 0b11110, 0b10000},
	// 0x71 'q'
	{0b00000, 0b00000, 0b01111, 0b10001, 0b10001, 0b01111, 0b00001},
	// 0x72 'r'
	{0b00000, 0b00000, 0b10110, 0b11000, 0b10000, 0b10000, 0b10000},
	// 0x73 's'
	{0b00000, 0b00000, 0b01111, 0b10000, 0b01110, 0b00001, 0b11110},
	// 0x74 't'
	{0b01000, 0b01000, 0b11110, 0b01000, 0b01000, 0b01000, 0b00110},
	// 0x75 'u'
	{0b00000, 0b00000, 0b10001, 0b10001, 0b10001, 0b10001, 0b01111},
	// 0x76 'v'
	{0b00000, 0b00000, 0b10001, 0b10001, 0b10001, 0b01010, 0b00100},
	// 0x77 'w'
	{0b00000, 0b00000, 0b10001, 0b10001, 0b10101, 0b10101, 0b01010},
	// 0x78 'x'
	{0b00000, 0b00000, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001},
	// 0x79 'y'
	{0b00000, 0b00000, 0b10001, 0b10001, 0b01111, 0b00001, 0b01110},
	// 0x7A 'z'
	{0b00000, 0b00000, 0b11111, 0b00010, 0b00100, 0b01000, 0b11111},
	// 0x7B '{'
	{0b00010, 0b00100, 0b00100, 0b01000, 0b00100, 0b00100, 0b00010},
	// 0x7C '|'
	{0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100},
	// 0x7D '}'
	{0b01000, 0b00100, 0b00100, 0b00010, 0b00100, 0b00100, 0b01000},
	// 0x7E '~'
	{0b00000, 0b00000, 0b01101, 0b10110, 0b00000, 0b00000, 0b00000},
};

// The unsized first dimension is inferred from the initialisers, so a missing
// or duplicated glyph entry is a compile error instead of silently renumbering
// every character after it.
static_assert(static_cast<int>(sizeof(kFont) / sizeof(kFont[0])) ==
                  kGlyphCount,
              "font table must cover printable ASCII 0x20..0x7E exactly");

const uint8_t* glyphFor(char ch) {
	const unsigned char uc = static_cast<unsigned char>(ch);
	int index = static_cast<int>(uc) - kFirstChar;
	if (index < 0 || index >= kGlyphCount) {
		index = '?' - kFirstChar;
	}
	return kFont[index];
}

// Does column x of the sheet contain any non-transparent texel? Java's
// colorNotMatch( pixmap, x, y, 0 ) treats alpha 0 as background.
bool columnHasInk(const Bitmap& sheet, int x) {
	const int h = sheet.height();
	for (int y = 0; y < h; ++y) {
		if ((sheet.get(x, y) >> 24) != 0) return true;
	}
	return false;
}

// LATIN_FULL index of a character; anything outside the sheet falls back to
// '?' exactly like Java Font.get().
int glyphIndex(char ch) {
	int index = static_cast<int>(static_cast<unsigned char>(ch)) - kLatinFirst;
	if (index < 0 || index >= kLatinCount) index = '?' - kLatinFirst;
	return index;
}

// The pixel-font sheet, loaded once through BitmapCache. Until the game boot
// installs the HAL loader there is no asset source, so this is null and the
// 5x7 table is used. A failed load with a loader installed is remembered:
// the staging tree does not appear mid-run, and retrying per glyph would hit
// the filesystem for every character of every label.
std::shared_ptr<Bitmap> fontSheet() {
	static std::shared_ptr<Bitmap> sheet;
	static bool failed = false;
	if (!sheet && !failed && utils::BitmapCache::hasLoader()) {
		sheet = utils::BitmapCache::get(kFontAsset);
		if (!sheet) failed = true;
	}
	return sheet;
}

// Glyph runs of the active sheet, or fixed 5 px cells for the fallback font.
const std::vector<BitmapText::GlyphRect>& glyphTable() {
	static std::vector<BitmapText::GlyphRect> glyphs;
	static const Bitmap* source = nullptr;
	const std::shared_ptr<Bitmap> sheet = fontSheet();
	if (sheet.get() != source) {
		source = sheet.get();
		if (sheet) {
			BitmapText::splitGlyphSheet(*sheet, glyphs);
		} else {
			glyphs.assign(kLatinCount,
			              BitmapText::GlyphRect{0, kGlyphWidth});
		}
	}
	return glyphs;
}

}  // namespace

BitmapText::BitmapText(const std::string& str) : Visual(0, 0, 0, 0) {
	text_ = str;
	measure();
}

// Java: BitmapText.Font.LATIN_FULL.
const char* BitmapText::LATIN_FULL() {
	static constexpr const char kLatin[] =
	    " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`"
	    "abcdefghijklmnopqrstuvwxyz{|}~\x7F";
	static_assert(sizeof(kLatin) - 1 == kLatinCount,
	              "LATIN_FULL must be 0x20..0x7F (96 characters)");
	static_assert(kLatin[0] == ' ' && kLatin[kLatinCount - 1] == '\x7F',
	              "LATIN_FULL starts at space and ends at DEL");
	return kLatin;
}

// Java: Font.splitBy( bitmap, height, color, chars ) for a single-row sheet.
void BitmapText::splitGlyphSheet(const Bitmap& sheet,
                                std::vector<GlyphRect>& out) {
	const int w = sheet.width();
	out.assign(kLatinCount, GlyphRect{w, w});
	if (w <= 0 || sheet.height() <= 0) return;

	int separator = 0;
	while (separator < w && !columnHasInk(sheet, separator)) ++separator;
	// Java: add( ' ', rect( 0, 0, pos / width, ... ) ) -- space is the
	// leading transparent run.
	out[0] = GlyphRect{0, separator};

	for (int i = 1; i < kLatinCount; ++i) {
		while (separator < w && !columnHasInk(sheet, separator)) ++separator;
		const int start = separator;
		while (separator < w && columnHasInk(sheet, separator)) ++separator;
		out[static_cast<std::size_t>(i)] = GlyphRect{start, separator};
		if (separator < w) ++separator;  // Java skips one separator column.
	}
}

bool BitmapText::pixelFontLoaded() {
	return fontSheet() != nullptr;
}

int BitmapText::glyphWidth(char ch) {
	if (!pixelFontLoaded()) return kGlyphWidth;
	return glyphTable()[static_cast<std::size_t>(glyphIndex(ch))].width();
}

int BitmapText::advance(char ch) {
	return glyphWidth(ch) + tracking();
}

int BitmapText::tracking() {
	// Java PixelScene: pixelFont.tracking = -1. The fallback table keeps the
	// original port metrics: 5 px glyph + 1 px gap.
	return pixelFontLoaded() ? -1 : (kAdvance - kGlyphWidth);
}

int BitmapText::glyphHeight() {
	const std::shared_ptr<Bitmap> sheet = fontSheet();
	return sheet ? sheet->height() : kGlyphHeight;
}

int BitmapText::linePitch() {
	// Loaded pixel_font.png fills all 8 rows of its cell, so add a 1 px
	// transparent row between lines to prevent bilinear downscale bleed.
	return pixelFontLoaded() ? (glyphHeight() + 1) : kLinePitch;
}

int BitmapText::textWidth(const std::string& line) {
	if (line.empty()) return 0;
	int width = 0;
	for (char ch : line) width += advance(ch);
	return width - tracking();
}

void BitmapText::text(const std::string& str) {
	if (text_ == str) return;
	text_ = str;
	layoutDirty_ = true;
	measure();
}

void BitmapText::maxWidth(int maxW) {
	if (maxWidth_ == maxW) return;
	maxWidth_ = maxW;
	layoutDirty_ = true;
	measure();
}

void BitmapText::setPixelSize(int pxSize) {
	const float s = static_cast<float>(pxSize > 1 ? pxSize : 1) /
	                static_cast<float>(glyphHeight());
	scale.x = s;
	scale.y = s;
}

void BitmapText::setHighlighting(bool enabled, uint32_t color) {
	if (highlighting_ == enabled && highlightColor_ == color) return;
	highlighting_ = enabled;
	highlightColor_ = color;
	layoutDirty_ = true;
	bitmapDirty_ = true;
	measure();
}

void BitmapText::measure() {
	if (!layoutDirty_) return;

	lineHighlights_.clear();
	lines_ = wrapLines(lineHighlights_);
	nLines_ = static_cast<int>(lines_.size());

	int widest = 0;
	for (const std::string& line : lines_) {
		widest = std::max(widest, textWidth(line));
	}
	width = static_cast<float>(widest);
	// The pixel sheet's ink can reach the bottom of its 8 px cell; the 5x7
	// table keeps the original "-1" (no trailing gap of the last line).
	const int pitch = linePitch();
	height = nLines_ > 0
	             ? static_cast<float>(nLines_ * pitch -
	                                  (pitch - glyphHeight()))
	             : 0.0f;

	layoutDirty_ = false;
	bitmapDirty_ = true;
}

std::vector<std::string> BitmapText::wrapLines(
    std::vector<std::vector<uint8_t>>& outHighlights) const {
	std::vector<std::string> out;
	if (text_.empty()) return out;

	bool activeHl = false;
	std::size_t start = 0;
	while (true) {
		const std::size_t nl = text_.find('\n', start);
		const bool last = (nl == std::string::npos);
		const std::string rawPara =
		    text_.substr(start, last ? std::string::npos : nl - start);

		// A trailing newline ends the last line; it does not open an extra
		// empty one. Interior blank lines are kept.
		if (last && rawPara.empty()) break;

		std::string para;
		std::vector<uint8_t> paraHl;
		if (highlighting_) {
			para.reserve(rawPara.size());
			paraHl.reserve(rawPara.size());
			for (std::size_t i = 0; i < rawPara.size(); ++i) {
				if (rawPara[i] == '_') {
					activeHl = !activeHl;
				} else if (rawPara[i] == '*' && i + 1 < rawPara.size() &&
				           rawPara[i + 1] == '*') {
					activeHl = !activeHl;
					++i;
				} else {
					para.push_back(rawPara[i]);
					paraHl.push_back(activeHl ? 1u : 0u);
				}
			}
		} else {
			para = rawPara;
		}

		wrapParagraph(para, paraHl, maxWidth_, out, outHighlights);
		if (last) break;
		start = nl + 1;
	}
	return out;
}

void BitmapText::wrapParagraph(
    const std::string& para, const std::vector<uint8_t>& paraHighlights,
    int maxW, std::vector<std::string>& out,
    std::vector<std::vector<uint8_t>>& outHighlights) const {
	if (maxW <= 0 || textWidth(para) <= maxW) {
		out.push_back(para);
		outHighlights.push_back(paraHighlights);
		return;
	}

	// A run of only spaces is one empty line, not a stream of blanks.
	if (para.find_first_not_of(' ') == std::string::npos) {
		out.push_back("");
		outHighlights.emplace_back();
		return;
	}

	std::size_t start = 0;
	while (start < para.size()) {
		// Longest prefix that fits. At least one character is always taken so
		// the loop makes progress even when maxW is narrower than a glyph.
		int prefixSum = 0;
		std::size_t count = 0;
		while (start + count < para.size()) {
			const int nextSum = prefixSum + advance(para[start + count]);
			if (count > 0 && nextSum - tracking() > maxW) break;
			prefixSum = nextSum;
			++count;
		}
		if (count == 0) count = 1;

		std::size_t end = start + count;
		if (end < para.size()) {
			// Prefer breaking after the last space inside the chunk, so a
			// whole word moves to the next line instead of being cut.
			for (std::size_t k = end; k > start; --k) {
				if (para[k - 1] == ' ') {
					end = k;
					break;
				}
			}
		}

		std::string line = para.substr(start, end - start);
		std::vector<uint8_t> hl;
		if (!paraHighlights.empty()) {
			hl.assign(paraHighlights.begin() + static_cast<std::ptrdiff_t>(start),
			          paraHighlights.begin() + static_cast<std::ptrdiff_t>(end));
		}
		while (!line.empty() && line.back() == ' ') {
			line.pop_back();
			if (!hl.empty()) hl.pop_back();
		}
		out.push_back(line);
		outHighlights.push_back(hl);

		start = end;
		while (start < para.size() && para[start] == ' ') ++start;
	}
}

void BitmapText::buildTexture() {
	const int w = static_cast<int>(width);
	const int h = static_cast<int>(height);
	if (w <= 0 || h <= 0) {
		bitmap_.reset();
		texture_.reset();
		return;
	}

	bitmap_ = spd::makeRef<Bitmap>(w, h);
	const std::shared_ptr<Bitmap> sheet = fontSheet();
	if (sheet) {
		// Java draws the sheet glyphs as textured quads; the port copies the
		// texels (colour + alpha) one by one. Pen x accumulates the variable
		// widths, exactly like Java's `width += w + font.tracking`.
		const int pitch = linePitch();
		const std::vector<GlyphRect>& glyphs = glyphTable();
		for (int li = 0; li < nLines_; ++li) {
			const std::string& line = lines_[static_cast<std::size_t>(li)];
			const std::vector<uint8_t>& hl =
			    lineHighlights_[static_cast<std::size_t>(li)];
			const int gy = li * pitch;
			int pen = 0;
			for (std::size_t ci = 0; ci < line.size(); ++ci) {
				const bool isHl = ci < hl.size() && hl[ci] != 0;
				const GlyphRect& glyph =
				    glyphs[static_cast<std::size_t>(glyphIndex(line[ci]))];
				for (int row = 0; row < sheet->height(); ++row) {
					for (int col = 0; col < glyph.width(); ++col) {
						const uint32_t texel =
						    sheet->get(glyph.left + col, row);
						if ((texel >> 24) != 0) {
							uint32_t tinted = texel;
							if (isHl) {
								const uint32_t a = texel & 0xFF000000u;
								const uint32_t r =
								    (((texel >> 16) & 0xFFu) *
								     ((highlightColor_ >> 16) & 0xFFu)) /
								    255u;
								const uint32_t g =
								    (((texel >> 8) & 0xFFu) *
								     ((highlightColor_ >> 8) & 0xFFu)) /
								    255u;
								const uint32_t b =
								    ((texel & 0xFFu) *
								     (highlightColor_ & 0xFFu)) /
								    255u;
								tinted = a | (r << 16) | (g << 8) | b;
							}
							bitmap_->set(pen + col, gy + row, tinted);
						}
					}
				}
				pen += glyph.width() + tracking();
			}
		}
	} else {
		for (int li = 0; li < nLines_; ++li) {
			const std::string& line = lines_[static_cast<std::size_t>(li)];
			const std::vector<uint8_t>& hl =
			    lineHighlights_[static_cast<std::size_t>(li)];
			for (std::size_t ci = 0; ci < line.size(); ++ci) {
				const uint32_t px = (ci < hl.size() && hl[ci] != 0)
				                        ? highlightColor_
				                        : 0xFFFFFFFFu;
				const uint8_t* glyph = glyphFor(line[ci]);
				const int gx = static_cast<int>(ci) * kAdvance;
				const int gy = li * linePitch();
				for (int row = 0; row < kGlyphHeight; ++row) {
					const uint8_t bits = glyph[row];
					for (int col = 0; col < kGlyphWidth; ++col) {
						if (((bits >> (kGlyphWidth - 1 - col)) & 1u) != 0) {
							bitmap_->set(gx + col, gy + row, px);
						}
					}
				}
			}
		}
	}
	texture_ = spd::makeRef<Texture>(bitmap_);
}

void BitmapText::draw() {
	measure();
	if (bitmapDirty_) {
		buildTexture();
		bitmapDirty_ = false;
	}

	// Nothing to rasterise (empty text) or the cached texture is gone.
	if (width <= 0.0f || height <= 0.0f) return;
	if (!texture_) return;

	// Same camera/transform/lighting path as Image::draw(), so tint,
	// hardlight, alpha, scale, origin and camera behave identically.
	Visual::draw();

	Camera* cam = camera();
	if (cam == nullptr) return;

	Renderer* renderer = Game::renderer();
	if (renderer == nullptr) return;

	texture_->filter((scale.x < 0.99f || scale.y < 0.99f)
	                     ? Texture::Filter::LINEAR
	                     : Texture::Filter::NEAREST);

	renderer->drawTexture(*texture_, utils::RectF(0, 0, 1, 1), width, height,
	                      matrix_, *cam, false, false, lighting());
}

void BitmapText::destroy() {
	texture_.reset();
	bitmap_.reset();
	Visual::destroy();
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
