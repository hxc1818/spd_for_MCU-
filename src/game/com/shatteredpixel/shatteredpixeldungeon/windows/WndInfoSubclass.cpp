// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoSubclass.
// See WndInfoSubclass.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoSubclass.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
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

// Messages.get(WndHeroInfo.class, "talents") chain. Only the WndHeroInfo entry
// is read, so the parent is the Window base (same shape WndChooseSubclass uses).
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndHeroInfoClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndHeroInfo",
    &kWindowClass};

}  // namespace

WndInfoSubclass::WndInfoSubclass(actors::hero::HeroClass cls,
                                 actors::hero::HeroSubClass subCls)
    // Java: super( new HeroIcon(subCls), Messages.titleCase(subCls.title()),
    //            subCls.desc() );
    : WndTitledMessage(
          spd::makeRef<ui::HeroIcon>(subCls),
          messages::Messages::titleCase(
              actors::hero::heroSubClassTitle(subCls))
              .str(),
          actors::hero::heroSubClassDesc(subCls).str()) {
	// Java: ArrayList<LinkedHashMap<Talent, Integer>> talentList = ...;
	//       Talent.initClassTalents(cls, talentList);
	//       Talent.initSubclassTalents(subCls, talentList);
	spd::ArrayList<spd::LinkedHashMap<actors::hero::Talent, int32_t>>
	    talentList;
	actors::hero::talent::initClassTalents(cls, talentList);
	actors::hero::talent::initSubclassTalents(subCls, talentList);

	// Java: TalentsPane.TalentTierPane talentPane =
	//     new TalentsPane.TalentTierPane(talentList.get(2), 3,
	//                                   TalentButton.Mode.INFO);
	spd::Ref<ui::TalentsPane::TalentTierPane> talentPane =
	    spd::makeRef<ui::TalentsPane::TalentTierPane>(
	        talentList.get(2), 3, ui::TalentButton::Mode::INFO);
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

float WndInfoSubclass::targetHeight() {
	return WndTitledMessage::targetHeight() - 40.0f;
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
