// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoSubclass
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndInfoSubclass.java
//
// WHAT THIS IS: the subclass details window -- a titled message with the
// subclass icon, title and description, plus a T3 talent pane, and a shorter
// target height so the pane fits in landscape.
//
// PORT NOTES
//   * HeroIcon(HeroSubClass) is ported: the title bar carries the real
//     subclass icon.
//   * The T3 talent pane is the real TalentsPane::TalentTierPane
//     (TalentButton::Mode::INFO), fed by Talent::initClassTalents(cls, list)
//     and Talent::initSubclassTalents(subCls, list).
//   * C++ cannot dispatch to targetHeight() from WndTitledMessage's
//     constructor, so the -40 adjustment does not shape the initial layout
//     (Java's does); the override is kept for a future re-layout.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndInfoSubclass : public WndTitledMessage {
public:
	WndInfoSubclass(actors::hero::HeroClass cls,
	                actors::hero::HeroSubClass subCls);

protected:
	float targetHeight() override;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
