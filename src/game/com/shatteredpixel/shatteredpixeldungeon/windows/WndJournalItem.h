// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndJournalItem (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndJournalItem.java
//
// WHAT THIS IS: a titled message (icon + title + body) with a full-screen
// pointer blocker, so any click dismisses it -- used by the journal and the
// catalog for entry details.
//
// PORT NOTES / SEAMS
//   * IconTitle is not ported: the icon is dropped by WndTitledMessage's icon
//     constructor and only the title text is laid out.
//   * Java's anonymous PointerArea becomes the file-local JournalBlocker.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndJournalItem : public WndTitledMessage {
public:
	WndJournalItem(spd::Ref<watabou::noosa::Image> icon,
	               const std::string& title, const std::string& message);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
