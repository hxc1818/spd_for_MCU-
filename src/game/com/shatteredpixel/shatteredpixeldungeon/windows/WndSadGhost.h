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
//   * IconTitle is not ported: WndTitledMessage's TextTitleBar renders the
//     title text without the boss sprite.
//   * ui.ItemButton is not ported; InventorySlot is the local seam.
//   * RewardWindow extends WndInfoItem in Java. WndInfoItem is not in this
//     worker's assignment, so the port's RewardWindow extends WndTitledMessage
//     with the item name/description and Java's confirm/cancel buttons.
//   * GLog and Ghost.yell() are not ported (documented TODOs); the item
//     hand-over, level drop, ghost death and quest completion are real.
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
