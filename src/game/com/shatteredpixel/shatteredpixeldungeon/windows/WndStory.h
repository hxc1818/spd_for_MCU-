// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndStory (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndStory.java
//
// WHAT THIS IS: the story popup -- a SCROLL-chromed window with inverted text
// that closes on any click. setDelays() can hide the content for a while and
// keep the window from closing until the delays are over.
//
// PORT NOTES / SEAMS
//   * The text is passed in by the caller, exactly like Java (this WndStory
//     does not look anything up through Messages).
//   * RenderedTextBlock is replaced by BitmapText; its wrap width is
//     converted from screen pixels to unscaled font pixels.
//   * Java optionally adds an IconTitle(icon, title) and inverts its label;
//     the real windows.IconTitle is used, and the empty title plays Java's
//     null (the one-argument constructor delegates with "").
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndStory : public ui::Window {
public:
	explicit WndStory(const std::string& text);

	// Java: WndStory( Image icon, String title, String text )
	WndStory(spd::Ref<watabou::noosa::Image> icon, const std::string& title,
	         const std::string& text);

	WndStory* setDelays(float appearDelay, float disappearDelay);

	void onBackPressed() override;
	void update() override;

private:
	spd::Ref<IconTitle> ttl;
	spd::Ref<watabou::noosa::BitmapText> tf;
	float appearDelay_ = 0.0f;
	float disappearDelay_ = 0.0f;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
