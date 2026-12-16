// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.changelist.Pixel_Dungeon_Changes
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/
//   Pixel_Dungeon_Changes.java
//
// WHAT THIS IS: changelist data for one release family. Every entry is ported
// from the Java source (the oracle) by tools-side mechanical translation; no
// entry is truncated. ChangeInfo/ChangeButton are the widgets.
#pragma once

#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/ChangeInfo.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {
namespace changelist {

class Pixel_Dungeon_Changes {
public:
	static void addAllChanges(
	    std::vector<spd::Ref<ChangeInfo>>& changeInfos);
	static void add_PD_Changes(
	    std::vector<spd::Ref<ChangeInfo>>& changeInfos);
};

}  // namespace changelist
}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
