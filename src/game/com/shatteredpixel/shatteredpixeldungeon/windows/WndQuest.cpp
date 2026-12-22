// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndQuest.
// See WndQuest.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndQuest.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

WndQuest::WndQuest(actors::mobs::npcs::NPC& questgiver, const std::string& text)
    // Java: super( questgiver.sprite(), Messages.titleCase( questgiver.name() ),
    //              text ).
    // The NPC's sprite is a non-owning raw pointer (the scene's sprite group
    // owns it) and WndTitledMessage takes an owning Ref<Image>, so the icon is
    // omitted; the title is the real titleCase(name()).
    : WndTitledMessage(
          messages::Messages::titleCase(questgiver.name()).str(), text) {}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
