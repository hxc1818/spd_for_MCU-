// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoArmorAbility.
// See WndInfoArmorAbility.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoArmorAbility.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/Ratmogrify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentsPane.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Messages.get(WndHeroInfo.class, "talents") chain (see WndInfoSubclass.cpp).
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndHeroInfoClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndHeroInfo",
    &kWindowClass};

// Ratmogrify's binary name; `instanceof Ratmogrify` without RTTI (the same
// stand-in TalentsPane.cpp uses).
const char* const kRatmogrifyClassName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
    "Ratmogrify";

}  // namespace

// Java: public WndInfoArmorAbility(HeroClass cls, ArmorAbility ability)
WndInfoArmorAbility::WndInfoArmorAbility(
    actors::hero::HeroClass cls,
    actors::hero::abilities::ArmorAbility& ability)
    : WndTitledMessage(
          spd::makeRef<ui::HeroIcon>(ability),
          messages::Messages::titleCase(ability.name()).str(),
          ability.desc().str()) {
	(void)cls;

	// Java: ArrayList<LinkedHashMap<Talent, Integer>> talentList = ...;
	//       Talent.initArmorTalents(ability, talentList);
	spd::ArrayList<spd::LinkedHashMap<actors::hero::Talent, int32_t>>
	    talentList;
	actors::hero::talent::initArmorTalents(ability, talentList);

	// Java: Ratmogrify.useRatroicEnergy = ability instanceof Ratmogrify;
	actors::hero::abilities::Ratmogrify::useRatroicEnergy =
	    std::strcmp(ability.javaClassName(), kRatmogrifyClassName) == 0;

	// Java: TalentsPane.TalentTierPane talentPane =
	//     new TalentsPane.TalentTierPane(talentList.get(3), 4,
	//                                   TalentButton.Mode.INFO);
	spd::Ref<ui::TalentsPane::TalentTierPane> talentPane =
	    spd::makeRef<ui::TalentsPane::TalentTierPane>(
	        talentList.get(3), 4, ui::TalentButton::Mode::INFO);
	talentPane->init();
	// Java: talentPane.title.text( Messages.titleCase(
	//           Messages.get(WndHeroInfo.class, "talents")));
	talentPane->title->text(
	    messages::Messages::titleCase(
	        messages::Messages::get(&kWndHeroInfoClass, "talents"))
	        .str());
	// Java: talentPane.setRect(0, height + 5, width, talentPane.height());
	talentPane->setRect(0.0f, height() + 5.0f, width(), talentPane->height());
	add(talentPane);
	// Java: resize(width, (int)talentPane.bottom());
	resize(static_cast<int>(width()),
	       static_cast<int>(talentPane->bottom()));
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
