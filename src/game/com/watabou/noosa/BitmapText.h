// SPD C++17 port -- bitmap text Visual.
//
// Java: com.watabou.noosa.BitmapText + BitmapText.Font (SPD-classes). The
// original draws text from a SmartTexture glyph sheet with a GL quad set; the
// port rasterises the same glyphs into a software Bitmap and draws it through
// the noosa Renderer.
//
// FONT SOURCE (first match wins)
//   1. the real sheet, fonts/pixel_font.png, loaded through BitmapCache (the
//      game boot installs the HAL loader; tests may install it explicitly).
//      It is split exactly like Java's
//      Font.colorMarked( tex, 0x00000000, LATIN_FULL ): 8 px tall cells of
//      variable width (3..7 px), one transparent separator column between
//      glyphs, space = the leading transparent run. Java overrides the metrics
//      in PixelScene: baseLine = 6, tracking = -1.
//   2. the built-in 5x7 ASCII table below, when the asset is unavailable
//      (no loader installed, no staging tree, or a decode failure). It keeps
//      the pre-asset-pipeline behaviour: 5 px glyphs, 1 px gap (6 px advance),
//      8 px line pitch.
//
// Metrics (unscaled font pixels; `scale` is applied by Visual's matrix):
//   * line pitch   : 8 px,
//   * baseline     : row 6,
//   * text width   : sum(advance(ch)) - tracking.
//
// BitmapText is a Visual, not an Image: the cached glyph texture is an
// implementation detail rebuilt lazily in draw(). Everything a Visual
// exposes (tint, hardlight, alpha, scaling, origin, camera) therefore works
// exactly as it does for Image, because draw() feeds the same matrix and
// lighting floats to Renderer::drawTexture().
//
// The 5x7 fallback covers printable ASCII 0x20..0x7E; the pixel sheet covers
// Java's LATIN_FULL (0x20..0x7F). Every other character (including control
// characters other than '\n') is drawn as '?'.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/Visual.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class BitmapText : public Visual {
public:
	// One glyph of the pixel-font sheet, in sheet pixels: columns
	// [left, right) of the 8 px tall cell. Port-only (Java keeps a RectF of
	// normalised UVs).
	struct GlyphRect {
		int left = 0;
		int right = 0;
		int width() const { return right - left; }
	};

	explicit BitmapText(const std::string& str = "");

	// Replaces the string and re-measures. Marking the cached texture dirty is
	// deferred to draw(), which rebuilds it on demand.
	void text(const std::string& str);
	const std::string& text() const { return text_; }

	// Wrap width in unscaled font pixels. 0 (or negative) means unlimited.
	// Wrapping happens on word boundaries when possible and breaks a word that
	// is longer than a whole line at character boundaries.
	void maxWidth(int maxW);
	int maxWidth() const { return maxWidth_; }

	// Sets scale.x/scale.y to max(1, pxSize) / glyphHeight(), i.e. the glyph
	// height in screen pixels. The layout (width/height) itself stays unscaled.
	void setPixelSize(int pxSize);

	// Opt-in SPD inline highlight markup (`_..._` and `**...**`). Off by
	// default so plain BitmapText keeps literal underscores/asterisks. When
	// enabled, delimiters are stripped from measurement/rendering and enclosed
	// glyphs are tinted with `color` (ARGB, default Window::TITLE_COLOR).
	// text() continues to return the raw string.
	void setHighlighting(bool enabled, uint32_t color = 0xFFFFFF44u);

	// Recomputes the wrapped lines and writes Visual::width/height (unscaled
	// font pixels) plus nLines_. Called automatically by text()/maxWidth();
	// public so callers can force it after changing state by hand.
	void measure();

	// Baseline row inside the glyph cell (Java PixelScene: pixelFont.baseLine
	// = 6).
	float baseLine() const { return 6.0f; }

	// Port-only no-RTTI tag (Visual::isBitmapText): ActionIndicator.layout
	// stands in for Java's `secondVis instanceof BitmapText`.
	bool isBitmapText() const override { return true; }
	int lineCount() const { return nLines_; }

	// ---- port-only font metrics (shared by drawing and tests) ------------

	// Java: BitmapText.Font.LATIN_FULL -- 0x20..0x7F in code point order.
	static const char* LATIN_FULL();

	// Java Font.splitBy() for the single-row, colour-marked sheet: fills `out`
	// with one GlyphRect per LATIN_FULL character. Entry 0 (space) is the
	// leading transparent run; the others are the maximal non-transparent
	// column runs, in order. Pure function of the sheet, exposed for tests.
	static void splitGlyphSheet(const Bitmap& sheet,
	                            std::vector<GlyphRect>& out);

	// True when fonts/pixel_font.png is loaded through BitmapCache.
	static bool pixelFontLoaded();

	// Unscaled metrics of the active font (sheet when loaded, else 5x7).
	static int glyphWidth(char ch);
	static int advance(char ch);
	static int tracking();   // -1 for the pixel sheet, +1 for the 5x7 table
	static int glyphHeight();  // 8 for the sheet, 7 for the 5x7 table
	static int linePitch();    // 8, both fonts
	static int textWidth(const std::string& line);

	void draw() override;
	void destroy() override;

private:
	std::vector<std::string> wrapLines(
	    std::vector<std::vector<uint8_t>>& outHighlights) const;
	void wrapParagraph(const std::string& para,
	                   const std::vector<uint8_t>& paraHighlights, int maxW,
	                   std::vector<std::string>& out,
	                   std::vector<std::vector<uint8_t>>& outHighlights) const;
	void buildTexture();

	std::string text_;
	int maxWidth_ = 0;
	bool highlighting_ = false;
	uint32_t highlightColor_ = 0xFFFFFF44u;
	std::vector<std::string> lines_;
	std::vector<std::vector<uint8_t>> lineHighlights_;
	int nLines_ = 0;

	// layoutDirty_: text_/maxWidth_ changed, wrapLines() must run.
	// bitmapDirty_: the measured layout changed, the texture must be rebuilt.
	bool layoutDirty_ = true;
	bool bitmapDirty_ = true;

	spd::Ref<Bitmap> bitmap_;
	spd::Ref<Texture> texture_;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
