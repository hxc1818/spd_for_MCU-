// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.BadgesList
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   BadgesList.java
//
// WHAT THIS IS: the badge gallery as a scrolling list. Every unlocked badge
// (Badges.filterReplacedBadges) becomes an 18 px ListItem: the badge banner
// image, its title and a separator line. Clicking an item opens the badge
// window.
//
// PORT NOTES / SEAMS
//   * ScrollPane needs init() after construction (see ScrollPane.h); create()
//     does both.
//   * BadgeBanner.image() reads the badges atlas the host injects with
//     BadgeBanner::setTexture() (Java: Assets.Interfaces.BADGES).
//   * WndBadge (windows/WndBadge.java) is NOT ported: ListItem::onClick plays
//     the click and leaves a documented TODO instead of opening it.
//   * ListItem is Java's private inner class; in C++ it is a nested class, so
//     it has no implicit outer pointer -- it needs none, its click is
//     self-contained apart from the missing window.
#pragma once

#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollPane.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class BadgesList : public ScrollPane {
public:
	// Java: public BadgesList( boolean global )
	explicit BadgesList(bool global);

	// makeRef + init().
	static spd::Ref<BadgesList> create(bool global);

	// Java: @Override public void onClick( float x, float y )
	void onClick(float x, float y) override;

protected:
	// Java: @Override protected void layout()
	void layout() override;

private:
	// Java: private class ListItem extends Component
	class ListItem;

	// Java: private ArrayList<ListItem> items = new ArrayList<>();
	spd::ArrayList<spd::Ref<ListItem>> items;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
