// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndBadge (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndBadge.java
//
// WHAT THIS IS: the badge detail popup -- the badge banner image scaled 2x
// (dimmed when locked), the centred hardlighted title, the description plus
// completion progress, all centred in a column no wider than MAX_WIDTH. A
// full-screen PointerArea closes it on any click.
//
// PORT NOTES
//   * Badges.showCompletionProgress returns std::optional<spd::String>; Java's
//     null check is has_value().
//   * The anonymous PointerArea becomes the file-local BadgeBlocker class.
//   * Java's Image.width()/height() include scale; the port uses
//     widthScaled()/heightScaled().
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndBadge : public ui::Window {
public:
	// Java: private static final int MAX_WIDTH = 125; MARGIN = 4;
	static constexpr int MAX_WIDTH = 125;
	static constexpr int MARGIN = 4;

	// Java: public WndBadge( Badges.Badge badge, boolean unlocked )
	WndBadge(Badges::Badge badge, bool unlocked);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
