// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoArmorAbility.
// See WndInfoArmorAbility.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoArmorAbility.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

// Java: public WndInfoArmorAbility(HeroClass cls, ArmorAbility ability)
WndInfoArmorAbility::WndInfoArmorAbility(
    actors::hero::HeroClass cls,
    actors::hero::abilities::ArmorAbility& ability)
    : WndTitledMessage(
          spd::makeRef<ui::HeroIcon>(ability),
          messages::Messages::titleCase(ability.name()).str(),
          ability.desc().str()) {
	(void)cls;

	// TODO(Talent/TalentsPane/TalentButton): Java builds the tier-4 armor
	// talent pane here:
	//   Talent.initArmorTalents(ability, talentList);
	//   Ratmogrify.useRatroicEnergy = ability instanceof Ratmogrify;
	//   new TalentsPane.TalentTierPane(talentList.get(3), 4,
	//                                 TalentButton.Mode.INFO)
	// TalentsPane and TalentButton are not ported; Talent::initArmorTalents
	// exists but has no pane to fill. `cls` is only read by that pane.
}

// Java: @Override protected float targetHeight()
float WndInfoArmorAbility::targetHeight() {
	return WndTitledMessage::targetHeight() - 40.0f;
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
