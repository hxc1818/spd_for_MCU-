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
//   * The title is the real titleCase(questgiver.name()); the sprite icon is
//     omitted because the NPC's CharSprite is a non-owning raw pointer (the
//     scene's sprite group owns it) while WndTitledMessage takes an owning
//     Ref<Image>. The quest text is laid out exactly.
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
