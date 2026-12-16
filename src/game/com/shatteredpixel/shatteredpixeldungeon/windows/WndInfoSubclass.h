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
// PORT NOTES / SEAMS
//   * HeroIcon(HeroSubClass) is not ported (HeroSubClass::icon() is missing),
//     so the icon is dropped and the text path is used.
//   * TalentsPane and TalentButton are not ported; the T3 talent pane is left
//     as a documented TODO. The talent lists it would show are built with
//     Talent::initClassTalents(cls, list) and
//     Talent::initSubclassTalents(subCls, list), which DO exist.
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
