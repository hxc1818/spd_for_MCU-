// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoSubclass.
// See WndInfoSubclass.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoSubclass.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

WndInfoSubclass::WndInfoSubclass(actors::hero::HeroClass cls,
                                 actors::hero::HeroSubClass subCls)
    // TODO: Java passes new HeroIcon(subCls) as the icon; HeroIcon(
    // HeroSubClass) is not ported, so this is the text path.
    : WndTitledMessage(
          messages::Messages::titleCase(
              actors::hero::heroSubClassTitle(subCls))
              .str(),
          actors::hero::heroSubClassDesc(subCls).str()) {
	// TODO: TalentsPane.TalentTierPane and TalentButton are not ported.
	// Java builds the tier-3 pane from:
	//   Talent::initClassTalents(cls, talentList);
	//   Talent::initSubclassTalents(subCls, talentList);
	// then adds it at (0, height + 5) and resizes the window to its bottom.
	(void)cls;
}

float WndInfoSubclass::targetHeight() {
	return WndTitledMessage::targetHeight() - 40.0f;
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
