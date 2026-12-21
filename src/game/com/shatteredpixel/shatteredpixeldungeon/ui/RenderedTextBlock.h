// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.
// RenderedTextBlock (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   RenderedTextBlock.java
//
// WHAT THIS IS: the word-wrapping text block. A string is split into word,
// space and newline tokens; every word becomes a measured RenderedText child,
// and layout() flows them into lines bounded by maxWidth, then applies
// left/centre/right alignment (and the right-to-left mirror).
//
// PORT NOTES
//   * ArabicUtils is ported (messages/ArabicUtils.h), but this block does not
//     call containsARChars() yet: rightToLeft stays false unless a caller sets
//     it by hand, and the RTL layout branch itself is kept verbatim.
//   * Java calls Game.platform.splitforTextBlock(), a platform hook. The port
//     implements the desktop splitter's rules locally (see splitForTextBlock):
//     split around '\n', '_', '**', '\\' and '('; in multiline mode also
//     around ' '. This is exactly the Java regex on the desktop backend.
//   * Java's `zoom` field starts at 0 and is always set by
//     PixelScene.renderTextBlock() right after construction. The port defaults
//     it to 1 so a directly constructed block is usable.
//   * PixelScene::renderTextBlock() still returns BitmapText in this tree, so
//     widgets that need a RenderedTextBlock construct one directly.
//
// NAME NOTE: Java has fields `text`, `maxWidth`, `tokens` AND methods with the
// same names. C++ cannot have both, so the fields are `text_`, `maxWidth_` and
// `tokens_`; the methods keep Java's names.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/noosa/RenderedText.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class RenderedTextBlock : public watabou::noosa::ui::Component {
public:
	// Java (:54-56).
	static constexpr int LEFT_ALIGN = 1;
	static constexpr int CENTER_ALIGN = 2;
	static constexpr int RIGHT_ALIGN = 3;

	// Java: public RenderedTextBlock( int size )
	explicit RenderedTextBlock(int size);
	// Java: public RenderedTextBlock( String text, int size )
	RenderedTextBlock(const std::string& text, int size);

	// Java: public void text( String text )
	void text(const std::string& value);
	// Java: public void text( String text, int maxWidth )
	void text(const std::string& value, int maxWidth);
	// Java: public String text()
	const std::string& text() const { return text_; }

	// Java: public void tokens( String... words ) -- a space between each word
	// is assumed by the layout.
	void tokens(const std::vector<std::string>& words);

	// Java: public void maxWidth( int maxWidth ) / public int maxWidth()
	void maxWidth(int value);
	int maxWidth() const { return maxWidth_; }

	// Java: public synchronized void zoom( float zoom )
	void zoom(float value);

	// Java: public synchronized void hardlight( int color )
	void hardlight(int color);
	// Java: public synchronized void resetColor()
	void resetColor();
	// Java: public synchronized void alpha( float value )
	void alpha(float value);

	// Java: public synchronized void setHightlighting( boolean enabled )
	// (the Java method name's typo is kept).
	void setHightlighting(bool enabled);
	// Java: public synchronized void setHightlighting( boolean enabled,
	//                                                  int color )
	void setHightlighting(bool enabled, int color);

	// Java: public synchronized void invert()
	void invert();

	// Java: public synchronized void align( int align )
	void align(int value);

	// Java: public int nLines;
	int nLines = 0;
	// Java: public boolean rightToLeft = false;
	bool rightToLeft = false;

protected:
	// Java: protected String text;
	std::string text_;
	// Java: protected String[] tokens = null;
	std::vector<std::string> tokens_;
	bool hasTokens_ = false;
	// Java: protected ArrayList<RenderedText> words;
	std::vector<spd::Ref<watabou::noosa::RenderedText>> words;
	// Java: protected boolean multiline = false;
	bool multiline = false;

	// Java: @Override protected synchronized void layout()
	void layout() override;

private:
	// Java: private synchronized void build()
	void build();

	// Port-only: the desktop platform's splitforTextBlock() regex.
	std::vector<std::string> splitForTextBlock(const std::string& value,
	                                          bool multiline) const;

	// Java: private static final RenderedText SPACE / NEWLINE.
	// Shared empty markers; layout compares them by identity.
	static const spd::Ref<watabou::noosa::RenderedText>& space();
	static const spd::Ref<watabou::noosa::RenderedText>& newline();

	// Java: private int maxWidth = Integer.MAX_VALUE;
	int maxWidth_ = INT32_MAX;
	// Java: private int size;
	int size_ = 0;
	// Java: private float zoom;
	float zoom_ = 1.0f;
	// Java: private int color = -1;
	int color_ = -1;
	// Java: private int hightlightColor = Window.TITLE_COLOR;
	int hightlightColor_ = 0;
	// Java: private boolean highlightingEnabled = true;
	bool highlightingEnabled_ = true;
	// Java: private int alignment = LEFT_ALIGN;
	int alignment_ = LEFT_ALIGN;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
