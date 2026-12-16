// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndError (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndError.java
//
// WHAT THIS IS: the titled-message window with the WARNING icon and the
// class-local "title" message. The icon is passed to WndTitledMessage's
// (Image, title, message) constructor.
#pragma once

#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndError : public WndTitledMessage {
public:
	explicit WndError(const std::string& message);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
