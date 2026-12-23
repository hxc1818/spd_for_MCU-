// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndSadGhost (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndSadGhost.java
//
// WHAT THIS IS: the sad ghost's reward dialog -- a title/message for the quest
// boss type (rat, gnoll, crab), two item buttons showing the reward weapon and
// armor, and a reward confirmation sub-window that hands the item over,
// enchants/inscribes it, says farewell and completes the quest.
//
// PORT NOTES / SEAMS
//   * windows.IconTitle is the real widget; the boss sprite icon is a
//     CharSprite (an Image), so the title bar is Java's IconTitle.
//   * ui.ItemButton is ported (Wave 76), so the two reward slots are Java's
//     anonymous ItemButton subclasses, not the old InventorySlot stand-ins.
//   * RewardWindow is Java's WndInfoItem subclass (WndInfoItem is ported).
//   * GLog and Mob::yell() are ported: the farewell line goes through
//     ghost.yell() exactly like Java.
//   * RenderedTextBlock is replaced by BitmapText.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace mobs {
namespace npcs {
class Ghost;
}  // namespace npcs
}  // namespace mobs
}  // namespace actors

namespace items {
class Item;
}  // namespace items

namespace windows {

class WndSadGhost : public ui::Window {
public:
	WndSadGhost(actors::mobs::npcs::Ghost& ghost, int type);

private:
	class RewardItemButton;
	class RewardWindow;

	void selectReward(spd::Ref<items::Item> reward);

	actors::mobs::npcs::Ghost* ghost_ = nullptr;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
