// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndError.
// See WndError.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndError.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Messages.get(this, ...) resolves up the Java class chain. The port spells
// the chain explicitly (no RTTI); see Messages.h.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndTitledMessageClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndTitledMessage",
    &kWindowClass};
const messages::MessageClass kWndErrorClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndError",
    &kWndTitledMessageClass};

}  // namespace

// Java: public WndError( String message ) {
//           super( Icons.WARNING.get(), Messages.get(WndError.class, "title"),
//                  message );
//       }
WndError::WndError(const std::string& message)
    : WndTitledMessage(ui::get(ui::Icons::WARNING),
                       messages::Messages::get(&kWndErrorClass, "title").str(),
                       message) {}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
