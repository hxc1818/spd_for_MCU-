// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndHeroInfo (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndHeroInfo.java
//
// WHAT THIS IS: the class-information window -- tabs for the hero class
// description, its talents, its subclasses (once the second boss is beaten)
// and its armor abilities (once the fourth is), each with an icon tab.
//
// PORT NOTES / SEAMS
//   * TalentsPane/TalentButton are not ported: the Talents tab shows Java's
//     title and message but has no talent pane (TODO); the talent lists are
//     still built through Talent::initClassTalents.
//   * HeroClass::armorAbilities() is not ported, so the Abilities tab lists
//     nothing (TODO); its title/message are kept.
//   * WndInfoArmorAbility is not assigned to this worker, so the ability info
//     buttons cannot be created (TODO).
//   * RenderedTextBlock is replaced by BitmapText.
//   * WndHeroInfo::offset SHADOWS the non-virtual Window::offset.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTabbed.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndHeroInfo : public WndTabbed {
public:
	explicit WndHeroInfo(actors::hero::HeroClass cl);

	// Java: @Override public void offset( int xOffset, int yOffset ).
	void offset(int xOffset, int yOffset);

private:
	class HeroInfoTab;
	class TalentInfoTab;
	class SubclassInfoTab;
	class ArmorAbilityInfoTab;

	static constexpr int WIDTH = 120;
	static constexpr int MIN_HEIGHT = 125;
	static constexpr int MARGIN = 2;

	spd::Ref<HeroInfoTab> heroInfo;
	spd::Ref<TalentInfoTab> talentInfo;
	spd::Ref<SubclassInfoTab> subclassInfo;
	spd::Ref<ArmorAbilityInfoTab> abilityInfo;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
