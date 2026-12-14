// SPD C++17 port -- self-contained 5x7 ASCII bitmap text Visual.
//
// There is no Java counterpart in SPD-classes: the original draws text with the
// GLFont/SmartTexture pair loaded from a PNG. The MCU port cannot depend on an
// external font image, so BitmapText carries a deterministic 5x7 ASCII font
// table compiled into the binary and rasterises the string itself.
//
// Metrics (all in unscaled font pixels; `scale` is applied by Visual's matrix):
//   * glyph cell   : 5 px wide x 7 px tall,
//   * advance      : 6 px (5 px glyph + 1 px gap)  -> 6 px pitch,
//   * line pitch   : 8 px (7 px glyph + 1 px gap),
// so a line of N characters is N * 6 - 1 px wide and L lines are L * 8 - 1 px
// tall (the trailing gap of the last glyph/line is not counted).
//
// BitmapText is a Visual, not an Image: the cached white-on-transparent texture
// is an implementation detail rebuilt lazily in draw(). Everything a Visual
// exposes (tint, hardlight, alpha, scaling, origin, camera) therefore works
// exactly as it does for Image, because draw() feeds the same matrix and
// lighting floats to Renderer::drawTexture().
//
// Printable ASCII 0x20..0x7E is covered; every other character (including
// control characters other than '\n') is drawn as '?'.
#pragma once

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

	// Sets scale.x/scale.y to max(1, pxSize) / 7.0f, i.e. the glyph height in
	// screen pixels. The layout (width/height) itself stays unscaled.
	void setPixelSize(int pxSize);

	// Recomputes the wrapped lines and writes Visual::width/height (unscaled
	// font pixels) plus nLines_. Called automatically by text()/maxWidth();
	// public so callers can force it after changing state by hand.
	void measure();

	// Baseline row inside a 7 px glyph cell.
	float baseLine() const { return 6.0f; }
	int lineCount() const { return nLines_; }

	void draw() override;
	void destroy() override;

private:
	std::vector<std::string> wrapLines() const;
	void wrapParagraph(const std::string& para, int maxW,
	                   std::vector<std::string>& out) const;
	void buildTexture();

	std::string text_;
	int maxWidth_ = 0;
	std::vector<std::string> lines_;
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
