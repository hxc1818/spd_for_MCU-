// SPD C++17 port -- com.watabou.noosa.RenderedText (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/
//   RenderedText.java
//
// WHAT THIS IS: the measured, sizeable text visual. Java's RenderedText is an
// Image that rasterises a string with a libGDX BitmapFont: text()/size() both
// re-measure, empty text collapses to 0x0 and hides the visual, and a block of
// text is laid out in two passes when `renderOverlapping` is set.
//
// REPRESENTATION DECISION: the port has no libGDX font stack. Its text engine
// is BitmapText (a Visual that rasterises the embedded 5x7 ASCII font into a
// cached texture), so RenderedText extends BitmapText and keeps Java's public
// surface: the four constructors, text(String)/text(), size(int) and
// renderOverlapping(boolean). `size` maps to the font scale (size/7), exactly
// the pixel size BitmapText::setPixelSize takes.
//
// DOCUMENTED DEVIATIONS:
//   * Java forces height = round(size*0.75f) and nudges the matrix by
//     round(height - renderedHeight) in updateMatrix(). The port font has
//     exact integer 5x7 metrics, so the measured height already is the glyph
//     box; forcing Java's cap-height would squash the rasterised glyphs. The
//     layout height is therefore BitmapText's, and the nudge is a no-op.
//   - renderOverlapping is stored for API compatibility: the port's single-pass
//     rasteriser draws each glyph once, so there is no border/fill pass to
//     split.
#pragma once

#include <string>

#include "game/com/watabou/noosa/BitmapText.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class RenderedText : public BitmapText {
public:
	// Java: public RenderedText() -- text stays null until set.
	RenderedText();
	// Java: public RenderedText( int size )
	explicit RenderedText(int size);
	// Java: public RenderedText( String text, int size )
	RenderedText(const std::string& text, int size);
	// Java: public RenderedText( String text, int size, boolean renderOverlapping )
	RenderedText(const std::string& text, int size, bool renderOverlapping);

	// Java: public void text( String text ) -- re-measures; empty hides.
	void text(const std::string& value);
	// Java: public String text()
	const std::string& text() const;

	// Java: public void size( int size )
	void size(int value);
	// Java has no getter (the field is private); the port exposes it so
	// RenderedTextBlock can reason about the requested size.
	int size() const { return size_; }

	// Java: public void renderOverlapping( boolean value )
	void renderOverlapping(bool value);
	bool renderOverlapping() const { return renderOverlapping_; }

private:
	// Java: private int size;
	int size_ = 0;
	// Java: private boolean renderOverlapping = false;
	bool renderOverlapping_ = false;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
