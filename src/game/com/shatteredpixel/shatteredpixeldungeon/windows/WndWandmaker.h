// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndWandmaker (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndWandmaker.java
//
// WHAT THIS IS: the wandmaker's reward dialog -- a title/message describing the
// quest item, two item buttons showing the two possible wands, and a reward
// confirmation sub-window that detaches the quest item, hands the wand over,
// says farewell, destroys the NPC and completes the quest.
//
// PORT NOTES / SEAMS
//   * windows.IconTitle is the real widget (item sprite + title).
//   * ui.ItemButton is ported (Wave 76), so the two wand slots are Java's
//     anonymous ItemButton subclasses, not the old InventorySlot stand-ins.
//   * RewardWindow is Java's WndInfoItem subclass (WndInfoItem is ported).
//   * GLog and Mob::yell() are ported: the farewell line goes through
//     wandmaker.yell() exactly like Java. sprite.die() runs on the linked
//     CharSprite when the scene has one (headless: no sprite).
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
class Wandmaker;
}  // namespace npcs
}  // namespace mobs
}  // namespace actors

namespace items {
class Item;
}  // namespace items

namespace windows {

class WndWandmaker : public ui::Window {
public:
	WndWandmaker(actors::mobs::npcs::Wandmaker& wandmaker,
	             spd::Ref<items::Item> item);

private:
	class RewardItemButton;
	class RewardWindow;

	void selectReward(spd::Ref<items::Item> reward);

	actors::mobs::npcs::Wandmaker* wandmaker_ = nullptr;
	spd::Ref<items::Item> questItem_;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
