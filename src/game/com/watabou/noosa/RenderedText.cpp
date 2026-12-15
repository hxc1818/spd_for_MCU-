// SPD C++17 port -- com.watabou.noosa.RenderedText. See RenderedText.h.
#include "game/com/watabou/noosa/RenderedText.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

// Java: public RenderedText() { text = null; }
RenderedText::RenderedText() : BitmapText() {}

// Java: public RenderedText( int size ) { text = null; this.size = size; }
RenderedText::RenderedText(int size) : BitmapText() {
	this->size(size);
}

// Java: public RenderedText( String text, int size ) { ...; measure(); }
RenderedText::RenderedText(const std::string& text, int size) : BitmapText(text) {
	this->size(size);
}

// Java: public RenderedText( String text, int size, boolean renderOverlapping )
RenderedText::RenderedText(const std::string& text, int size,
                           bool renderOverlapping)
    : BitmapText(text) {
	renderOverlapping_ = renderOverlapping;
	this->size(size);
}

// Java: public void text( String text ) { this.text = text; measure(); }
void RenderedText::text(const std::string& value) {
	BitmapText::text(value);

	// Java measure() (:104-111): an empty string collapses the visual.
	if (value.empty()) {
		width = 0;
		height = 0;
		visible = false;
	} else {
		visible = true;
	}
}

const std::string& RenderedText::text() const {
	return BitmapText::text();
}

// Java: public void size( int size ) { this.size = size; measure(); }
void RenderedText::size(int value) {
	size_ = value;
	// A size of 0 is the "unsized" default of Java's no-arg constructor; the
	// font stays at its natural scale until a real size arrives.
	if (value > 0) {
		setPixelSize(value);
	}
	measure();
}

// Java: public void renderOverlapping( boolean value ) { ...; measure(); }
void RenderedText::renderOverlapping(bool value) {
	renderOverlapping_ = value;
	measure();
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
