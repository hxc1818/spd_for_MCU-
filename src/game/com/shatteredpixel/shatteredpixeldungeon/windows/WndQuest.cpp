// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndQuest.
// See WndQuest.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndQuest.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

WndQuest::WndQuest(actors::mobs::npcs::NPC& questgiver, const std::string& text)
    // TODO: Java is super(questgiver.sprite(), Messages.titleCase(
    // questgiver.name()), text). CharSprite is not ported and Char::name() is
    // not declared, so the sprite icon is dropped and the title is empty.
    : WndTitledMessage(std::string(), text) {
	(void)questgiver;
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
