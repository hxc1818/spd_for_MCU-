// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndTitledMessage
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndTitledMessage.java
//
// WHAT THIS IS: a window with a title bar on top and a wrapped message below
// it. In landscape the message column grows in 20 px steps while it extends
// past the target height.
//
// PORT NOTES / SEAMS
//   * RenderedTextBlock is replaced by BitmapText, and its wrap width is
//     converted from screen pixels to unscaled font pixels.
//   * Java's (Image icon, String title, String message) constructor builds an
//     IconTitle. IconTitle is not ported (it needs ItemSprite and HealthBar),
//     so TextTitleBar keeps only the TEXT path: a hardlighted title label laid
//     out like IconTitle minus icon and health bar. The icon constructor drops
//     the icon and delegates to it.
//   * RenderedTextBlock highlighting markup has no BitmapText equivalent, so
//     useHighlighting() is kept for subclasses but currently changes nothing.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

// Port-only helper standing in for windows.IconTitle's text half.
// IconTitle itself is not ported: its icon, ItemSprite and HealthBar pieces do
// not exist yet. This component renders the title text with Window.TITLE_COLOR
// and reports its own height, which is all WndTitledMessage/WndStory use.
class TextTitleBar : public watabou::noosa::ui::Component {
public:
	explicit TextTitleBar(const std::string& title);

	watabou::noosa::BitmapText* label() const { return label_.get(); }

protected:
	void layout() override;

private:
	spd::Ref<watabou::noosa::BitmapText> label_;
};

class WndTitledMessage : public ui::Window {
public:
	// Java: WndTitledMessage( Component titlebar, String message )
	WndTitledMessage(spd::Ref<watabou::noosa::ui::Component> titlebar,
	                 const std::string& message);

	// Port-only convenience for the title-text path (IconTitle unported).
	WndTitledMessage(const std::string& title, const std::string& message);

	// Java: WndTitledMessage( Image icon, String title, String message )
	// SEAM: the icon is not drawn because IconTitle is not ported.
	WndTitledMessage(spd::Ref<watabou::noosa::Image> icon,
	                 const std::string& title, const std::string& message);

protected:
	// Java: protected static final int WIDTH_MIN = 120, WIDTH_MAX = 220,
	// GAP = 2.
	static constexpr int WIDTH_MIN = 120;
	static constexpr int WIDTH_MAX = 220;
	static constexpr int GAP = 2;

	virtual bool useHighlighting();
	virtual float targetHeight();
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
