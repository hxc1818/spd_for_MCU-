// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndQuest (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndQuest.java
//
// WHAT THIS IS: the quest-giver dialog -- a titled message with the NPC's
// title-cased name, its sprite as the icon and the quest text.
//
// PORT NOTES / SEAMS
//   * CharSprite and Char::name() are not ported: the sprite icon is dropped
//     and the title is empty for now (WndTitledMessage's text path). The quest
//     text is still laid out exactly. TODO: pass
//     questgiver.sprite() / Messages.titleCase(questgiver.name()) once those
//     declarations exist.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace mobs {
namespace npcs {
class NPC;
}  // namespace npcs
}  // namespace mobs
}  // namespace actors

namespace windows {

class WndQuest : public WndTitledMessage {
public:
	WndQuest(actors::mobs::npcs::NPC& questgiver, const std::string& text);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
