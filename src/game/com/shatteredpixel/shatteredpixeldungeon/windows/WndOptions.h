// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndOptions (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndOptions.java
//
// WHAT THIS IS: the standard "choose one" dialog -- an optional title, a
// wrapped message, then one full-width RedButton per option. Subclasses
// override enabled()/onSelect()/hasInfo()/onInfo()/hasIcon()/getIcon() to
// customise a row.
//
// PORT NOTES / SEAMS
//   * Java's String... options is std::vector<std::string>.
//   * Java tests `title != null`; the port treats an EMPTY title as absent
//     (there is no null std::string and no caller distinguishes them).
//   * RenderedTextBlock is replaced by BitmapText; wrap widths are converted
//     from screen pixels to unscaled font pixels.
//   * SEAM: the (Image icon, ...) constructor drops the icon because IconTitle
//     is not ported; the title text is still laid out.
//   * SEAM: hasInfo()/onInfo() keep their Java contract, but the INFO
//     IconButton cannot be built (IconButton and Icons are not ported). The
//     option button keeps the FULL width instead; onInfo() has no trigger yet.
//   * PORT-ONLY LIFECYCLE: Java's constructor calls the overridable
//     layoutBody()/enabled()/hasInfo()/hasIcon(), so subclass overrides shape
//     the first layout. C++ never dispatches to a subclass from a base
//     constructor. A subclass that needs that must call clearBody() and then
//     layoutBody(bodyPos_, message, options) from its own constructor (see
//     WndOptionsCondensed.cpp).
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndOptions : public ui::Window {
public:
	WndOptions(const std::string& title, const std::string& message,
	           const std::vector<std::string>& options);

	// Java: WndOptions( Image icon, String title, String message, ... )
	// SEAM: the icon is dropped (IconTitle unported).
	WndOptions(spd::Ref<watabou::noosa::Image> icon, const std::string& title,
	           const std::string& message,
	           const std::vector<std::string>& options);

protected:
	// Java: protected static final int WIDTH_P = 120, WIDTH_L = 144,
	// MARGIN = 2, BUTTON_HEIGHT = 18.
	static constexpr int WIDTH_P = 120;
	static constexpr int WIDTH_L = 144;
	static constexpr int MARGIN = 2;
	static constexpr int BUTTON_HEIGHT = 18;

	virtual void layoutBody(float pos, const std::string& message,
	                        const std::vector<std::string>& options);

	virtual bool enabled(int index);
	virtual void onSelect(int index);

	virtual bool hasInfo(int index);
	virtual void onInfo(int index);

	virtual bool hasIcon(int index);
	virtual spd::Ref<watabou::noosa::Image> getIcon(int index);

	// Port-only: removes every child added by layoutBody(), leaving the
	// window chrome and optional title in place, so a subclass constructor
	// can re-run the layout with its own overrides active.
	void clearBody();

	// Port-only: the `pos` layoutBody() was first called with, after the
	// optional title. Recorded by the constructor.
	float bodyPos_ = 0.0f;
	int bodyStart_ = 0;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
