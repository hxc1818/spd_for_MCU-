// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndImpOld
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndImpOld.java
//
// WHAT THIS IS: the imp's dwarf-token reward window -- the token icon/title,
// the quest message and a Reward button that takes the tokens and hands out
// Imp.Quest.reward.
//
// PORT NOTES / SEAMS
//   * `tokens` is a Ref<Item> in the port (items are Ref-owned); Java passes
//     the object reference.
//   * SEAM: GLog is not ported, so the "you now have" line is a TODO; the
//     pickup and the level drop are real calls.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Imp.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/DwarfToken.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndImpOld : public ui::Window {
public:
	// Java: private static final int WIDTH = 120; BTN_HEIGHT = 20; GAP = 2;
	static constexpr int WIDTH = 120;
	static constexpr int BTN_HEIGHT = 20;
	static constexpr int GAP = 2;

	// Java: public WndImpOld( final Imp imp, final DwarfToken tokens )
	WndImpOld(actors::mobs::npcs::Imp& imp,
	          spd::Ref<items::quest::DwarfToken> tokens);

private:
	void takeReward(actors::mobs::npcs::Imp& imp,
	                spd::Ref<items::quest::DwarfToken> tokens,
	                spd::Ref<items::Item> reward);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
