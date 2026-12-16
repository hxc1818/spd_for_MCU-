// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.BadgesGrid
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   BadgesGrid.java
//
// WHAT THIS IS: the badge gallery as a grid. It lays every unlocked badge
// (Badges.filterReplacedBadges) and, for the global profile, every locked badge
// whose prerequisites are met, into rows/columns of BadgeButtons. Each button
// shows the badge banner image and opens the badge window on click.
//
// PORT NOTES / SEAMS
//   * BadgeBanner.image() reads the badges atlas the host injects with
//     BadgeBanner::setTexture() (Java: Assets.Interfaces.BADGES). Without that
//     injection the images have zero size, exactly as BadgeBanner documents.
//   * WndBadge (windows/WndBadge.java) is NOT ported: BadgeButton::onClick()
//     plays the click and leaves a documented TODO instead of opening it.
//   * Java's hoverText() override has no counterpart: the port's Button has no
//     hover/tooltip hook.
//   * layout() guards the empty/zero-size case; Java would divide by zero and
//     loop zero times, the guard makes that explicit instead of computing
//     non-finite rectangle values.
#pragma once

#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class BadgesGrid : public watabou::noosa::ui::Component {
public:
	// Java: public BadgesGrid( boolean global )
	explicit BadgesGrid(bool global);

protected:
	// Java: @Override protected void layout()
	void layout() override;

private:
	// Java: private static class BadgeButton extends Button
	class BadgeButton;

	// Java: ArrayList<BadgeButton> badgeButtons;
	spd::ArrayList<spd::Ref<BadgeButton>> badgeButtons;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
