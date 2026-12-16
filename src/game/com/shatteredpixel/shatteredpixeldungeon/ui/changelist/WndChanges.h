// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.changelist.WndChanges
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/
//   WndChanges.java
//
// WHAT THIS IS: the single-message changelist window. It is WndTitledMessage
// plus a full-screen PointerArea that closes the window when the player clicks
// anywhere outside it (Java's blocker calls onBackPressed).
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
namespace ui {
namespace changelist {

class WndChanges : public windows::WndTitledMessage {
public:
	// Java: public WndChanges( Image icon, String title, String message )
	WndChanges(spd::Ref<watabou::noosa::Image> icon, const std::string& title,
	           const std::string& message);
};

}  // namespace changelist
}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
